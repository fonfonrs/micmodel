#pragma once

// IDs estáveis dos parâmetros. Mudar um ID quebra a automação e os presets salvos.
namespace ParamIDs
{
    inline constexpr const char* source       = "source";
    inline constexpr const char* target       = "target";
    inline constexpr const char* intensity    = "intensity";
    inline constexpr const char* proximity    = "proximity";
    inline constexpr const char* presence     = "presence";
    inline constexpr const char* lowChar      = "lowChar";
    inline constexpr const char* highChar     = "highChar";
    inline constexpr const char* harmonic     = "harmonic";
    inline constexpr const char* polar        = "polar";
    inline constexpr const char* inputGain    = "inputGain";
    inline constexpr const char* outputGain   = "outputGain";
    inline constexpr const char* mix          = "mix";
    inline constexpr const char* bypass       = "bypass";
    inline constexpr const char* compensate   = "compensate";
}
