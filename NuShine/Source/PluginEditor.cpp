#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace
{
    juce::Image assetImage (const char* data, int size)
    {
        return juce::ImageCache::getFromMemory (data, size);
    }
    const juce::Image& faceBg (bool grey)
    {
        static juce::Image live = assetImage (BinaryData::face_bg_png, BinaryData::face_bg_pngSize);
        static juce::Image greyImg = assetImage (BinaryData::face_bg_grey_png, BinaryData::face_bg_grey_pngSize);
        return grey ? greyImg : live;
    }
    const juce::Image& knobImg (bool grey)
    {
        static juce::Image live = assetImage (BinaryData::knob_png, BinaryData::knob_pngSize);
        static juce::Image greyImg = assetImage (BinaryData::knob_grey_png, BinaryData::knob_grey_pngSize);
        return grey ? greyImg : live;
    }
    const juce::Image& panelTexImg (bool grey)
    {
        static juce::Image live = assetImage (BinaryData::panel_tex_png, BinaryData::panel_tex_pngSize);
        static juce::Image greyImg = assetImage (BinaryData::panel_tex_grey_png, BinaryData::panel_tex_grey_pngSize);
        return grey ? greyImg : live;
    }
    const juce::Image& screwImg (bool grey)
    {
        static juce::Image live = assetImage (BinaryData::screw_png, BinaryData::screw_pngSize);
        static juce::Image greyImg = assetImage (BinaryData::screw_grey_png, BinaryData::screw_grey_pngSize);
        return grey ? greyImg : live;
    }

    const juce::Colour gold      { 0xffc9a227 };
    const juce::Colour goldLight { 0xffe8c96a };
    const juce::Colour panel     { 0xff17181c };
    const juce::Colour panelEdge { 0xff3a3d45 };
    const juce::Colour ink       { 0xfff2ead2 };
    const juce::Colour greyMid   { 0xff83848a };
    const juce::Colour silver    { 0xffb9bcc2 };

    //==========================================================================
    /** House black-and-gold look (same family as NuDouble/NuLevel):
        gradient pills (BYPASS stays lit gold in both states), rotary
        knobs use the artwork EXTRACTED FROM THE APPROVED FACE with the
        pointer line drawn clean in code. */
    struct NuShineLookAndFeel : public juce::LookAndFeel_V4
    {
        juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
        {
            return juce::Font (juce::jmin (13.0f, buttonHeight * 0.52f), juce::Font::bold);
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                   const juce::Colour&, bool highlighted, bool down) override
        {
            auto bounds = b.getLocalBounds().toFloat().reduced (0.5f, 0.5f);
            const bool on = b.getToggleState();
            const bool enabled = b.isEnabled();
            const bool isBypass = b.getComponentID() == "bypass";
            juce::Colour top, bottom, border;

            if (isBypass)
            {
                top = goldLight; bottom = gold; border = goldLight;
            }
            else if (! enabled)
            {
                top = juce::Colour (0xff35353b); bottom = juce::Colour (0xff222227);
                border = juce::Colour (0xff55565c);
            }
            else if (on)
            {
                top = goldLight; bottom = gold; border = goldLight;
            }
            else
            {
                top = juce::Colour (0xff26272c); bottom = juce::Colour (0xff141518);
                border = panelEdge;
            }
            if (down && enabled) { top = top.darker (0.15f); bottom = bottom.darker (0.15f); }
            if (highlighted && enabled) { top = top.brighter (0.1f); bottom = bottom.brighter (0.06f); }

            if ((isBypass || on) && enabled)
            {
                g.setColour (gold.withAlpha (0.35f));
                g.fillRoundedRectangle (bounds.expanded (3.0f), 9.0f);
            }
            g.setGradientFill (juce::ColourGradient (top, bounds.getCentreX(), bounds.getY(),
                                                     bottom, bounds.getCentreX(), bounds.getBottom(), false));
            g.fillRoundedRectangle (bounds, 7.0f);
            g.setColour (juce::Colours::white.withAlpha (0.22f));
            g.drawLine (bounds.getX() + 7.0f, bounds.getY() + 1.0f,
                        bounds.getRight() - 7.0f, bounds.getY() + 1.0f, 1.0f);
            g.setColour (border);
            g.drawRoundedRectangle (bounds, 7.0f, 1.2f);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                               juce::Slider& slider) override
        {
            const bool enabled = slider.isEnabled();
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
            const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight()) - 8.0f;
            if (diameter <= 8.0f) return;
            auto knob = juce::Rectangle<float> (bounds.getCentreX() - diameter * 0.5f,
                                                bounds.getCentreY() - diameter * 0.5f,
                                                diameter, diameter);
            const float cx = knob.getCentreX(), cy = knob.getCentreY();
            const float r = diameter * 0.5f;
            const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            g.setColour (enabled ? gold.withAlpha (0.75f) : greyMid.withAlpha (0.5f));
            for (int t = 0; t <= 10; ++t)
            {
                const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (float) t / 10.0f;
                const float r1 = r + 4.0f, r2 = r + (t % 5 == 0 ? 9.0f : 7.0f);
                g.drawLine (cx + std::sin (a) * r1, cy - std::cos (a) * r1,
                            cx + std::sin (a) * r2, cy - std::cos (a) * r2, 1.2f);
            }

            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillEllipse (knob.translated (0.0f, 3.5f).expanded (1.0f));
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillEllipse (knob.translated (0.0f, 7.0f).expanded (3.0f));
            g.setOpacity (1.0f);
            {
                const auto& img = knobImg (! enabled);
                const float iw = (float) img.getWidth(), ih = (float) img.getHeight();
                auto t = juce::AffineTransform::translation (-iw * 0.5f, -ih * 0.5f)
                             .followedBy (juce::AffineTransform::rotation (angle))
                             .followedBy (juce::AffineTransform::scale (knob.getWidth() / iw,
                                                                        knob.getHeight() / ih))
                             .followedBy (juce::AffineTransform::translation (cx, cy));
                g.drawImageTransformed (img, t);
            }

            // Pointer line — drawn clean in code per the spec's build note.
            const float px = cx + std::sin (angle) * r * 0.78f;
            const float py = cy - std::cos (angle) * r * 0.78f;
            g.setColour (juce::Colour (0xff1c1402));
            g.drawLine (cx + std::sin (angle) * r * 0.24f, cy - std::cos (angle) * r * 0.24f,
                        px, py, 3.2f);
        }
    };

    NuShineLookAndFeel& nushineLnf()
    {
        static NuShineLookAndFeel lnf;
        return lnf;
    }

    void styleKnob (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&nushineLnf());
    }
    void styleLabel (juce::Label& l, float size = 10.5f)
    {
        l.setColour (juce::Label::textColourId, gold);
        l.setFont (juce::Font (size, juce::Font::bold));
        l.setJustificationType (juce::Justification::centred);
    }
    void styleChip (juce::Label& l)
    {
        l.setColour (juce::Label::textColourId, ink);
        l.setColour (juce::Label::backgroundColourId, juce::Colour (0xff0b0b0d));
        l.setColour (juce::Label::outlineColourId, gold.withAlpha (0.8f));
        l.setFont (juce::Font (12.0f, juce::Font::bold));
        l.setJustificationType (juce::Justification::centred);
    }
    void stylePill (juce::TextButton& b, const char* id)
    {
        b.setComponentID (id);
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, panel);
        b.setColour (juce::TextButton::buttonOnColourId, gold);
        b.setColour (juce::TextButton::textColourOffId, ink);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        b.setLookAndFeel (&nushineLnf());
    }
}

