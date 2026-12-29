#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <limits>

#include "ParamIDs.h"
#include "../database/MicrophoneDatabase.h"
#include "../dsp/SpectralModeling.h"
#include "../dsp/ProximityProcessor.h"
#include "../dsp/PresenceProcessor.h"
#include "../dsp/HarmonicProcessor.h"
#include "../dsp/PolarPatternProcessor.h"

class MicModelProcessor : public juce::AudioProcessor
{
public:
    MicModelProcessor();
    ~MicModelProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MicModel Engine"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout (const MicrophoneDatabase& db);

    const MicrophoneDatabase& getDatabase() const noexcept { return database; }
    float getInputLevel() const noexcept  { return inputLevel.load(); }
    float getOutputLevel() const noexcept { return outputLevel.load(); }

private:
    void applyParameters();
    bool parametersChanged();

    // database precisa vir ANTES de apvts: o layout usa os nomes dos microfones.
    MicrophoneDatabase database;

public:
    juce::AudioProcessorValueTreeState apvts;

private:

    SpectralModeling spectral;
    ProximityProcessor proximity;
    PresenceProcessor presence;
    HarmonicProcessor harmonic;
    PolarPatternProcessor polar;

    juce::AudioBuffer<float> dryBuffer;
    juce::SmoothedValue<float> compensationGain { 1.0f };
    std::array<float, 14> lastValues {};

    std::atomic<float> inputLevel { 0.0f }, outputLevel { 0.0f };
    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MicModelProcessor)
};
