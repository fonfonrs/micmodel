#pragma once

#include "DSPUtilities.h"
#include "../database/MicrophoneDatabase.h"

// Efeito de proximidade: reforço de graves ao aproximar a fonte.
// Aplica a diferença de proximidade entre origem e destino, escalada pela intensidade.
class ProximityProcessor
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        filter.prepare (spec);
        setAmount (nullptr, nullptr, 0.0f);
    }

    void reset() { filter.reset(); }

    void setAmount (const MicrophoneModel* source, const MicrophoneModel* target, float amount)
    {
        const float srcProx = source ? source->proximityDb : 0.0f;
        const float tgtProx = target ? target->proximityDb : 0.0f;
        const float gainDb  = (tgtProx - srcProx) * MicDSP::clampUnit (amount);
        filter.state = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sampleRate, 150.0, 0.6, MicDSP::dbToGain (gainDb));
    }

    template <typename Context>
    void process (Context& ctx) { filter.process (ctx); }

private:
    double sampleRate = 44100.0;
    MicDSP::BandFilter filter;
};
