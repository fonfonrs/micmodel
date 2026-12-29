#include <juce_core/juce_core.h>
#include "../src/database/MicrophoneDatabase.h"

struct DatabaseTests : public juce::UnitTest
{
    DatabaseTests() : juce::UnitTest ("Microphone database") {}

    void runTest() override
    {
        beginTest ("contém modelos reais e o genérico");
        MicrophoneDatabase db;
        expect (db.all().size() >= 20, "o banco deve ter pelo menos 20 modelos");
        expect (db.findById ("generic") != nullptr, "entrada genérica ausente");
        expect (db.findById ("generic")->provenance == DataProvenance::Unknown, "genérico deve ser Unknown");

        beginTest ("busca por id e nome");
        auto* u87 = db.findById ("neumann-u87-ai");
        expect (u87 != nullptr, "U87 Ai deve existir");
        if (u87 != nullptr)
        {
            expect (u87->referenceMaker == "Neumann", "fabricante incorreto");
            expect (u87->name == "U87 Ai", "nome incorreto");
        }
        expect (db.search ("SM57").size() == 1, "busca por SM57 deve achar um modelo");

        beginTest ("ids são únicos");
        juce::StringArray ids;
        for (const auto& m : db.all()) ids.add (m.id);
        ids.removeDuplicates (false);
        expect (ids.size() == db.all().size(), "há ids duplicados");

        beginTest ("nenhum modelo tem ajuste tonal inventado");
        for (const auto& m : db.all())
        {
            if (m.provenance == DataProvenance::NotMeasured)
                expect (m.lowShelfDb == 0.0f && m.presenceDb == 0.0f && m.airDb == 0.0f && m.proximityDb == 0.0f,
                        "modelo sem medição não deve ter ajustes tonais: " + m.id);
        }
    }
};

static DatabaseTests databaseTests;
