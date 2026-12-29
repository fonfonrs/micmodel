#pragma once

#include "DSPUtilities.h"
#include "../database/MicrophoneDatabase.h"

// Correção tonal entre microfone de origem e destino.
// Três bandas (graves 100 Hz, presença 3,5 kHz, ar 10 kHz) mais ajustes manuais
// de caráter de graves e agudos. Equalização de alta resolução com curvas
// interpoladas ainda não existe: é a próxima evolução.
class SpectralModeling
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        low.prepare (spec);
        presence.prepare (spec);
        air.prepare (spec);
        setCorrection (nullptr, nullptr, 0.0f);
    }

    void reset()
    {
        low.reset();
        presence.reset();
        air.reset();
    }

    // Recalcula as bandas. makeX() aloca coeficientes: chamar só quando
    // um parâmetro muda, nunca a cada amostra.
    void setCorrection (const MicrophoneModel* source, const MicrophoneModel* target,
                        float intensity, float extraLowDb = 0.0f, float extraHighDb = 0.0f)
    {
        const float srcLow  = source ? source->lowShelfDb : 0.0f;
        const float srcPres = source ? source->presenceDb : 0.0f;
        const float srcAir  = source ? source->airDb      : 0.0f;
        const float tgtLow  = target ? target->lowShelfDb : 0.0f;
        const float tgtPres = target ? target->presenceDb : 0.0f;
        const float tgtAir  = target ? target->airDb      : 0.0f;

        const float k = MicDSP::clampUnit (intensity);
        const float gLow  = (tgtLow  - srcLow)  * k + juce::jlimit (-6.0f, 6.0f, extraLowDb);
        const float gPres = (tgtPres - srcPres) * k;
        const float gAir  = (tgtAir  - srcAir)  * k + juce::jlimit (-6.0f, 6.0f, extraHighDb);

        low.state      = juce::dsp::IIR::Coefficients<float>::makeLowShelf  (sampleRate, 100.0,   0.707, MicDSP::dbToGain (gLow));
        presence.state = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, 3500.0, 0.8,   MicDSP::dbToGain (gPres));
        air.state      = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sampleRate, 10000.0, 0.707, MicDSP::dbToGain (gAir));
    }

    template <typename Context>
    void process (Context& ctx)
    {
        low.process (ctx);
        presence.process (ctx);
        air.process (ctx);
    }

private:
    double sampleRate = 44100.0;
    MicDSP::BandFilter low, presence, air;
};
