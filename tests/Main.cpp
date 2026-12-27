#include <juce_events/juce_events.h>

#include <iostream>

namespace
{

class ConsoleRunner final : public juce::UnitTestRunner
{
    void logMessage (const juce::String& message) override      { std::cout << message << std::endl; }
};

} // namespace

/** Runs every suite, or only the one named on the command line. */
int main (int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juce;

    juce::Array<juce::UnitTest*> suites;

    for (auto* suite : juce::UnitTest::getTestsInCategory ("TuneNest"))
        if (argc < 2 || suite->getName() == argv[1])
            suites.add (suite);

    ConsoleRunner runner;
    runner.setAssertOnFailure (false);
    runner.runTests (suites);

    auto numFailures = 0;

    for (int i = 0; i < runner.getNumResults(); ++i)
        numFailures += runner.getResult (i)->failures;

    std::cout << (numFailures == 0 ? "All tests passed" : "Some tests FAILED") << std::endl;
    return numFailures == 0 && runner.getNumResults() > 0 ? 0 : 1;
}
