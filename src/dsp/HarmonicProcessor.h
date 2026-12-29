#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

// Saturação harmônica suave por waveshaping (tanh), com mistura seca/processada.
// LIMITAÇÃO: sem oversampling ainda. Com drive alto, pode haver aliasing.
// Oversampling 2x/4x é pendente e deve entrar antes da versão final.
class HarmonicProcessor
{
public:
    void prepare (const juce::dsp::ProcessSpec&) {}
    void reset() {}

    // amount 0..1: 0 desliga; 1 aplica o drive máximo (k = 4).
    void setAmount (float amount)
    {
        amount01 = juce::jlimit (0.0f, 1.0f, amount);
    }

    template <typename Context>
    void process (Context& ctx)
    {
        if (amount01 <= 0.0f)
            return;

        auto&& block = ctx.getOutputBlock();
        const float k = 1.0f + 3.0f * amount01;
        const float norm = std::tanh (k);
        const float mix = amount01;

        for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
        {
            auto* d = block.getChannelPointer (ch);
            for (size_t i = 0; i < block.getNumSamples(); ++i)
            {
                const float dry = d[i];
                const float wet = std::tanh (k * dry) / norm;
                d[i] = dry + mix * (wet - dry);
            }
        }
    }

private:
    float amount01 = 0.0f;
};
