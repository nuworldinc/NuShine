#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout NuShineProcessor::createParameterLayout()
{
    using P = juce::AudioParameterFloat;
    using B = juce::AudioParameterBool;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctText = [] (float v, int) { return juce::String ((int) std::round (v)) + " %"; };
    auto khzText = [] (float v, int) { return juce::String (v, 1) + " kHz"; };
    auto plusDbText = [] (float v, int) { return "+" + juce::String (v, 1) + " dB"; };
    auto dbText = [] (float v, int) { return juce::String (v, 1) + " dB"; };

    params.push_back (std::make_unique<B> ("shineOn", "Shine On", true));
    params.push_back (std::make_unique<B> ("bypass", "Bypass", false));
    params.push_back (std::make_unique<B> ("deessOn", "De-Ess On", true));
    params.push_back (std::make_unique<P> ("deessAmount", "De-Ess Amount",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 55.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (pctText)));
    params.push_back (std::make_unique<P> ("deessFreq", "De-Ess Freq",
        juce::NormalisableRange<float> (3.0f, 10.0f, 0.05f), 6.5f,
        juce::AudioParameterFloatAttributes().withLabel ("kHz").withStringFromValueFunction (khzText)));
    params.push_back (std::make_unique<B> ("deessListen", "De-Ess Listen", false));
    params.push_back (std::make_unique<B> ("airOn", "Air On", true));
    params.push_back (std::make_unique<P> ("airAmount", "Air Amount",
        juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f), 3.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (plusDbText)));
    params.push_back (std::make_unique<B> ("presOn", "Presence On", true));
    params.push_back (std::make_unique<P> ("presAmount", "Presence Amount",
        juce::NormalisableRange<float> (0.0f, 8.0f, 0.1f), 2.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (plusDbText)));
    params.push_back (std::make_unique<P> ("output", "Output",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText)));
    return { params.begin(), params.end() };
}

NuShineProcessor::NuShineProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "NuShineParams", createParameterLayout())
{
    shineOnParam     = parameters.getRawParameterValue ("shineOn");
    bypassParam      = parameters.getRawParameterValue ("bypass");
    deessOnParam     = parameters.getRawParameterValue ("deessOn");
    deessAmountParam = parameters.getRawParameterValue ("deessAmount");
    deessFreqParam   = parameters.getRawParameterValue ("deessFreq");
    deessListenParam = parameters.getRawParameterValue ("deessListen");
    airOnParam       = parameters.getRawParameterValue ("airOn");
    airAmountParam   = parameters.getRawParameterValue ("airAmount");
    presOnParam      = parameters.getRawParameterValue ("presOn");
    presAmountParam  = parameters.getRawParameterValue ("presAmount");
    outputParam      = parameters.getRawParameterValue ("output");
}

bool NuShineProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && out == juce::AudioChannelSet::stereo();
}

void NuShineProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    setLatencySamples (0); // zero-latency IIR chain — honest 0
    juce::dsp::ProcessSpec spec { sampleRate, 512, 2 };
    for (auto& f : bandFilters) { f.prepare (spec); f.reset(); }
    for (auto& f : presFilters) { f.prepare (spec); f.reset(); }
    for (auto& f : airFilters)  { f.prepare (spec); f.reset(); }
    bandEnv = { 0.0, 0.0 };
    grLinState = { 1.0, 1.0 };
    smoothDeessAmount = *deessAmountParam;
    smoothDeessFreqKhz = *deessFreqParam;
    smoothAirDb = *airAmountParam;
    smoothPresDb = *presAmountParam;
    smoothOutLin = juce::Decibels::decibelsToGain ((double) *outputParam);
    refreshCoefficients();
    deessGrDb.store (0.0f);
    outPeakHoldDb.store (-120.0f);
}

void NuShineProcessor::refreshCoefficients()
{
    const double sr = currentSampleRate;
    auto band = IIRCoeffs::makeBandPass (sr, smoothDeessFreqKhz * 1000.0, 1.2);
    auto pres = IIRCoeffs::makePeakFilter (sr, 3500.0, 0.8,
                                           juce::Decibels::decibelsToGain (smoothPresDb));
    auto air  = IIRCoeffs::makeHighShelf (sr, 10000.0, 0.70710678118654752,
                                          juce::Decibels::decibelsToGain (smoothAirDb));
    for (auto& f : bandFilters) f.coefficients = band;
    for (auto& f : presFilters) f.coefficients = pres;
    for (auto& f : airFilters)  f.coefficients = air;
}

double NuShineProcessor::getCurveDb (double freq) const
{
    const double sr = currentSampleRate;
    double db = 0.0;
    if (isPresOn())
    {
        auto c = IIRCoeffs::makePeakFilter (sr, 3500.0, 0.8,
                                            juce::Decibels::decibelsToGain ((double) *presAmountParam));
        db += juce::Decibels::gainToDecibels (c->getMagnitudeForFrequency (freq, sr), -60.0);
    }
    if (isAirOn())
    {
        auto c = IIRCoeffs::makeHighShelf (sr, 10000.0, 0.70710678118654752,
                                           juce::Decibels::decibelsToGain ((double) *airAmountParam));
        db += juce::Decibels::gainToDecibels (c->getMagnitudeForFrequency (freq, sr), -60.0);
    }
    if (isDeessOn())
    {
        // Notch at the de-ess frequency, depth = live GR, ~half-octave wide.
        const double gr = (double) getDeessGrDb(); // <= 0
        if (gr < -0.05)
        {
            const double oct = std::log2 (freq / ((double) *deessFreqParam * 1000.0));
            db += gr * std::exp (-0.5 * (oct / 0.38) * (oct / 0.38));
        }
    }
    return db;
}

