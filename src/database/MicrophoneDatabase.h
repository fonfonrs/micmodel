#pragma once

#include <juce_core/juce_core.h>
#include <vector>

// Origem do dado. Nunca apresentar uma aproximação como medição real.
enum class DataProvenance
{
    Documented,           // valor publicado pelo fabricante
    PluginApproximation,  // curva criada para o plugin, sem medição de referência
    Unknown,              // microfone genérico / não identificado
    NotMeasured           // modelo real cadastrado; ajustes tonais ainda não definidos
};

enum class MicCategory
{
    LargeDiaphragmCondenser,
    SmallDiaphragmCondenser,
    Dynamic,
    Ribbon,
    TubeCondenser,
    Vintage,
    ModernStudio,
    Generic
};

enum class PolarPattern { Cardioid, Omni, Figure8 };

struct MicrophoneModel
{
    juce::String id;             // slug estável, usado em presets salvos
    juce::String name;
    juce::String referenceMaker; // fabricante de referência
    MicCategory category = MicCategory::Generic;
    juce::String capsuleType;
    DataProvenance provenance = DataProvenance::NotMeasured;
    juce::String photoFile;      // nome do arquivo em assets/mics/ (foto fornecida pelo usuário)

    // Ajustes tonais em dB aplicados pelo DSP, relativos a 1 kHz.
    // Não são medições; são as aproximações usadas pelo plugin.
    float lowShelfDb = 0.0f;     // comportamento nos graves (~100 Hz)
    float presenceDb = 0.0f;    // presença / inteligibilidade (~3-5 kHz)
    float airDb = 0.0f;         // brilho (~10 kHz)
    float proximityDb = 0.0f;   // ganho de proximidade máximo (~120 Hz)
    float harmonicDrive = 0.0f; // 0..1, saturação sutil

    std::vector<PolarPattern> polarPatterns { PolarPattern::Cardioid };
};

class MicrophoneDatabase
{
public:
    MicrophoneDatabase();

    const std::vector<MicrophoneModel>& all() const noexcept { return models; }
    const MicrophoneModel* findById (const juce::String& id) const noexcept;
    std::vector<const MicrophoneModel*> filter (MicCategory category) const;
    std::vector<const MicrophoneModel*> search (const juce::String& text) const;

    // Permite adicionar modelos sem reescrever o DSP.
    void add (MicrophoneModel model) { models.push_back (std::move (model)); }

    static juce::String categoryName (MicCategory c);

private:
    std::vector<MicrophoneModel> models;
};
