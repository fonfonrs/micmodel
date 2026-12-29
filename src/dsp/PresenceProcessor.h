#pragma once

#include "DSPUtilities.h"

// Controle de presença (região de inteligibilidade vocal, ~3,5 kHz).
// Ganho do usuário em dB, de -6 a +6. Filtro de sino com Q moderado
// para não agredir a voz.
class PresenceProcessor
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        filter.prepare (spec);
        setPresenceDb (0.0f);
    }

    void reset() { filter.reset(); }

    void setPresenceDb (float db)
    {
        const float clamped = juce::jlimit (-6.0f, 6.0f, db);
        filter.state = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, 3500.0, 0.9, MicDSP::dbToGain (clamped));
    }

    template <typename Context>
    void process (Context& ctx) { filter.process (ctx); }

private:
    double sampleRate = 44100.0;
    MicDSP::BandFilter filter;
};
