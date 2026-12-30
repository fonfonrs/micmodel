#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    float peakOf (const juce::AudioBuffer<float>& b)
    {
        float p = 0.0f;
        for (int c = 0; c < b.getNumChannels(); ++c)
            p = juce::jmax (p, b.getMagnitude (c, 0, b.getNumSamples()));
        return p;
    }

    float rmsOf (const juce::AudioBuffer<float>& b, int numSamples)
    {
        if (b.getNumChannels() == 0 || numSamples == 0) return 0.0f;
        float meanSquare = 0.0f;
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            const float r = b.getRMSLevel (c, 0, numSamples);
            meanSquare += r * r;
        }
        return std::sqrt (meanSquare / (float) b.getNumChannels());
    }

    juce::StringArray micNames (const MicrophoneDatabase& db)
    {
        juce::StringArray names;
        for (const auto& m : db.all())
            names.add (m.referenceMaker == "-" ? m.name : m.referenceMaker + " " + m.name);
        return names;
    }
}

MicModelProcessor::MicModelProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createLayout (database))
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MicModelProcessor::createLayout (const MicrophoneDatabase& db)
{
    using P = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto unit = juce::NormalisableRange<float> (0.0f, 1.0f);

    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamIDs::source, 1 }, "Source Mic", micNames (db), 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamIDs::target, 1 }, "Target Mic", micNames (db), 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { ParamIDs::polar, 1 }, "Polar Pattern",
                                                             juce::StringArray { "Cardioid", "Omni", "Figure 8" }, 0));

    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::intensity, 1 },  "Model Intensity",          unit, 1.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::proximity, 1 },  "Proximity",                unit, 0.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::presence, 1 },   "Presence (dB)",            juce::NormalisableRange<float> (-6.0f, 6.0f), 0.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::lowChar, 1 },    "Low Frequency Character",  juce::NormalisableRange<float> (-6.0f, 6.0f), 0.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::highChar, 1 },   "High Frequency Character", juce::NormalisableRange<float> (-6.0f, 6.0f), 0.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::harmonic, 1 },   "Harmonic Character",       unit, 0.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::inputGain, 1 },  "Input Gain (dB)",          juce::NormalisableRange<float> (-24.0f, 24.0f), 0.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::outputGain, 1 }, "Output Gain (dB)",         juce::NormalisableRange<float> (-24.0f, 24.0f), 0.0f));
    layout.add (std::make_unique<P> (juce::ParameterID { ParamIDs::mix, 1 },        "Mix (Dry/Wet)",            unit, 1.0f));

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::bypass, 1 },     "Bypass",             false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { ParamIDs::compensate, 1 }, "Volume Compensation", true));

    return layout;
}

bool MicModelProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void MicModelProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    spectral.prepare (spec);
    proximity.prepare (spec);
    presence.prepare (spec);
    harmonic.prepare (spec);
    polar.prepare (spec);

    dryBuffer.setSize (2, samplesPerBlock, false, true, true);
    compensationGain.reset (sampleRate, 0.05);
    compensationGain.setCurrentAndTargetValue (1.0f);

    lastValues.fill (std::numeric_limits<float>::quiet_NaN());
    applyParameters();
}

bool MicModelProcessor::parametersChanged()
{
    const char* ids[] = { ParamIDs::source, ParamIDs::target, ParamIDs::intensity, ParamIDs::proximity,
                          ParamIDs::presence, ParamIDs::lowChar, ParamIDs::highChar, ParamIDs::harmonic,
                          ParamIDs::polar, ParamIDs::inputGain, ParamIDs::outputGain, ParamIDs::mix,
                          ParamIDs::bypass, ParamIDs::compensate };
    bool changed = false;
    for (size_t i = 0; i < lastValues.size(); ++i)
    {
        const float v = apvts.getRawParameterValue (ids[i])->load();
        if (v != lastValues[i]) { lastValues[i] = v; changed = true; }
    }
    return changed;
}

void MicModelProcessor::applyParameters()
{
    const auto& mics = database.all();
    const int s = juce::jlimit (0, (int) mics.size() - 1, (int) apvts.getRawParameterValue (ParamIDs::source)->load());
    const int t = juce::jlimit (0, (int) mics.size() - 1, (int) apvts.getRawParameterValue (ParamIDs::target)->load());
    const auto* src = &mics[(size_t) s];
    const auto* tgt = &mics[(size_t) t];

    const float intensity = apvts.getRawParameterValue (ParamIDs::intensity)->load();
    spectral.setCorrection (src, tgt, intensity,
                            apvts.getRawParameterValue (ParamIDs::lowChar)->load(),
                            apvts.getRawParameterValue (ParamIDs::highChar)->load());
    proximity.setAmount (src, tgt, apvts.getRawParameterValue (ParamIDs::proximity)->load());
    presence.setPresenceDb (apvts.getRawParameterValue (ParamIDs::presence)->load());
    harmonic.setAmount (apvts.getRawParameterValue (ParamIDs::harmonic)->load());
    polar.setPattern (static_cast<PolarSelection> ((int) apvts.getRawParameterValue (ParamIDs::polar)->load()), intensity);
}

void MicModelProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    inputLevel.store (peakOf (buffer));

    if (apvts.getRawParameterValue (ParamIDs::bypass)->load() > 0.5f)
    {
        outputLevel.store (inputLevel.load());
        return;
    }

    if (parametersChanged())
        applyParameters();

    // Recria o buffer só se o host mandar um bloco maior que o preparado.
    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize (2, numSamples, false, true, true);

    for (int c = 0; c < juce::jmin (numChannels, 2); ++c)
        dryBuffer.copyFrom (c, 0, buffer, c, 0, numSamples);

    const float inGain  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue (ParamIDs::inputGain)->load());
    const float outGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue (ParamIDs::outputGain)->load());
    const float mix     = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue (ParamIDs::mix)->load());

    buffer.applyGain (inGain);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    spectral.process (ctx);
    proximity.process (ctx);
    presence.process (ctx);
    polar.process (ctx);
    harmonic.process (ctx);

    // Compensação de volume: iguala o RMS processado ao RMS da entrada, com suavização.
    if (apvts.getRawParameterValue (ParamIDs::compensate)->load() > 0.5f)
    {
        const float dryRms = rmsOf (dryBuffer, numSamples);
        const float wetRms = rmsOf (buffer, numSamples);
        const float target = (wetRms > 1.0e-6f) ? juce::jlimit (0.25f, 4.0f, dryRms / wetRms) : 1.0f;
        compensationGain.setTargetValue (target);
    }
    else
    {
        compensationGain.setTargetValue (1.0f);
    }
    buffer.applyGain (compensationGain.getNextValue());

    // Mix dry/wet
    buffer.applyGain (mix);
    for (int c = 0; c < numChannels; ++c)
        buffer.addFrom (c, 0, dryBuffer, juce::jmin (c, 1), 0, numSamples, 1.0f - mix);

    buffer.applyGain (outGain);
    outputLevel.store (peakOf (buffer));
}

juce::AudioProcessorEditor* MicModelProcessor::createEditor()
{
    return new MicModelEditor (*this);
}

void MicModelProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MicModelProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MicModelProcessor();
}
