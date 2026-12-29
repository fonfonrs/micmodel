#include "PresetManager.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state, juce::File userDirectory)
    : apvts (state), directory (userDirectory)
{
    directory.createDirectory();
}

const std::vector<FactoryPreset>& PresetManager::factory()
{
    static const std::vector<FactoryPreset> presets {
        //  name                  intensity proximity presence low   high  harmonic
        { "Natural Recording",     0.0f,    0.0f,     0.0f,    0.0f, 0.0f, 0.0f },
        { "Modern Vocal",          0.8f,    0.1f,     1.5f,    0.5f, 1.0f, 0.1f },
        { "Warm Vocal",            0.9f,    0.5f,     -0.5f,   1.5f, -1.0f, 0.3f },
        { "Bright Vocal",          0.8f,    0.0f,     2.5f,    -0.5f, 2.0f, 0.1f },
        { "Vintage Vocal",         1.0f,    0.4f,     -1.0f,   1.0f, -1.5f, 0.5f },
        { "Smooth Vocal",          0.7f,    0.3f,     -1.0f,   1.0f, -0.5f, 0.2f },
        { "Aggressive Vocal",      0.9f,    0.0f,     3.0f,    -1.0f, 1.5f, 0.6f },
        { "Rap / Trap",            0.9f,    0.6f,     2.0f,    1.5f, 0.5f, 0.4f },
        { "Pop",                   0.8f,    0.2f,     1.5f,    0.5f, 1.5f, 0.2f },
        { "R&B",                   0.9f,    0.6f,     0.5f,    1.5f, 0.0f, 0.3f },
        { "Drill",                 0.9f,    0.5f,     2.5f,    1.0f, 0.5f, 0.5f },
    };
    return presets;
}

juce::StringArray PresetManager::factoryNames() const
{
    juce::StringArray names;
    for (const auto& p : factory()) names.add (p.name);
    return names;
}

juce::StringArray PresetManager::userNames() const
{
    juce::StringArray names;
    for (const auto& f : directory.findChildFiles (juce::File::findFiles, false, "*.xml"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

void PresetManager::setParam (const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (apvts.getParameterRange (id).convertTo0to1 (value));
}

bool PresetManager::applyFactory (const juce::String& name)
{
    for (const auto& p : factory())
    {
        if (name == p.name)
        {
            setParam (ParamIDs::intensity, p.intensity);
            setParam (ParamIDs::proximity, p.proximity);
            setParam (ParamIDs::presence,  p.presence);
            setParam (ParamIDs::lowChar,   p.lowChar);
            setParam (ParamIDs::highChar,  p.highChar);
            setParam (ParamIDs::harmonic,  p.harmonic);
            return true;
        }
    }
    return false;
}

juce::String PresetManager::sanitize (const juce::String& name)
{
    const juce::String trimmed = name.trim();
    juce::String out;

    for (int i = 0; i < trimmed.length(); ++i)
    {
        const juce_wchar ch = trimmed[i];
        const bool keep = juce::CharacterFunctions::isLetterOrDigit (ch)
                          || ch == ' ' || ch == '-' || ch == '_';
        out += keep ? juce::String::charToString (ch) : juce::String ("_");
    }

    return out.isEmpty() ? juce::String ("Untitled") : out;
}

juce::File PresetManager::fileFor (const juce::String& name) const
{
    return directory.getChildFile (sanitize (name) + ".xml");
}

bool PresetManager::applyUser (const juce::String& name)
{
    auto file = fileFor (name);
    if (! file.existsAsFile()) return false;
    if (auto xml = juce::parseXML (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            return true;
        }
    }
    return false;
}

bool PresetManager::saveUser (const juce::String& name)
{
    if (auto xml = apvts.copyState().createXml())
        return xml->writeTo (fileFor (name));
    return false;
}

bool PresetManager::duplicateUser (const juce::String& sourceName, const juce::String& newName)
{
    auto src = fileFor (sourceName);
    auto dst = fileFor (newName);
    if (! src.existsAsFile() || dst.existsAsFile()) return false;
    return src.copyFileTo (dst);
}

bool PresetManager::deleteUser (const juce::String& name)
{
    return fileFor (name).deleteFile();
}

juce::File PresetManager::defaultUserDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("MicModelEngine").getChildFile ("Presets");
}
