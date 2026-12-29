#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include "../src/dsp/DSPUtilities.h"
#include "../src/dsp/HarmonicProcessor.h"
#include "../src/dsp/SpectralModeling.h"
#include "../src/database/MicrophoneDatabase.h"

struct DSPTests : public juce::UnitTest
{
    DSPTests() : juce::UnitTest ("DSP") {}

    static bool allFinite (const juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (c, i))) return false;
        return true;
    }

    void runTest() override
    {
        beginTest ("conversão dB");
        expectWithinAbsoluteError (MicDSP::dbToGain (0.0f), 1.0f, 1.0e-6f);
        expectWithinAbsoluteError (MicDSP::dbToGain (20.0f), 10.0f, 1.0e-4f);
        expectWithinAbsoluteError (MicDSP::dbToGain (-20.0f), 0.1f, 1.0e-5f);

        beginTest ("saturação com amount 0 não altera o sinal");
        {
            HarmonicProcessor h;
            h.setAmount (0.0f);
            juce::AudioBuffer<float> buf (2, 512);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i) buf.setSample (c, i, std::sin (0.1f * (float) i));
            auto copy = buf;
            juce::dsp::AudioBlock<float> block (buf);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            h.process (ctx);
            bool same = true;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    if (buf.getSample (c, i) != copy.getSample (c, i)) same = false;
            expect (same, "amount 0 deve ser passagem direta");
        }

        for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            for (int bs : { 32, 256, 1024 })
            {
                beginTest ("espectral estável em sr=" + juce::String (sr) + " buffer=" + juce::String (bs));
                MicrophoneDatabase db;
                SpectralModeling s;
                juce::dsp::ProcessSpec spec { sr, (juce::uint32) bs, 2 };
                s.prepare (spec);
                s.setCorrection (db.findById ("shure-sm57"), db.findById ("neumann-u87-ai"), 1.0f, 2.0f, -2.0f);

                juce::AudioBuffer<float> buf (2, bs);
                for (int block = 0; block < 20; ++block)
                {
                    for (int c = 0; c < 2; ++c)
                        for (int i = 0; i < bs; ++i)
                            buf.setSample (c, i, 0.5f * std::sin (juce::MathConstants<float>::twoPi * 440.0f * (float) (block * bs + i) / (float) sr));
                    juce::dsp::AudioBlock<float> block_ (buf);
                    juce::dsp::ProcessContextReplacing<float> ctx (block_);
                    s.process (ctx);
                    expect (allFinite (buf), "valor não finito na saída");
                }
            }
        }
    }
};

static DSPTests dspTests;
