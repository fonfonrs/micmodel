#include "MicrophoneDatabase.h"

// Modelos reais, cadastrados por marca e nome oficial.
// Ajustes tonais ficam zerados (provenance = NotMeasured) até existirem
// dados documentados ou medições. Nada aqui é medição inventada.

namespace
{
    MicrophoneModel make (const char* id, const char* maker, const char* name,
                          MicCategory cat, const char* capsule, const char* photo)
    {
        MicrophoneModel m;
        m.id = id;
        m.referenceMaker = maker;
        m.name = name;
        m.category = cat;
        m.capsuleType = capsule;
        m.photoFile = photo;
        return m;
    }
}

MicrophoneDatabase::MicrophoneDatabase()
{
    using C = MicCategory;

    add (make ("generic", "-", "Genérico / Não identificado", C::Generic, "Desconhecida", ""));
    models.back().provenance = DataProvenance::Unknown;

    // Large Diaphragm Condenser
    add (make ("neumann-u87-ai", "Neumann", "U87 Ai", C::LargeDiaphragmCondenser, "Condensador diafragma grande", "neumann_u87_ai.jpg"));
    add (make ("akg-c414-xls", "AKG", "C414 XLS", C::LargeDiaphragmCondenser, "Condensador diafragma grande", "akg_c414_xls.jpg"));
    add (make ("at-4050", "Audio-Technica", "AT4050", C::LargeDiaphragmCondenser, "Condensador diafragma grande", "at_4050.jpg"));
    add (make ("shure-ksm44a", "Shure", "KSM44A", C::LargeDiaphragmCondenser, "Condensador diafragma grande", "shure_ksm44a.jpg"));
    add (make ("rode-nt1", "Rode", "NT1", C::LargeDiaphragmCondenser, "Condensador diafragma grande", "rode_nt1.jpg"));

    // Small Diaphragm Condenser
    add (make ("akg-c451b", "AKG", "C451B", C::SmallDiaphragmCondenser, "Condensador diafragma pequeno", "akg_c451b.jpg"));
    add (make ("neumann-km184", "Neumann", "KM 184", C::SmallDiaphragmCondenser, "Condensador diafragma pequeno", "neumann_km184.jpg"));
    add (make ("shure-sm81", "Shure", "SM81", C::SmallDiaphragmCondenser, "Condensador diafragma pequeno", "shure_sm81.jpg"));
    add (make ("at-4041", "Audio-Technica", "AT4041", C::SmallDiaphragmCondenser, "Condensador diafragma pequeno", "at_4041.jpg"));

    // Dynamic
    add (make ("shure-sm7b", "Shure", "SM7B", C::Dynamic, "Dinâmico", "shure_sm7b.jpg"));
    add (make ("shure-sm58", "Shure", "SM58", C::Dynamic, "Dinâmico", "shure_sm58.jpg"));
    add (make ("shure-sm57", "Shure", "SM57", C::Dynamic, "Dinâmico", "shure_sm57.jpg"));
    add (make ("electrovoice-re20", "Electro-Voice", "RE20", C::Dynamic, "Dinâmico", "electrovoice_re20.jpg"));
    add (make ("sennheiser-md421", "Sennheiser", "MD 421", C::Dynamic, "Dinâmico", "sennheiser_md421.jpg"));

    // Ribbon
    add (make ("royer-r121", "Royer", "R-121", C::Ribbon, "Fita (ribbon)", "royer_r121.jpg"));
    add (make ("aea-r84", "AEA", "R84", C::Ribbon, "Fita (ribbon)", "aea_r84.jpg"));

    // Tube Condenser
    add (make ("akg-c12", "AKG", "C12", C::TubeCondenser, "Condensador válvula", "akg_c12.jpg"));

    // Vintage
    add (make ("neumann-u47", "Neumann", "U47", C::Vintage, "Condensador válvula", "neumann_u47.jpg"));
    add (make ("neumann-m49", "Neumann", "M49", C::Vintage, "Condensador válvula", "neumann_m49.jpg"));
    add (make ("rca-44", "RCA", "44", C::Vintage, "Fita (ribbon)", "rca_44.jpg"));

    // Modern Studio
    add (make ("neumann-tlm103", "Neumann", "TLM 103", C::ModernStudio, "Condensador diafragma grande", "neumann_tlm103.jpg"));
    add (make ("lewitt-lct440", "Lewitt", "LCT 440 Pure", C::ModernStudio, "Condensador diafragma pequeno", "lewitt_lct440.jpg"));
    add (make ("rode-nt2a", "Rode", "NT2-A", C::ModernStudio, "Condensador diafragma grande", "rode_nt2a.jpg"));
    add (make ("at-2020", "Audio-Technica", "AT2020", C::ModernStudio, "Condensador diafragma grande", "at_2020.jpg"));
}

const MicrophoneModel* MicrophoneDatabase::findById (const juce::String& id) const noexcept
{
    for (const auto& m : models)
        if (m.id == id)
            return &m;
    return nullptr;
}

std::vector<const MicrophoneModel*> MicrophoneDatabase::filter (MicCategory category) const
{
    std::vector<const MicrophoneModel*> out;
    for (const auto& m : models)
        if (m.category == category)
            out.push_back (&m);
    return out;
}

std::vector<const MicrophoneModel*> MicrophoneDatabase::search (const juce::String& text) const
{
    std::vector<const MicrophoneModel*> out;
    for (const auto& m : models)
        if (m.name.containsIgnoreCase (text) || m.referenceMaker.containsIgnoreCase (text))
            out.push_back (&m);
    return out;
}

juce::String MicrophoneDatabase::categoryName (MicCategory c)
{
    switch (c)
    {
        case MicCategory::LargeDiaphragmCondenser: return "Large Diaphragm Condenser";
        case MicCategory::SmallDiaphragmCondenser: return "Small Diaphragm Condenser";
        case MicCategory::Dynamic:                 return "Dynamic";
        case MicCategory::Ribbon:                  return "Ribbon";
        case MicCategory::TubeCondenser:           return "Tube Condenser";
        case MicCategory::Vintage:                 return "Vintage";
        case MicCategory::ModernStudio:            return "Modern Studio";
        case MicCategory::Generic:                 return "Generic";
    }
    return {};
}
