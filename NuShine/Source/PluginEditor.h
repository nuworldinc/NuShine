#pragma once

#include "PluginProcessor.h"

//==============================================================================
/** NuShine editor — built to the approved v1 face (Leo design, Nia PASS,
    Sonny approved): black brushed metal + polished gold, SHINE CURVE hero
    window (the real combined presence+air response, entering dull
    silver-grey from the left and lifting into a glowing gold shelf, with
    the de-esser's "S" marker band and live GR notch + DE-ESS readout
    chip), SHINE ON pill top-left of the window, bottom row IN meter /
    DE-ESS (AMOUNT + FREQ + LISTEN, own ON pill) / AIR (own ON pill) /
    PRESENCE (own ON pill) / OUTPUT / OUT meter with peak readout, house
    BYPASS pill top right.
    Bypassed: whole face dark grey, glow dead, curve collapses to one
    thin flat grey line, S band and DE-ESS readout vanish, meter lights
    out, every ON pill dark — only BYPASS lit gold.
    Knob/panel/screw artwork is extracted from the approved still
    (Assets/extract_assets.py); live elements are drawn in code.
*/
class NuShineEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit NuShineEditor (NuShineProcessor& p);
    ~NuShineEditor() override = default;

    void paint (juce::Graphics& g) override;
    int getTimerCallCountForTest() const { return timerCallCount; }
    /** Drives one UI refresh tick directly (shot harness: the headless
        dispatch loop cannot be re-entered reliably, so the harness
        ticks the editors itself after feeding audio). */
    void refreshStateForTest() { timerCallback(); }
    int timerCallCount = 0;
    void resized() override;

private:
    void timerCallback() override;
    void drawCurveWindow (juce::Graphics& g, juce::Rectangle<float> area);
    void drawMeter (juce::Graphics& g, juce::Rectangle<float> area,
                    bool isIn, float pkL, float pkR);
    void drawScrew (juce::Graphics& g, float cx, float cy, bool lit);

    NuShineProcessor& processor;

    juce::TextButton bypassButton { "BYPASS" };
    juce::TextButton shineOnButton { "SHINE ON" };
    juce::TextButton deessOnButton { "ON" };
    juce::TextButton airOnButton { "ON" };
    juce::TextButton presOnButton { "ON" };
    juce::TextButton listenButton { "LISTEN" };

    juce::Slider deessAmountSlider, deessFreqSlider, airSlider, presSlider, outputSlider;
    juce::Label grChip, freqChip, airChip, presChip, outputChip;
    juce::Label deessAmountLabel { {}, "AMOUNT" }, freqLabel { {}, "FREQ" },
                airLabel { {}, "AMOUNT" }, presLabel { {}, "AMOUNT" },
                outputLabel { {}, "OUTPUT" };
    juce::Label outPeakLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> deessAmountAtt, deessFreqAtt, airAtt, presAtt, outputAtt;
    std::unique_ptr<ButtonAttachment> bypassAtt, shineOnAtt, deessOnAtt, airOnAtt, presOnAtt, listenAtt;

    float meterDecayIn[2] = { 0.0f, 0.0f }, meterDecayOut[2] = { 0.0f, 0.0f };
    bool lastBypassSeen = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NuShineEditor)
};