//==============================================================================
void NuShineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    float inPk[2] = { 0.0f, 0.0f };
    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* d = buffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
            inPk[juce::jmin (1, ch)] = juce::jmax (inPk[juce::jmin (1, ch)], std::abs (d[i]));
    }
    inPeaks[0].store (inPk[0]); inPeaks[1].store (inPk[numCh > 1 ? 1 : 0]);

    if (isBypassed() || ! isShineOn())
    {
        // Bit-exact pass-through (bypass, or SHINE ON off = dry).
        outPeaks[0].store (inPk[0]); outPeaks[1].store (inPk[numCh > 1 ? 1 : 0]);
        const float pkDb = juce::Decibels::gainToDecibels (juce::jmax (inPk[0], inPk[numCh > 1 ? 1 : 0]), -120.0f);
        if (pkDb > outPeakHoldDb.load()) outPeakHoldDb.store (pkDb);
        if (isBypassed()) deessGrDb.store (0.0f);
        return;
    }

    const double sr = currentSampleRate;
    const bool deessOn = isDeessOn();
    const bool listen = deessOn && isDeessListen();
    const bool presActive = isPresOn() && *presAmountParam > 0.001f;
    const bool airActive  = isAirOn()  && *airAmountParam  > 0.001f;

    // Per-block parameter smoothing toward the knob targets (the smoothed
    // values also drive the coefficients refreshed below).
    const double blockCoeff = 1.0 - std::exp (-(double) numSamples / (0.020 * sr)); // ~20 ms
    smoothDeessAmount  += blockCoeff * ((double) *deessAmountParam - smoothDeessAmount);
    smoothDeessFreqKhz += blockCoeff * ((double) *deessFreqParam - smoothDeessFreqKhz);
    smoothAirDb        += blockCoeff * ((double) *airAmountParam - smoothAirDb);
    smoothPresDb       += blockCoeff * ((double) *presAmountParam - smoothPresDb);
    smoothOutLin       += blockCoeff * (juce::Decibels::decibelsToGain ((double) *outputParam) - smoothOutLin);
    refreshCoefficients();

    // De-esser detector constants.
    const double thrDb = -0.40 * smoothDeessAmount;      // sensitivity -> threshold
    const double envAttack  = 1.0 - std::exp (-1.0 / (0.001 * sr)); // ~1 ms
    const double envRelease = 1.0 - std::exp (-1.0 / (0.060 * sr)); // ~60 ms
    const bool amountZero = smoothDeessAmount < 0.25;

    float outPk[2] = { 0.0f, 0.0f };
    double worstGrDb = 0.0;

    for (int ch = 0; ch < numCh; ++ch)
    {
        const int ci = juce::jmin (1, ch);
        auto* d = buffer.getWritePointer (ch);
        auto& bandF = bandFilters[(size_t) ci];
        auto& presF = presFilters[(size_t) ci];
        auto& airF  = airFilters[(size_t) ci];
        double& env = bandEnv[(size_t) ci];
        double& grLin = grLinState[(size_t) ci];

        for (int i = 0; i < numSamples; ++i)
        {
            const float in = d[i];
            float x = in;

            if (deessOn)
            {
                const float band = bandF.processSample (in);
                const double a = std::abs ((double) band);
                env += (a > env ? envAttack : envRelease) * (a - env);
                double targetDb = 0.0;
                if (! amountZero)
                {
                    const double envDb = juce::Decibels::gainToDecibels (env, -80.0);
                    const double over = envDb - thrDb;
                    if (over > 0.0)
                        targetDb = juce::jmax (-12.0, -0.5 * over); // soft ratio, -12 dB cap
                }
                const double targetLin = juce::Decibels::decibelsToGain (targetDb);
                grLin += (targetLin < grLin ? envAttack : envRelease) * (targetLin - grLin);
                if (listen)
                    x = (float) ((double) band * (1.0 - grLin)); // what is being removed
                else
                    x = (float) ((double) in + (double) band * (grLin - 1.0));
                worstGrDb = juce::jmin (worstGrDb, juce::Decibels::gainToDecibels (grLin, -60.0));
            }

            if (! listen)
            {
                if (presActive) x = presF.processSample (x);
                if (airActive)  x = airF.processSample (x);
            }

            const float out = (float) ((double) x * smoothOutLin);
            d[i] = out;
            outPk[ci] = juce::jmax (outPk[ci], std::abs (out));
        }
    }

    if (deessOn) deessGrDb.store ((float) worstGrDb);
    else deessGrDb.store (0.0f);

    outPeaks[0].store (outPk[0]); outPeaks[1].store (outPk[numCh > 1 ? 1 : 0]);
    const float pkDb = juce::Decibels::gainToDecibels (juce::jmax (outPk[0], outPk[numCh > 1 ? 1 : 0]), -120.0f);
    if (pkDb > outPeakHoldDb.load()) outPeakHoldDb.store (pkDb);
}

juce::AudioProcessorEditor* NuShineProcessor::createEditor()
{
    return new NuShineEditor (*this);
}

void NuShineProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void NuShineProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NuShineProcessor();
}
