#pragma once

#include "PluginProcessor.h"
#include "../presets/PresetManager.h"

// Interface funcional. A versão visual premium (curva de resposta animada,
// knobs customizados, seletores com foto) é a etapa seguinte.
class MicModelEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MicModelEditor (MicModelProcessor&);
    ~MicModelEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }
    void refreshPresetList();
    void addSlider (juce::Slider& s, const char* paramId, const juce::String& label);

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    MicModelProcessor& processor;
    PresetManager presets;
    juce::String currentUserPreset;

    juce::ComboBox sourceBox, targetBox, polarBox, presetBox;
    juce::Slider intensity, proximity, presence, lowChar, highChar, harmonic, inputGain, outputGain, mix;
    juce::ToggleButton bypassButton { "Bypass" }, compensateButton { "Compensar volume" };
    juce::TextButton saveButton { "Salvar" }, duplicateButton { "Duplicar" }, deleteButton { "Excluir" };
    juce::TextEditor presetName;

    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    std::unique_ptr<ComboAtt> sourceAtt, targetAtt, polarAtt;
    std::unique_ptr<ButtonAtt> bypassAtt, compensateAtt;

    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<juce::Slider*> knobOrder;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MicModelEditor)
};