//==============================================================================
NuShineEditor::NuShineEditor (NuShineProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    setSize (1024, 640);

    stylePill (bypassButton, "bypass");
    bypassButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff241a04));
    bypassButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff241a04));
    addAndMakeVisible (bypassButton);
    bypassAtt = std::make_unique<ButtonAttachment> (processor.parameters, "bypass", bypassButton);

    stylePill (shineOnButton, "shineOn");
    addAndMakeVisible (shineOnButton);
    shineOnAtt = std::make_unique<ButtonAttachment> (processor.parameters, "shineOn", shineOnButton);

    stylePill (deessOnButton, "deessOn");
    stylePill (airOnButton, "airOn");
    stylePill (presOnButton, "presOn");
    addAndMakeVisible (deessOnButton);
    addAndMakeVisible (airOnButton);
    addAndMakeVisible (presOnButton);
    deessOnAtt = std::make_unique<ButtonAttachment> (processor.parameters, "deessOn", deessOnButton);
    airOnAtt   = std::make_unique<ButtonAttachment> (processor.parameters, "airOn", airOnButton);
    presOnAtt  = std::make_unique<ButtonAttachment> (processor.parameters, "presOn", presOnButton);

    // LISTEN seated at a comfortable tappable size (spec build note).
    stylePill (listenButton, "listen");
    addAndMakeVisible (listenButton);
    listenAtt = std::make_unique<ButtonAttachment> (processor.parameters, "deessListen", listenButton);

    styleKnob (deessAmountSlider); styleKnob (deessFreqSlider); styleKnob (airSlider);
    styleKnob (presSlider); styleKnob (outputSlider);
    deessAmountAtt = std::make_unique<SliderAttachment> (processor.parameters, "deessAmount", deessAmountSlider);
    deessFreqAtt   = std::make_unique<SliderAttachment> (processor.parameters, "deessFreq", deessFreqSlider);
    airAtt         = std::make_unique<SliderAttachment> (processor.parameters, "airAmount", airSlider);
    presAtt        = std::make_unique<SliderAttachment> (processor.parameters, "presAmount", presSlider);
    outputAtt      = std::make_unique<SliderAttachment> (processor.parameters, "output", outputSlider);
    for (auto* s : { &deessAmountSlider, &deessFreqSlider, &airSlider, &presSlider, &outputSlider })
        addAndMakeVisible (*s);

    for (auto* c : { &grChip, &freqChip, &airChip, &presChip, &outputChip })
    {
        styleChip (*c);
        addAndMakeVisible (*c);
    }
    for (auto* l : { &deessAmountLabel, &freqLabel, &airLabel, &presLabel, &outputLabel })
    {
        styleLabel (*l);
        addAndMakeVisible (*l);
    }

    outPeakLabel.setColour (juce::Label::textColourId, ink);
    outPeakLabel.setFont (juce::Font (10.5f, juce::Font::bold));
    outPeakLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (outPeakLabel);

    startTimerHz (30);
    timerCallback();
}

