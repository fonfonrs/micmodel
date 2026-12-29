#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace MicDSP
{
    inline float dbToGain (float db) noexcept   { return std::pow (10.0f, db * 0.05f); }
    inline float clampUnit (float v) noexcept    { return juce::jlimit (0.0f, 1.0f, v); }

    // Filtro estéreo/multicanal: ProcessorDuplicator mantém estado separado por canal.
    using BandFilter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                                      juce::dsp::IIR::Coefficients<float>>;
}
