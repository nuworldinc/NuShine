#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>

//==============================================================================
/**
    NuShine v1.0.0 — vocal finisher. "NuShine by Nu Legacy", NuWorld Inc.

    The polish at the end of the chain: tame harsh S sounds (split-band
    de-esser), add air (10 kHz high shelf), add presence (3.5 kHz peak).
    All processing is zero-latency IIR — reported latency is honestly
    0 samples (bench check 2 measures it with an impulse).

    ENGINE DESIGN (choices made where the face spec was silent):
    - DE-ESSER: split-band. A bandpass biquad (RBJ, constant 0 dB peak
      gain, Q = 1.2) centred at deessFreq extracts the sibilant band per
      channel. An envelope follower (attack ~1 ms / release ~60 ms) tracks
      the band level; gain reduction grows with band level above a
      threshold set by deessAmount sensitivity (thr dB = -amount * 0.40,
      i.e. -22 dB at the 55% face default, 0 dB at amount 0 — and amount 0
      gates GR to exactly 0 regardless), with a 0.5 soft ratio above the
      threshold, capped at -12 dB. The smoothed reduction (attack ~1 ms /
      release ~60 ms) is applied to the band component only:
      out = in + band * (grLin - 1), so material outside the band is
      untouched. Current GR (worst channel) is exposed via an atomic for
      the editor chip / curve notch and the bench.
    - LISTEN: outputs the component being removed, band * (1 - grLin) —
      exactly what the de-esser is catching, band-limited by design.
      (When no reduction is happening it is near-silent, which is the
      honest answer: nothing is being caught.)
    - AIR: high-shelf biquad at 10 kHz, gain = airAmount dB.
    - PRESENCE: peaking biquad at 3.5 kHz, Q = 0.8, gain = presAmount dB.
    - Chain order: de-ess -> presence -> air -> output trim. All
      parameters smoothed (20 ms); filter coefficients refreshed once
      per block from the smoothed values.
    - Per-section ON pills genuinely remove that section: a section that
      is off (or at 0 dB gain) is skipped in the signal path entirely.
    - SHINE ON off and host BYPASS both pass the signal bit-exact
      (latency is 0, so dry means identical samples).
*/
class NuShineProcessor : public juce::AudioProcessor
{
public:
    NuShineProcessor();
    ~NuShineProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NuShine"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState parameters;

    std::atomic<float>* shineOnParam    = nullptr; // bool — whole processing live
    std::atomic<float>* bypassParam     = nullptr; // bool — bit-exact bypass
    std::atomic<float>* deessOnParam    = nullptr; // bool
    std::atomic<float>* deessAmountParam = nullptr; // 0..100 %
    std::atomic<float>* deessFreqParam  = nullptr; // 3.0..10.0 kHz
    std::atomic<float>* deessListenParam = nullptr; // bool
    std::atomic<float>* airOnParam      = nullptr; // bool
    std::atomic<float>* airAmountParam  = nullptr; // 0..+12 dB
    std::atomic<float>* presOnParam     = nullptr; // bool
    std::atomic<float>* presAmountParam = nullptr; // 0..+8 dB
    std::atomic<float>* outputParam     = nullptr; // -12..+12 dB

    bool isBypassed() const { return bypassParam != nullptr && *bypassParam > 0.5f; }
    bool isShineOn() const { return shineOnParam != nullptr && *shineOnParam > 0.5f; }
    bool isDeessOn() const { return deessOnParam != nullptr && *deessOnParam > 0.5f; }
    bool isDeessListen() const { return deessListenParam != nullptr && *deessListenParam > 0.5f; }
    bool isAirOn() const { return airOnParam != nullptr && *airOnParam > 0.5f; }
    bool isPresOn() const { return presOnParam != nullptr && *presOnParam > 0.5f; }

    float getInPeak (int ch) const { return inPeaks[(size_t) juce::jlimit (0, 1, ch)].load(); }
    float getOutPeak (int ch) const { return outPeaks[(size_t) juce::jlimit (0, 1, ch)].load(); }
    float getOutPeakHoldDb() const { return outPeakHoldDb.load(); }
    void resetOutPeakHold() { outPeakHoldDb.store (-120.0f); }
    double getSampleRate() const { return currentSampleRate; }

    // Live de-esser gain reduction in dB (<= 0; worst of the two channels).
    float getDeessGrDb() const { return deessGrDb.load(); }

    // Combined presence+air magnitude response in dB at `freq`, plus the
    // de-ess notch (depth = live GR) when the de-esser is on — the exact
    // curve the editor draws. Uses the CURRENT parameter values.
    double getCurveDb (double freq) const;

private:
    using IIRFilter = juce::dsp::IIR::Filter<float>;
    using IIRCoeffs = juce::dsp::IIR::Coefficients<float>;

    double currentSampleRate = 48000.0;

    // Per-channel DSP state (index 0/1 = L/R; mono input reuses 0).
    std::array<IIRFilter, 2> bandFilters;   // de-ess bandpass
    std::array<IIRFilter, 2> presFilters;   // presence peak
    std::array<IIRFilter, 2> airFilters;    // air shelf
    std::array<double, 2> bandEnv { 0.0, 0.0 };   // band envelope (linear)
    std::array<double, 2> grLinState { 1.0, 1.0 }; // smoothed GR (linear)

    double smoothDeessAmount = 55.0, smoothDeessFreqKhz = 6.5;
    double smoothAirDb = 3.0, smoothPresDb = 2.0, smoothOutLin = 1.0;

    void refreshCoefficients();

    std::array<std::atomic<float>, 2> inPeaks { 0.0f, 0.0f };
    std::array<std::atomic<float>, 2> outPeaks { 0.0f, 0.0f };
    std::atomic<float> outPeakHoldDb { -120.0f };
    std::atomic<float> deessGrDb { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NuShineProcessor)
};