void NuShineEditor::timerCallback()
{
    ++timerCallCount;
    const bool bypass = processor.isBypassed();
    if (bypass != lastBypassSeen)
    {
        lastBypassSeen = bypass;
        for (auto* s : { &deessAmountSlider, &deessFreqSlider, &airSlider, &presSlider, &outputSlider })
            s->setEnabled (! bypass);
        shineOnButton.setEnabled (! bypass);
        deessOnButton.setEnabled (! bypass);
        airOnButton.setEnabled (! bypass);
        presOnButton.setEnabled (! bypass);
        listenButton.setEnabled (! bypass);
        const auto chipText = bypass ? greyMid : ink;
        const auto chipEdge = bypass ? panelEdge : gold.withAlpha (0.8f);
        for (auto* c : { &grChip, &freqChip, &airChip, &presChip, &outputChip })
        {
            c->setColour (juce::Label::textColourId, chipText);
            c->setColour (juce::Label::outlineColourId, chipEdge);
        }
        const auto labText = bypass ? greyMid : gold;
        for (auto* l : { &deessAmountLabel, &freqLabel, &airLabel, &presLabel, &outputLabel })
            l->setColour (juce::Label::textColourId, labText);
        outPeakLabel.setColour (juce::Label::textColourId, chipText);
    }

    // Pill toggle states mirror the parameters every tick (same
    // approach as NuDouble's mode pills — guarantees the face reflects
    // state set programmatically, e.g. by the shot harness or a host).
    shineOnButton.setToggleState (processor.isShineOn(), juce::dontSendNotification);
    deessOnButton.setToggleState (processor.isDeessOn(), juce::dontSendNotification);
    airOnButton.setToggleState (processor.isAirOn(), juce::dontSendNotification);
    presOnButton.setToggleState (processor.isPresOn(), juce::dontSendNotification);
    listenButton.setToggleState (processor.isDeessListen(), juce::dontSendNotification);

    // Per-section OFF dims that section's knob (its stage is out of the path).
    deessAmountSlider.setEnabled (! bypass && processor.isDeessOn());
    deessFreqSlider.setEnabled (! bypass && processor.isDeessOn());
    listenButton.setEnabled (! bypass && processor.isDeessOn());
    airSlider.setEnabled (! bypass && processor.isAirOn());
    presSlider.setEnabled (! bypass && processor.isPresOn());

    // Chips carry the values, in the face's own formats. The DE-ESS chip
    // above the AMOUNT knob shows LIVE gain reduction, like the still.
    const float gr = processor.getDeessGrDb();
    grChip.setText ((gr < -0.05f ? juce::String (gr, 1) : juce::String ("0.0")) + " dB",
                    juce::dontSendNotification);
    freqChip.setText (juce::String (*processor.deessFreqParam, 1) + " kHz", juce::dontSendNotification);
    airChip.setText ("+" + juce::String (*processor.airAmountParam, 1) + " dB", juce::dontSendNotification);
    presChip.setText ("+" + juce::String (*processor.presAmountParam, 1) + " dB", juce::dontSendNotification);
    outputChip.setText (juce::String (*processor.outputParam, 1) + " dB", juce::dontSendNotification);
    outPeakLabel.setText ("peak " + juce::String (processor.getOutPeakHoldDb(), 1) + " dB",
                          juce::dontSendNotification);

    for (int ch = 0; ch < 2; ++ch)
    {
        meterDecayIn[ch] = juce::jmax (processor.getInPeak (ch), meterDecayIn[ch] * 0.88f);
        meterDecayOut[ch] = juce::jmax (processor.getOutPeak (ch), meterDecayOut[ch] * 0.88f);
    }
    repaint();
}

