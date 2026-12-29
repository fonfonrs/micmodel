#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

#include "../core/ParamIDs.h"

// Presets de fábrica. Estes valores são pontos de partida de design para
// cada categoria, não medições de microfones. Ajuste por ouvido.
struct FactoryPreset
{
    const char* name;
    float intensity, proximity, presence, lowChar, highChar, harmonic;
};

class PresetManager
{
public:
    PresetManager (juce::AudioProcessorValueTreeState& state, juce::File userDirectory);

    static const std::vector<FactoryPreset>& factory();
    juce::StringArray factoryNames() const;
    juce::StringArray userNames() const;

    bool applyFactory (const juce::String& name);
    bool applyUser (const juce::String& name);
    bool saveUser (const juce::String& name);
    bool duplicateUser (const juce::String& sourceName, const juce::String& newName);
    bool deleteUser (const juce::String& name);

    juce::File fileFor (const juce::String& name) const;
    static juce::String sanitize (const juce::String& name);

    static juce::File defaultUserDirectory();

private:
    void setParam (const char* id, float value);

    juce::AudioProcessorValueTreeState& apvts;
    juce::File directory;
};
