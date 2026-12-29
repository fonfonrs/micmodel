#pragma once

#include "DSPUtilities.h"

// Padrão polar em sinal MONO. Uma gravação mono não contém informação espacial,
// então isto NÃO simula o padrão de captação. É apenas um ajuste tonal
// aproximado associado ao padrão escolhido, pois o comportamento tonal
// varia com o ângulo e a distância da fonte.
enum class PolarSelection { Cardioid, Omni, Figure8 };

class PolarPatternProcessor
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        low.prepare (spec);
        high.prepare (spec);
        setPattern (PolarSelection::Cardioid, 0.0f);
    }

    void reset() { low.reset(); high.reset(); }

    // amount 0..1 escala o ajuste tonal
    void setPattern (PolarSelection pattern, float amount)
    {
        const float k = MicDSP::clampUnit (amount);
        float lowDb = 0.0f, highDb = 0.0f;
        switch (pattern)
        {
            case PolarSelection::Cardioid: break;
            case PolarSelection::Omni:     highDb = -1.5f * k; break;
            case PolarSelection::Figure8:  lowDb  =  1.0f * k; break;
        }
        low.state  = juce::dsp::IIR::Coefficients<float>::makeLowShelf  (sampleRate, 200.0,   0.707, MicDSP::dbToGain (lowDb));
        high.state = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sampleRate, 8000.0,  0.707, MicDSP::dbToGain (highDb));
    }

    template <typename Context>
    void process (Context& ctx)
    {
        low.process (ctx);
        high.process (ctx);
    }

private:
    double sampleRate = 44100.0;
    MicDSP::BandFilter low, high;
};