//==============================================================================
void NuShineEditor::resized()
{
    bypassButton.setBounds (874, 14, 128, 34);
    shineOnButton.setBounds (96, 112, 112, 28);

    // Section ON pills (inside the header bars drawn in paint).
    deessOnButton.setBounds (374, 478, 52, 22);
    airOnButton.setBounds (552, 478, 52, 22);
    presOnButton.setBounds (750, 478, 52, 22);
    listenButton.setBounds (291, 590, 58, 20);

    // Bottom row: IN | DE-ESS AMOUNT / FREQ | AIR | PRESENCE | OUTPUT | OUT
    // Knob centres are the approved still's centres scaled to the editor:
    // still x 507/694/960/1304/1548 @1920 -> 270/370/512/695/826 @1024.
    const int centres[5] = { 270, 370, 512, 695, 826 };
    juce::Slider* sliders[5] = { &deessAmountSlider, &deessFreqSlider, &airSlider, &presSlider, &outputSlider };
    juce::Label* chips[5] = { &grChip, &freqChip, &airChip, &presChip, &outputChip };
    juce::Label* labels[5] = { &deessAmountLabel, &freqLabel, &airLabel, &presLabel, &outputLabel };
    // Knob sizes follow the still: DE-ESS knobs smaller, OUTPUT balanced
    // slightly smaller in its meter bay, AIR/PRESENCE full size.
    const int knobSizes[5] = { 64, 64, 74, 74, 68 };
    for (int i = 0; i < 5; ++i)
    {
        const int ks = knobSizes[i];
        chips[i]->setBounds (centres[i] - 46, 496, 92, 20);
        sliders[i]->setBounds (centres[i] - ks / 2, 552 - ks / 2, ks, ks);
        labels[i]->setBounds (centres[i] - 45, 592, 90, 13);
    }
    outputChip.setBounds (826 - 42, 496, 84, 20);
    outPeakLabel.setBounds (880, 500, 112, 14);
}

//==============================================================================
void NuShineEditor::drawScrew (juce::Graphics& g, float cx, float cy, bool lit)
{
    const float d = 26.0f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - d * 0.5f, cy - d * 0.5f + 1.8f, d, d);
    const auto& img = screwImg (! lit);
    g.setOpacity (1.0f);
    g.drawImage (img, cx - d * 0.5f, cy - d * 0.5f, d, d,
                 0, 0, img.getWidth(), img.getHeight());
}

