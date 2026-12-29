#include <juce_core/juce_core.h>
#include "../src/core/PluginProcessor.h"
#include "../src/presets/PresetManager.h"

struct PresetTests : public juce::UnitTest
{
    PresetTests() : juce::UnitTest ("Presets") {}

    void runTest() override
    {
        beginTest ("11 categorias de fábrica");
        expect (PresetManager::factory().size() == 11, "devem existir 11 presets de fábrica");

        beginTest ("valores de presets dentro da faixa do parâmetro");
        MicModelProcessor p;
        for (const auto& preset : PresetManager::factory())
        {
            const auto checkRange = [&] (const char* id, float v)
            {
                const auto r = p.apvts.getParameterRange (id);
                expect (v >= r.start && v <= r.end, juce::String (preset.name) + ": " + id + " fora da faixa");
            };
            checkRange (ParamIDs::intensity, preset.intensity);
            checkRange (ParamIDs::proximity, preset.proximity);
            checkRange (ParamIDs::presence, preset.presence);
            checkRange (ParamIDs::lowChar, preset.lowChar);
            checkRange (ParamIDs::highChar, preset.highChar);
            checkRange (ParamIDs::harmonic, preset.harmonic);
        }

        beginTest ("salvar, aplicar, duplicar e excluir preset de usuário");
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getChildFile ("MicModelTests_" + juce::String (juce::Random::getSystemRandom().nextInt()));
        {
            PresetManager pm (p.apvts, dir);

            p.apvts.getParameter (ParamIDs::presence)->setValueNotifyingHost (
                p.apvts.getParameterRange (ParamIDs::presence).convertTo0to1 (3.0f));
            expect (pm.saveUser ("Teste A"), "falha ao salvar");

            p.apvts.getParameter (ParamIDs::presence)->setValueNotifyingHost (
                p.apvts.getParameterRange (ParamIDs::presence).convertTo0to1 (-4.0f));
            expect (pm.applyUser ("Teste A"), "falha ao aplicar");
            expectWithinAbsoluteError (p.apvts.getRawParameterValue (ParamIDs::presence)->load(), 3.0f, 0.01f);

            expect (pm.duplicateUser ("Teste A", "Teste B"), "falha ao duplicar");
            expect (pm.userNames().contains ("Teste B"), "duplicata não aparece na lista");
            expect (pm.deleteUser ("Teste B"), "falha ao excluir");
            expect (! pm.userNames().contains ("Teste B"), "preset excluído ainda aparece");
        }
        dir.deleteRecursively();

        beginTest ("estado persiste via XML");
        {
            juce::MemoryBlock block;
            p.getStateInformation (block);
            MicModelProcessor q;
            q.setStateInformation (block.getData(), (int) block.getSize());
            expectWithinAbsoluteError (q.apvts.getRawParameterValue (ParamIDs::presence)->load(),
                                       p.apvts.getRawParameterValue (ParamIDs::presence)->load(), 0.01f);
        }

        beginTest ("processBlock com buffers de tamanhos variados não gera NaN");
        {
            MicModelProcessor proc;
            proc.setPlayConfigDetails (2, 2, 48000.0, 512);
            proc.prepareToPlay (48000.0, 512);
            for (int bs : { 1, 64, 511, 512 })
            {
                juce::AudioBuffer<float> buf (2, bs);
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < bs; ++i) buf.setSample (c, i, 0.3f);
                juce::MidiBuffer midi;
                proc.processBlock (buf, midi);
                bool finite = true;
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < bs; ++i)
                        if (! std::isfinite (buf.getSample (c, i))) finite = false;
                expect (finite, "valor não finito com bloco de " + juce::String (bs));
            }
        }
    }
};

static PresetTests presetTests;
