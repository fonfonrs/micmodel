#include "PluginEditor.h"

namespace
{
    constexpr int userPresetIdBase = 1000;
}

MicModelEditor::MicModelEditor (MicModelProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      presets (p.apvts, PresetManager::defaultUserDirectory())
{
    setSize (980, 620);

    const auto& mics = processor.getDatabase().all();
    juce::StringArray micNames;
    for (const auto& m : mics)
        micNames.add (m.referenceMaker == "-" ? m.name : m.referenceMaker + " " + m.name);

    for (auto* box : { &sourceBox, &targetBox })
    {
        box->addItemList (micNames, 1);
        addAndMakeVisible (*box);
    }
    polarBox.addItemList ({ "Cardioid", "Omni", "Figure 8" }, 1);
    addAndMakeVisible (polarBox);

    addAndMakeVisible (presetBox);
    refreshPresetList();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id <= 0) return;
        if (id < userPresetIdBase)
        {
            presets.applyFactory (presetBox.getItemText (id - 1));
            currentUserPreset = {};
        }
        else
        {
            currentUserPreset = presetBox.getItemText (id - userPresetIdBase - 1);
            presets.applyUser (currentUserPreset);
        }
    };

    addSlider (intensity,  ParamIDs::intensity,  "Model Intensity");
    addSlider (proximity,  ParamIDs::proximity,  "Proximity");
    addSlider (presence,   ParamIDs::presence,   "Presence dB");
    addSlider (lowChar,    ParamIDs::lowChar,    "Low Character");
    addSlider (highChar,   ParamIDs::highChar,   "High Character");
    addSlider (harmonic,   ParamIDs::harmonic,   "Harmonic");
    addSlider (inputGain,  ParamIDs::inputGain,  "Input dB");
    addSlider (outputGain, ParamIDs::outputGain, "Output dB");
    addSlider (mix,        ParamIDs::mix,        "Mix");

    addAndMakeVisible (bypassButton);
    addAndMakeVisible (compensateButton);
    addAndMakeVisible (presetName);
    presetName.setTextToShowWhenEmpty ("Nome do preset", juce::Colours::grey);

    for (auto* b : { &saveButton, &duplicateButton, &deleteButton })
        addAndMakeVisible (*b);

    saveButton.onClick = [this]
    {
        if (presets.saveUser (presetName.getText()))
        {
            currentUserPreset = PresetManager::sanitize (presetName.getText());
            refreshPresetList();
        }
    };
    duplicateButton.onClick = [this]
    {
        if (currentUserPreset.isNotEmpty() && presets.duplicateUser (currentUserPreset, presetName.getText()))
            refreshPresetList();
    };
    deleteButton.onClick = [this]
    {
        if (currentUserPreset.isNotEmpty() && presets.deleteUser (currentUserPreset))
        {
            currentUserPreset = {};
            refreshPresetList();
        }
    };

    sourceAtt   = std::make_unique<ComboAtt> (processor.apvts, ParamIDs::source, sourceBox);
    targetAtt   = std::make_unique<ComboAtt> (processor.apvts, ParamIDs::target, targetBox);
    polarAtt    = std::make_unique<ComboAtt> (processor.apvts, ParamIDs::polar, polarBox);
    bypassAtt   = std::make_unique<ButtonAtt> (processor.apvts, ParamIDs::bypass, bypassButton);
    compensateAtt = std::make_unique<ButtonAtt> (processor.apvts, ParamIDs::compensate, compensateButton);

    presetBox.setTextWhenNothingSelected ("Selecionar preset");

    resized();
    startTimerHz (30);
}

MicModelEditor::~MicModelEditor()
{
    stopTimer();
}

void MicModelEditor::addSlider (juce::Slider& s, const char* paramId, const juce::String& label)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    s.setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (0xff4fc3f7));
    s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a4048));
    s.setColour (juce::Slider::thumbColourId,               juce::Colour (0xffe6e6e6));
    s.setColour (juce::Slider::textBoxTextColourId,         juce::Colours::lightgrey);
    s.setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colour (0xff1d2127));
    s.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    addAndMakeVisible (s);
    sliderAtts.push_back (std::make_unique<SliderAtt> (processor.apvts, paramId, s));

    knobOrder.push_back (&s);
    labels.push_back (std::make_unique<juce::Label> ());
    labels.back()->setText (label, juce::dontSendNotification);
    labels.back()->setJustificationType (juce::Justification::centred);
    labels.back()->setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    labels.back()->setFont (juce::FontOptions (12.0f));
    addAndMakeVisible (*labels.back());
}

void MicModelEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    const auto factoryNames = presets.factoryNames();
    for (int i = 0; i < factoryNames.size(); ++i)
        presetBox.addItem (factoryNames[i], i + 1);

    const auto userNames = presets.userNames();
    for (int i = 0; i < userNames.size(); ++i)
        presetBox.addItem ("[Usuário] " + userNames[i], userPresetIdBase + i + 1);
}

void MicModelEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff111316));
    g.setColour (juce::Colour (0xff1d2127));
    g.fillRoundedRectangle (juce::Rectangle<float> (16, 16, 948, 588), 10.0f);

    g.setColour (juce::Colour (0xff4fc3f7));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("MicModel Engine  build 3", 32, 26, 600, 30, juce::Justification::left);

    // Medidores simples de entrada e saída
    const auto meter = [&g] (float level, int x, const char* label)
    {
        const float db = juce::Decibels::gainToDecibels (level, -60.0f);
        const float norm = juce::jmap (db, -60.0f, 0.0f, 0.0f, 1.0f);
        g.setColour (juce::Colours::darkgrey);
        g.fillRect (x, 90, 14, 300);
        g.setColour (juce::Colour (0xff4fc3f7));
        g.fillRect (x, juce::roundToInt (390 - norm * 300), 14, juce::roundToInt (norm * 300));
        g.setColour (juce::Colours::lightgrey);
        g.setFont (12.0f);
        g.drawText (label, x - 6, 396, 26, 16, juce::Justification::centred);
    };
    meter (processor.getInputLevel(), 900, "IN");
    meter (processor.getOutputLevel(), 930, "OUT");
}

void MicModelEditor::resized()
{
    auto area = getLocalBounds().reduced (32);
    area.removeFromTop (44);

    auto top = area.removeFromTop (60);
    presetBox.setBounds (top.removeFromLeft (300).reduced (0, 12));
    presetName.setBounds (top.removeFromLeft (200).reduced (8, 14));
    saveButton.setBounds (top.removeFromLeft (90).reduced (4, 14));
    duplicateButton.setBounds (top.removeFromLeft (100).reduced (4, 14));
    deleteButton.setBounds (top.removeFromLeft (90).reduced (4, 14));

    auto mics = area.removeFromTop (110);
    sourceBox.setBounds (mics.removeFromLeft (230).reduced (8, 30));
    targetBox.setBounds (mics.removeFromLeft (230).reduced (8, 30));
    polarBox.setBounds (mics.removeFromLeft (140).reduced (8, 30));
    bypassButton.setBounds (mics.removeFromLeft (90).reduced (4, 34));
    compensateButton.setBounds (mics.removeFromLeft (160).reduced (4, 34));

    auto knobs = area.removeFromTop (320);
    for (size_t i = 0; i < knobOrder.size(); ++i)
    {
        auto cell = knobs.removeFromLeft (93);
        labels[i]->setBounds (cell.removeFromTop (36));
        knobOrder[i]->setBounds (cell);
    }
}