void NuShineEditor::drawMeter (juce::Graphics& g, juce::Rectangle<float> area,
                               bool isIn, float pkL, float pkR)
{
    const bool bypass = processor.isBypassed();
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (area.translated (0.0f, 2.5f).expanded (0.5f), 6.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff131418), area.getX(), area.getY(),
                                             juce::Colour (0xff08080a), area.getX(), area.getBottom(), false));
    g.fillRoundedRectangle (area, 5.0f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (area, 5.0f, 1.1f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawLine (area.getX() + 5.0f, area.getY() + 0.75f, area.getRight() - 5.0f, area.getY() + 0.75f, 1.0f);

    g.setColour (bypass ? greyMid : gold);
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.drawText (isIn ? "IN" : "OUT", area.getX(), area.getY() + 4.0f, area.getWidth(), 14.0f,
                juce::Justification::centred);

    const float pks[2] = { pkL, pkR };
    auto inner = area.reduced (10.0f, 0.0f);
    inner.removeFromTop (isIn ? 24.0f : 42.0f);
    inner.removeFromBottom (18.0f);
    const float barW = 20.0f, gap = 12.0f;
    const float totalW = barW * 2.0f + gap;
    const float x0 = area.getCentreX() - totalW * 0.5f;

    // Clean scale numbers on the OUT meter (spec build note).
    if (! isIn)
    {
        g.setColour (greyMid);
        g.setFont (juce::Font (8.0f));
        for (float db : { 0.0f, -6.0f, -12.0f, -24.0f, -48.0f })
        {
            const float frac = (db + 54.0f) / 54.0f;
            const float y = inner.getBottom() - frac * inner.getHeight();
            g.drawText (juce::String ((int) db), area.getRight() - 16.0f, y - 4.0f, 14.0f, 8.0f,
                        juce::Justification::centredRight);
        }
    }

    for (int ch = 0; ch < 2; ++ch)
    {
        auto bar = juce::Rectangle<float> (x0 + ch * (barW + gap), inner.getY(), barW, inner.getHeight());
        g.setColour (juce::Colour (0xff16171a));
        g.fillRoundedRectangle (bar, 3.0f);
        const float db = juce::Decibels::gainToDecibels (juce::jmax (pks[ch], 1.0e-5f), -54.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, (db + 54.0f) / 54.0f);
        if (! bypass && frac > 0.01f)
        {
            const int segs = 18;
            const int lit = (int) std::round (frac * (float) segs);
            const float segH = bar.getHeight() / (float) segs;
            for (int sgm = 0; sgm < lit; ++sgm)
            {
                const float f = (float) sgm / (float) segs;
                g.setColour (f > 0.88f ? juce::Colour (0xffe23b2e)
                             : (f > 0.68f ? juce::Colour (0xfff2c230)
                                          : juce::Colour (0xff4fc94f)));
                auto seg = juce::Rectangle<float> (bar.getX() + 2.0f,
                                                   bar.getBottom() - (sgm + 1) * segH + 1.0f,
                                                   bar.getWidth() - 4.0f, segH - 2.0f);
                g.fillRoundedRectangle (seg, 1.5f);
            }
        }
        g.setColour (bypass ? greyMid : gold);
        g.setFont (juce::Font (10.0f, juce::Font::bold));
        g.drawText (ch == 0 ? "L" : "R", bar.getX(), area.getBottom() - 16.0f, bar.getWidth(), 12.0f,
                    juce::Justification::centred);
    }
}

void NuShineEditor::drawCurveWindow (juce::Graphics& g, juce::Rectangle<float> area)
{
    const bool bypass = processor.isBypassed();
    const bool live = ! bypass && processor.isShineOn();
    const bool deessOn = live && processor.isDeessOn();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a0b0d), area.getX(), area.getY(),
                                             juce::Colour (0xff050506), area.getX(), area.getBottom(), false));
    g.fillRoundedRectangle (area, 6.0f);

    // Log-frequency geometry: 80 Hz .. 22 kHz across the window.
    auto xForFreq = [&area] (double f) {
        return area.getX() + area.getWidth()
             * (float) (std::log (f / 80.0) / std::log (22000.0 / 80.0));
    };
    // dB geometry: +9 dB at the top, -4 dB at the bottom (0 dB sits
    // ~69% down, as in the approved still).
    auto yForDb = [&area] (double db) {
        return area.getBottom() - (float) ((db + 4.0) / 13.0) * area.getHeight();
    };
    auto freqForX = [&area] (float x) {
        return 80.0 * std::pow (22000.0 / 80.0,
                                (double) ((x - area.getX()) / area.getWidth()));
    };

    // Grid.
    g.setColour (juce::Colours::white.withAlpha (0.055f));
    for (double f : { 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
        g.drawVerticalLine ((int) xForFreq (f), area.getY(), area.getBottom());
    for (double db : { -4.0, 0.0, 4.0, 8.0 })
        g.drawHorizontalLine ((int) yForDb (db), area.getX(), area.getRight());
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawHorizontalLine ((int) yForDb (0.0), area.getX(), area.getRight());

    // Axis labels (approved set).
    g.setColour (bypass ? greyMid : gold.withAlpha (0.85f));
    g.setFont (juce::Font (11.0f, juce::Font::bold));
    for (auto [f, txt] : { std::pair<double, const char*> { 100.0, "100" }, { 1000.0, "1k" },
                           { 5000.0, "5k" }, { 10000.0, "10k" }, { 20000.0, "20k" } })
        g.drawText (txt, (int) xForFreq (f) - 20, (int) area.getBottom() - 18, 40, 13,
                    juce::Justification::centred);

    if (! live)
    {
        // Bypassed / SHINE OFF: one thin flat grey line (house style).
        g.setColour (juce::Colour (0xff9a9ba1).withAlpha (0.55f));
        g.drawLine (area.getX() + 2.0f, yForDb (0.0), area.getRight() - 2.0f, yForDb (0.0), 1.4f);
    }
    else
    {
        const double f0 = (double) *processor.deessFreqParam * 1000.0;
        const float grDb = processor.getDeessGrDb();

        // "S" marker band around the de-esser frequency.
        if (deessOn)
        {
            const float xL = xForFreq (f0 * std::pow (2.0, -0.38));
            const float xR = xForFreq (f0 * std::pow (2.0, 0.38));
            auto band = juce::Rectangle<float> (xL, area.getY() + area.getHeight() * 0.26f,
                                                xR - xL, area.getHeight() * 0.74f - 18.0f);
            g.setColour (gold.withAlpha (0.13f));
            g.fillRoundedRectangle (band, 5.0f);
            g.setColour (gold.withAlpha (0.45f));
            g.drawRoundedRectangle (band, 5.0f, 1.1f);
            g.setColour (goldLight);
            g.setFont (juce::Font (15.0f, juce::Font::bold));
            g.drawText ("S", band.getX(), band.getY() + 4.0f, band.getWidth(), 18.0f,
                        juce::Justification::centred);
        }

        // Gold glow around the lifted region: low-res Gaussian falloff
        // around the real curve (same no-hard-edge method as NuDouble),
        // strength following the actual lift at each frequency.
        {
            juce::Graphics::ScopedSaveState save (g);
            juce::Path clip;
            clip.addRoundedRectangle (area, 6.0f);
            g.reduceClipRegion (clip);

            const int glowW = juce::jmax (16, (int) std::ceil (area.getWidth() / 4.0f));
            const int glowH = juce::jmax (16, (int) std::ceil (area.getHeight() / 4.0f));
            juce::Image glowImg (juce::Image::ARGB, glowW, glowH, true);
            {
                juce::Image::BitmapData bd (glowImg, juce::Image::BitmapData::writeOnly);
                const float sigma = juce::jmax (1.5f, area.getHeight() * 0.11f / 4.0f);
                for (int gy = 0; gy < glowH; ++gy)
                {
                    for (int gx = 0; gx < glowW; ++gx)
                    {
                        const float x = area.getX() + (float) gx * 4.0f;
                        const double db = processor.getCurveDb (freqForX (x));
                        float a = 0.0f;
                        if (db > 0.15)
                        {
                            const float curveLowY = (yForDb (db) - area.getY()) / 4.0f;
                            const float dy = (float) gy - curveLowY;
                            const float gauss = std::exp (-(dy * dy) / (2.0f * sigma * sigma));
                            a = 0.34f * juce::jlimit (0.0f, 1.0f, (float) (db / 3.5)) * gauss;
                        }
                        bd.setPixelColour (gx, gy, gold.withAlpha (juce::jlimit (0.0f, 1.0f, a)));
                    }
                }
            }
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);
            g.drawImage (glowImg, area.getX(), area.getY(), area.getWidth(), area.getHeight(),
                         0, 0, glowW, glowH);

            // Sparkle: deterministic fixed-seed gold dust in the lifted
            // region, densest just above the curve (approved still).
            unsigned int lcg = 987654321u;
            auto nextRand = [&lcg]() {
                lcg = lcg * 1664525u + 1013904223u;
                return (double) (lcg >> 8) / 16777216.0;
            };
            for (int s = 0; s < 260; ++s)
            {
                const float fx = area.getX() + (float) nextRand() * area.getWidth();
                const double db = processor.getCurveDb (freqForX (fx));
                if (db < 0.8) continue;
                const float cy = yForDb (db);
                const float fy = cy - (float) nextRand() * area.getHeight() * 0.30f
                                   + (float) nextRand() * 14.0f;
                if (fy < area.getY() + 8.0f) continue;
                const float r = 0.7f + (float) nextRand() * 1.5f;
                g.setColour (goldLight.withAlpha (0.25f + 0.55f * (float) nextRand()));
                g.fillEllipse (fx - r * 0.5f, fy - r * 0.5f, r, r);
            }
        }

        // The curve itself: the REAL combined response (presence + air,
        // with the de-ess notch at live GR depth). Dull silver-grey where
        // it is flat on the left, warming to gold as the lift grows.
        const int steps = (int) area.getWidth();
        float prevX = area.getX(), prevY = yForDb (processor.getCurveDb (freqForX (area.getX())));
        for (int px = 1; px <= steps; ++px)
        {
            const float x = area.getX() + (float) px;
            const double db = processor.getCurveDb (freqForX (x));
            const float y = yForDb (db);
            const float t = juce::jlimit (0.0f, 1.0f, (float) (db / 2.2));
            auto col = silver.interpolatedWith (gold, t);
            g.setColour (col.withAlpha (0.20f));
            g.drawLine (prevX, prevY, x, y, 5.0f);
            g.setColour (col);
            g.drawLine (prevX, prevY, x, y, 1.8f);
            prevX = x; prevY = y;
        }

        // DE-ESS readout chip inside the window, right of the S band.
        if (deessOn)
        {
            const float chipX = xForFreq (f0 * std::pow (2.0, 0.38)) + 16.0f;
            auto chip = juce::Rectangle<float> (chipX, area.getY() + 52.0f, 62.0f, 36.0f);
            g.setColour (juce::Colour (0xff0b0b0d).withAlpha (0.92f));
            g.fillRoundedRectangle (chip, 5.0f);
            g.setColour (gold.withAlpha (0.8f));
            g.drawRoundedRectangle (chip, 5.0f, 1.0f);
            g.setColour (ink);
            g.setFont (juce::Font (10.5f, juce::Font::bold));
            g.drawText ("DE-ESS", chip.getX(), chip.getY() + 3.0f, chip.getWidth(), 13.0f,
                        juce::Justification::centred);
            g.drawText ((grDb < -0.05f ? juce::String (grDb, 1) : juce::String ("0.0")) + " dB",
                        chip.getX(), chip.getY() + 18.0f, chip.getWidth(), 13.0f,
                        juce::Justification::centred);
        }
    }

    // Glass finish.
    juce::Graphics::ScopedSaveState save (g);
    juce::Path clip;
    clip.addRoundedRectangle (area, 6.0f);
    g.reduceClipRegion (clip);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.55f),
                                             area.getX(), area.getY(),
                                             juce::Colours::black.withAlpha (0.0f),
                                             area.getX(), area.getY() + 26.0f, false));
    g.fillRect (area.getX(), area.getY(), area.getWidth(), 26.0f);
    if (! bypass)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.085f),
                                                 area.getX(), area.getY(),
                                                 juce::Colours::white.withAlpha (0.0f),
                                                 area.getX() + area.getWidth() * 0.38f,
                                                 area.getY() + area.getHeight() * 0.52f, false));
        g.fillRect (area);
    }
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawLine (area.getX() + 6.0f, area.getY() + 0.75f,
                area.getRight() - 6.0f, area.getY() + 0.75f, 1.0f);
}

