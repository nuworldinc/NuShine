//==============================================================================
/** Renders the REAL NuShine editor (from the built plugin code) to PNGs
    for the face pass:
      (a) live.png         — face defaults, fed a sibilant-rich vocal-like
                             signal through the real processBlock in short
                             chunks interleaved with message-loop pumps,
                             so the meters, the DE-ESS GR readout and the
                             curve notch are all LIVE at snapshot time.
      (b) bypassed.png     — bypass engaged: face dark grey, glow dead,
                             curve collapsed, S band/readout gone, only
                             BYPASS lit.
      (c) deess-listen.png — LISTEN engaged on the de-ess section.
    Usage: NuShineShot <outDir> */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cmath>
#include <cstdio>

static void pumpLoop (int ms)
{
    if (auto* mm = juce::MessageManager::getInstance())
    {
        struct Stopper : juce::Timer
        {
            void timerCallback() override
            {
                stopTimer();
                if (auto* m = juce::MessageManager::getInstance()) m->stopDispatchLoop();
            }
        };
        Stopper stopper;
        stopper.startTimer (ms);
        mm->runDispatchLoop();
    }
}

static bool snap (juce::AudioProcessorEditor& ed, const juce::File& file)
{
    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), false, 1.0f);
    file.deleteFile();
    juce::FileOutputStream stream (file);
    if (! stream.openedOk()) return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream (img, stream);
}

// Sibilant-rich vocal-like feed: pitched syllable bursts plus frequent
// high-frequency noise bursts (S sounds) so the de-esser's band detector
// is genuinely working — GR, meters and curve notch read live values.
static void feedVocal (NuShineProcessor& p, double seconds, unsigned int& lcgState)
{
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    double phase = 0.0;
    const int total = (int) (seconds * 48000.0);

    unsigned int lcg = lcgState;
    auto nextRand = [&lcg]() {
        lcg = lcg * 1664525u + 1013904223u;
        return (double) (lcg >> 8) / 16777216.0;
    };

    double syllableUntil = 0.0, targetAmp = 0.0, amp = 0.0;
    double pitch = 220.0, sibUntil = -1.0;
    static double feedTime = 0.0;
    for (int pos = 0; pos < total; pos += 512)
    {
        int n = juce::jmin (512, total - pos);
        buf.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            double t = feedTime + (pos + i) / 48000.0;
            if (t >= syllableUntil)
            {
                syllableUntil = t + 0.07 + nextRand() * 0.15;
                double r = nextRand();
                targetAmp = r < 0.22 ? 0.015 : 0.10 + nextRand() * 0.42;
                pitch = 170.0 + nextRand() * 130.0;
                if (nextRand() < 0.55) sibUntil = t + 0.045; // frequent S bursts
            }
            const double coeff = targetAmp > amp ? 0.35 : 0.045;
            amp += coeff * (targetAmp - amp);
            phase += 2.0 * juce::MathConstants<double>::pi * pitch / 48000.0;
            double s = std::sin (phase) * amp
                     + 0.35 * std::sin (phase * 2.0) * amp
                     + 0.15 * std::sin (phase * 3.0) * amp;
            if (t < sibUntil)
                s += (nextRand() * 2.0 - 1.0) * 0.42; // sibilant noise burst
            s *= 0.85 + 0.15 * std::sin (2.0 * juce::MathConstants<double>::pi * 5.3 * t);
            float sf = (float) juce::jlimit (-0.95, 0.95, s);
            buf.setSample (0, i, sf);
            buf.setSample (1, i, sf * 0.92f);
        }
        p.processBlock (buf, midi);
    }
    feedTime += seconds;
    lcgState = lcg;
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::printf ("usage: NuShineShot <outDir>\n"); return 2; }
    juce::File dir (juce::String (argv[1]).unquoted());
    dir.createDirectory();

    NuShineProcessor procLive, procBypass, procListen;
    for (auto* p : { &procLive, &procBypass, &procListen })
    {
        p->setPlayConfigDetails (2, 2, 48000.0, 512);
        p->prepareToPlay (48000.0, 512);
    }
    procListen.deessListenParam->store (1.0f);
    procBypass.bypassParam->store (1.0f);

    std::unique_ptr<juce::AudioProcessorEditor> edLive (procLive.createEditor());
    std::unique_ptr<juce::AudioProcessorEditor> edBypass (procBypass.createEditor());
    std::unique_ptr<juce::AudioProcessorEditor> edListen (procListen.createEditor());
    if (edLive == nullptr || edBypass == nullptr || edListen == nullptr)
    {
        std::printf ("editor creation FAILED\n");
        return 1;
    }
    edLive->setSize (1024, 640);
    edBypass->setSize (1024, 640);
    edListen->setSize (1024, 640);

    // Feed in short chunks interleaved with brief pumps so the last feed
    // is fresh at snapshot time: GR readout, notch and meters stay live.
    unsigned int seedLive = 123456789u, seedByp = 987654321u, seedLis = 555555555u;
    for (int k = 0; k < 12; ++k)
    {
        feedVocal (procLive, 0.3, seedLive);
        feedVocal (procBypass, 0.3, seedByp);
        feedVocal (procListen, 0.3, seedLis);
        pumpLoop (45);
    }
    // Re-feed a fresh chunk immediately before EACH snap (with only a
    // brief pump between) so no meter has time to decay across the
    // sequence of snapshots.
    feedVocal (procLive, 0.35, seedLive);
    pumpLoop (60);
    for (int t = 0; t < 3; ++t) ((NuShineEditor*) edLive.get())->refreshStateForTest();
    bool okA = snap (*edLive, dir.getChildFile ("live.png"));
    feedVocal (procBypass, 0.35, seedByp);
    pumpLoop (60);
    for (int t = 0; t < 3; ++t) ((NuShineEditor*) edBypass.get())->refreshStateForTest();
    bool okB = snap (*edBypass, dir.getChildFile ("bypassed.png"));
    feedVocal (procListen, 0.35, seedLis);
    {
        // End the LISTEN feed on a raw sibilant burst so the removed-band
        // output (what LISTEN plays) is genuinely loud in the frame.
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer midi;
        unsigned int lcg = seedLis;
        for (int blk = 0; blk < 12; ++blk)
        {
            for (int i = 0; i < 512; ++i)
            {
                lcg = lcg * 1664525u + 1013904223u;
                float s = (float) ((double) (lcg >> 8) / 16777216.0 * 2.0 - 1.0) * 0.5f;
                buf.setSample (0, i, s);
                buf.setSample (1, i, s * 0.92f);
            }
            procListen.processBlock (buf, midi);
        }
    }
    pumpLoop (60);
    for (int t = 0; t < 3; ++t) ((NuShineEditor*) edListen.get())->refreshStateForTest();
    bool okC = snap (*edListen, dir.getChildFile ("deess-listen.png"));
    std::printf ("shot live.png         %s  (GR %.1f dB, peak %.1f dB)\n",
                 okA ? "OK" : "FAILED", procLive.getDeessGrDb(), procLive.getOutPeakHoldDb());
    std::printf ("shot bypassed.png     %s  (bypassed %d)\n",
                 okB ? "OK" : "FAILED", procBypass.isBypassed() ? 1 : 0);
    std::printf ("shot deess-listen.png %s  (listen %d, GR %.1f dB)\n",
                 okC ? "OK" : "FAILED", procListen.isDeessListen() ? 1 : 0, procListen.getDeessGrDb());
    return (okA && okB && okC) ? 0 : 1;
}
