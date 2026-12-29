#include <juce_core/juce_core.h>
#include <iostream>

// Executa todos os UnitTests registrados. Retorna != 0 se algum falhar,
// para o workflow do GitHub Actions marcar o build como vermelho.
int main (int, char**)
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runAllTests();

    int failed = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        const auto* r = runner.getResult (i);
        juce::Logger::outputDebugString (r->unitTestName + ": " + juce::String (r->passes) + " ok, " + juce::String (r->failures) + " falhas");
        std::cout << r->unitTestName << ": " << r->passes << " ok, " << r->failures << " falhas" << std::endl;
        if (r->failures > 0) ++failed;
    }
    return failed == 0 ? 0 : 1;
}