void NuShineEditor::paint (juce::Graphics& g)
{
    const bool bypass = processor.isBypassed();
    auto bounds = getLocalBounds().toFloat();

    {
        const auto& bg = faceBg (bypass);
        g.setOpacity (1.0f);
        g.drawImage (bg, 0.0f, 0.0f, bounds.getWidth(), bounds.getHeight(),
                     0, 0, bg.getWidth(), bg.getHeight());
    }

    auto frame = bounds.reduced (10.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (frame.translated (0.0f, 1.5f), 12.0f, 2.0f);
    g.setColour (bypass ? greyMid.withAlpha (0.6f) : gold.withAlpha (0.85f));
    g.drawRoundedRectangle (frame, 12.0f, 1.4f);
    g.setColour (juce::Colours::white.withAlpha (bypass ? 0.05f : 0.13f));
    g.drawLine (frame.getX() + 12.0f, frame.getY() + 0.75f,
                frame.getRight() - 12.0f, frame.getY() + 0.75f, 1.0f);

    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.setFont (juce::Font (juce::FontOptions ("DejaVu Serif", 38.0f, juce::Font::plain)));
    g.drawText ("NuShine", 0, 6, getWidth(), 42, juce::Justification::centred);
    g.setColour (bypass ? juce::Colour (0xff9a9ba1) : gold);
    g.drawText ("NuShine", 0, 4, getWidth(), 42, juce::Justification::centred);
    g.setFont (juce::Font (13.0f));
    g.setColour (bypass ? greyMid : gold.withAlpha (0.9f));
    g.drawText ("by Nu Legacy", 0, 46, getWidth(), 16, juce::Justification::centred);

    // SHINE CURVE panel: thick bevelled black inset as approved.
    auto curvePanel = juce::Rectangle<float> (69.0f, 71.0f, 886.0f, 388.0f);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillRoundedRectangle (curvePanel.translated (0.0f, 4.0f).expanded (2.0f), 12.0f);
    {
        const auto& ptex = panelTexImg (bypass);
        g.setOpacity (1.0f);
        g.drawImage (ptex, curvePanel.getX(), curvePanel.getY(),
                     curvePanel.getWidth(), curvePanel.getHeight(),
                     0, 0, ptex.getWidth(), ptex.getHeight());
    }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xcc191a1e), 0.0f, curvePanel.getY(),
                                             juce::Colour (0xe608080a), 0.0f, curvePanel.getBottom(), false));
    g.fillRoundedRectangle (curvePanel, 10.0f);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (curvePanel.reduced (3.0f), 9.0f, 6.0f);
    g.setColour (juce::Colour (0xff232529).withAlpha (0.9f));
    g.drawRoundedRectangle (curvePanel.reduced (6.5f), 8.0f, 2.5f);
    g.setColour (bypass ? panelEdge : gold.withAlpha (0.55f));
    g.drawRoundedRectangle (curvePanel, 10.0f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (bypass ? 0.05f : 0.20f));
    g.drawLine (curvePanel.getX() + 12.0f, curvePanel.getY() + 4.0f,
                curvePanel.getRight() - 12.0f, curvePanel.getY() + 4.0f, 1.4f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawLine (curvePanel.getX() + 12.0f, curvePanel.getBottom() - 4.0f,
                curvePanel.getRight() - 12.0f, curvePanel.getBottom() - 4.0f, 2.0f);
    g.setColour (bypass ? greyMid : gold);
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("SHINE CURVE", curvePanel.getX() + 30.0f, curvePanel.getY() + 8.0f, 150.0f, 16.0f,
                juce::Justification::centredLeft);

    auto curveArea = juce::Rectangle<float> (88.0f, 102.0f, 848.0f, 337.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (curveArea.expanded (4.0f), 8.0f, 7.0f);
    g.setColour (juce::Colour (0xff2a2c31).withAlpha (0.9f));
    g.drawRoundedRectangle (curveArea.expanded (1.5f), 7.0f, 2.0f);
    drawCurveWindow (g, curveArea);

    // Bottom-row section dividers (approved still: thin gold rules).
    g.setColour (bypass ? panelEdge : gold.withAlpha (0.55f));
    for (float dx : { 213.0f, 438.0f, 615.0f, 812.0f })
        g.drawLine (dx, 478.0f, dx, 608.0f, 1.0f);

    // Section header bars (name + the section's ON pill, which is a
    // button component seated at the bar's right end).
    auto headerBar = [&g, bypass] (float x, float w, const char* name) {
        auto bar = juce::Rectangle<float> (x, 477.0f, w, 24.0f);
        g.setColour (juce::Colour (0xff0b0b0d).withAlpha (0.92f));
        g.fillRoundedRectangle (bar, 5.0f);
        g.setColour (bypass ? panelEdge : gold.withAlpha (0.7f));
        g.drawRoundedRectangle (bar, 5.0f, 1.0f);
        g.setColour (bypass ? greyMid : gold);
        g.setFont (juce::Font (13.0f, juce::Font::bold));
        g.drawText (name, (int) x + 16, 477, 130, 24, juce::Justification::centredLeft);
    };
    headerBar (232.0f, 200.0f, "DE-ESS");
    headerBar (444.0f, 168.0f, "AIR");
    headerBar (618.0f, 192.0f, "PRESENCE");

    drawMeter (g, juce::Rectangle<float> (46.0f, 478.0f, 104.0f, 130.0f), true,
               meterDecayIn[0], meterDecayIn[1]);
    drawMeter (g, juce::Rectangle<float> (874.0f, 478.0f, 124.0f, 130.0f), false,
               meterDecayOut[0], meterDecayOut[1]);

    const juce::String bullet = " " + juce::String::charToString ((juce::juce_wchar) 0x2022) + " ";
    g.setColour (bypass ? greyMid : gold);
    g.setFont (juce::Font (11.0f, juce::Font::bold));
    const int sr = (int) processor.getSampleRate();
    g.drawText ("SAMPLE RATE " + juce::String (sr / 1000) + "kHz" + bullet + "STEREO",
                38, getHeight() - 26, 340, 14, juce::Justification::centredLeft);
    g.drawText ("NuShine v1.0.0" + bullet + "by Nu Legacy",
                getWidth() - 378, getHeight() - 26, 340, 14, juce::Justification::centredRight);

    drawScrew (g, 33.0f, 89.0f, ! bypass);
    drawScrew (g, (float) getWidth() - 33.0f, 89.0f, ! bypass);
    drawScrew (g, 33.0f, (float) getHeight() - 44.0f, ! bypass);
    drawScrew (g, (float) getWidth() - 33.0f, (float) getHeight() - 44.0f, ! bypass);
}
