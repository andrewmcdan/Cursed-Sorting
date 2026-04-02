#include "self_test.h"

#include "algorithms.h"
#include "renderer.h"
#include "terminal.h"

#include <sstream>
#include <string>
#include <vector>

namespace {

class NullRenderer : public IRenderer {
public:
    std::size_t frameCount = 0;
    std::string lastStatus;

    bool renderFrame(const AppState&,
                     const FrameState&,
                     const std::string& status,
                     int) override {
        ++frameCount;
        lastStatus = status;
        return true;
    }

    void resetInterruptRequest() override {}
    void renderMenu(const AppState&, const std::vector<AlgorithmSpec>&) override {}
    void renderPostRun(const AppState&, const std::vector<AlgorithmSpec>&) override {}
    void renderExitScreen() override {}
};

class InterruptingRenderer : public IRenderer {
public:
    explicit InterruptingRenderer(std::size_t interruptOnFrame)
        : interruptOnFrame_(interruptOnFrame) {}

    bool renderFrame(const AppState&,
                     const FrameState&,
                     const std::string& status,
                     int) override {
        ++frameCount;
        lastStatus = status;
        return frameCount < interruptOnFrame_;
    }

    void resetInterruptRequest() override {
        resetCount++;
    }

    void renderMenu(const AppState&, const std::vector<AlgorithmSpec>&) override {}
    void renderPostRun(const AppState&, const std::vector<AlgorithmSpec>&) override {}
    void renderExitScreen() override {}

    std::size_t frameCount = 0;
    std::size_t resetCount = 0;
    std::string lastStatus;

private:
    std::size_t interruptOnFrame_;
};

class RadioactiveTrackingRenderer : public IRenderer {
public:
    bool renderFrame(const AppState&,
                     const FrameState& frame,
                     const std::string&,
                     int) override {
        if (frame.radioactiveIndex >= 0) {
            if (seenRadioactive && frame.radioactiveIndex != lastRadioactiveIndex) {
                moved = true;
            }

            seenRadioactive = true;
            lastRadioactiveIndex = frame.radioactiveIndex;
        }

        return true;
    }

    void resetInterruptRequest() override {}
    void renderMenu(const AppState&, const std::vector<AlgorithmSpec>&) override {}
    void renderPostRun(const AppState&, const std::vector<AlgorithmSpec>&) override {}
    void renderExitScreen() override {}

    bool seenRadioactive = false;
    bool moved = false;
    int lastRadioactiveIndex = -1;
};

struct TestRecord {
    std::string name;
    bool passed;
    std::string detail;
};

void record(std::vector<TestRecord>& tests,
            const std::string& name,
            bool passed,
            const std::string& detail) {
    TestRecord result;
    result.name = name;
    result.passed = passed;
    result.detail = detail;
    tests.push_back(result);
}

AppState makeState(const std::vector<int>& values, unsigned int seed) {
    AppState state;
    state.values = values;
    state.frameDelayMs = 0;
    state.rng.seed(seed);
    return state;
}

const AlgorithmSpec* findAlgorithm(const std::vector<AlgorithmSpec>& algorithms, const std::string& name) {
    for (std::size_t index = 0; index < algorithms.size(); ++index) {
        if (name == algorithms[index].name) {
            return &algorithms[index];
        }
    }

    return 0;
}

} // namespace

int runSelfTests(std::ostream& output) {
    std::vector<TestRecord> tests;
    const std::vector<AlgorithmSpec> algorithms = buildAlgorithmCatalog();

    {
        AppState state;
        state.rng.seed(7U);
        bool valid = true;
        for (int iteration = 0; iteration < 200; ++iteration) {
            const std::vector<int> values = generateRandomArray(state);
            if (values.size() < 11 || values.size() > 24) {
                valid = false;
                break;
            }

            for (std::size_t index = 0; index < values.size(); ++index) {
                if (values[index] < 2 || values[index] > 40) {
                    valid = false;
                    break;
                }
            }
        }
        record(tests, "array generation stays in range", valid, "Expected 11-24 elements with values from 2 to 40.");
    }

    {
        AppState state;
        state.rng.seed(8U);
        state.configuredArraySize = 37;
        bool valid = true;
        for (int iteration = 0; iteration < 25; ++iteration) {
            const std::vector<int> values = generateRandomArray(state);
            if (values.size() != 37) {
                valid = false;
                break;
            }
        }
        record(tests, "configured array size is honored", valid, "Expected --size style configuration to force a fixed array length.");
    }

    {
        const AlgorithmSpec* gaslight = findAlgorithm(algorithms, "Gaslight Sort");
        AppState state = makeState(std::vector<int>{5, 1, 4, 2}, 11U);
        NullRenderer renderer;
        const std::vector<int> before = state.values;
        const RunSummary summary = gaslight->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::DeclaredSorted && state.values == before;
        record(tests, "gaslight leaves the array untouched", passed, "Expected DeclaredSorted with no mutation.");
    }

    {
        const AlgorithmSpec* denial = findAlgorithm(algorithms, "Denial Sort");
        AppState state = makeState(std::vector<int>{5, 1, 4, 2}, 12U);
        NullRenderer renderer;
        const std::vector<int> before = state.values;
        const RunSummary summary = denial->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::DeclaredSorted && state.values == before;
        record(tests, "denial leaves the array untouched", passed, "Expected DeclaredSorted with no mutation.");
    }

    {
        const AlgorithmSpec* mitosis = findAlgorithm(algorithms, "Mitosis Sort");
        AppState state = makeState(std::vector<int>{8, 4, 6, 2}, 12U);
        const std::size_t beforeSize = state.values.size();
        NullRenderer renderer;
        const RunSummary summary = mitosis->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted &&
                            state.values.size() > beforeSize &&
                            isSortedAscending(state.values);
        record(tests, "mitosis multiplies bars", passed, "Expected a larger, ascending array after division.");
    }

    {
        const AlgorithmSpec* stalin = findAlgorithm(algorithms, "Stalin Sort");
        AppState state = makeState(std::vector<int>{7, 3, 4, 1, 9}, 12U);
        const std::size_t beforeSize = state.values.size();
        NullRenderer renderer;
        const RunSummary summary = stalin->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted &&
                            state.values.size() < beforeSize &&
                            isSortedAscending(state.values);
        record(tests, "stalin deletes dissenting bars", passed, "Expected fewer bars left in ascending order.");
    }

    {
        const AlgorithmSpec* scisors = findAlgorithm(algorithms, "Scisors Sort");
        AppState state = makeState(std::vector<int>{8, 3, 6, 2, 5}, 12U);
        NullRenderer renderer;
        const RunSummary summary = scisors->run(state, renderer);
        const bool validResult = summary.result == AlgorithmResult::Sorted || summary.result == AlgorithmResult::TimedOut;
        const bool passed = validResult && isSortedAscending(state.values);
        record(tests, "scisors produces ascending output", passed, "Expected the emergency haircut to end in ascending order.");
    }

    {
        const AlgorithmSpec* growth = findAlgorithm(algorithms, "Growth Sort");
        AppState state = makeState(std::vector<int>{5, 2, 4, 1, 3}, 12U);
        NullRenderer renderer;
        const RunSummary summary = growth->run(state, renderer);
        const bool validResult = summary.result == AlgorithmResult::Sorted || summary.result == AlgorithmResult::TimedOut;
        record(tests, "growth stays bounded", validResult && renderer.frameCount < 400, "Expected bounded growth chaos with a valid result.");
    }

    {
        const AlgorithmSpec* uranium = findAlgorithm(algorithms, "Uranium Sort");
        AppState state = makeState(std::vector<int>{9, 2, 6, 1, 5}, 13U);
        NullRenderer renderer;
        const RunSummary summary = uranium->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && isSortedAscending(state.values);
        record(tests, "uranium ends sorted", passed, "Expected ascending output.");
    }

    {
        const AlgorithmSpec* uranium = findAlgorithm(algorithms, "Uranium Sort");
        bool trackedMovement = false;
        for (unsigned int seed = 1; seed <= 32 && !trackedMovement; ++seed) {
            AppState state = makeState(std::vector<int>{9, 2, 6, 1, 5}, seed);
            RadioactiveTrackingRenderer renderer;
            uranium->run(state, renderer);
            trackedMovement = renderer.moved;
        }
        record(tests, "uranium radioactive marker follows the value", trackedMovement, "Expected the radioactive highlight to move when its value is swapped.");
    }

    {
        const AlgorithmSpec* passiveAggressive = findAlgorithm(algorithms, "Passive-Aggressive Sort");
        AppState state = makeState(std::vector<int>{7, 2, 6, 1, 5}, 14U);
        NullRenderer renderer;
        const RunSummary summary = passiveAggressive->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && isSortedAscending(state.values);
        record(tests, "passive-aggressive ends sorted", passed, "Expected ascending output.");
    }

    {
        const AlgorithmSpec* bureaucratic = findAlgorithm(algorithms, "Bureaucratic Sort");
        AppState state = makeState(std::vector<int>{8, 3, 7, 2, 6}, 17U);
        NullRenderer renderer;
        const RunSummary summary = bureaucratic->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && isSortedAscending(state.values);
        record(tests, "bureaucratic ends sorted", passed, "Expected ascending output.");
    }

    {
        const AlgorithmSpec* equality = findAlgorithm(algorithms, "Equality Sort");
        AppState state = makeState(std::vector<int>{8, 2, 6, 4}, 18U);
        NullRenderer renderer;
        const RunSummary summary = equality->run(state, renderer);
        bool allEqual = !state.values.empty();
        for (std::size_t index = 1; index < state.values.size(); ++index) {
            if (state.values[index] != state.values[0]) {
                allEqual = false;
                break;
            }
        }
        const bool passed = summary.result == AlgorithmResult::Sorted && allEqual && isSortedAscending(state.values);
        record(tests, "equality equalizes every value", passed, "Expected all values to become the integer average.");
    }

    {
        const AlgorithmSpec* lottery = findAlgorithm(algorithms, "Lottery Sort");
        AppState state = makeState(std::vector<int>{5, 4, 3, 2, 1}, 19U);
        NullRenderer renderer;
        const RunSummary summary = lottery->run(state, renderer);
        const bool bounded = renderer.frameCount < 2000;
        const bool validResult = summary.result == AlgorithmResult::Sorted || summary.result == AlgorithmResult::TimedOut;
        record(tests, "lottery stays bounded", bounded && validResult, "Expected a finite run with a non-hanging result.");
    }

    {
        const AlgorithmSpec* doomscroll = findAlgorithm(algorithms, "Doomscroll Sort");
        AppState state = makeState(std::vector<int>{9, 8, 7, 6, 5}, 19U);
        NullRenderer renderer;
        const RunSummary summary = doomscroll->run(state, renderer);
        const bool validResult = summary.result == AlgorithmResult::Sorted || summary.result == AlgorithmResult::TimedOut;
        record(tests, "doomscroll stays bounded", validResult && renderer.frameCount < 200, "Expected bounded distraction behavior.");
    }

    {
        const AlgorithmSpec* hungry = findAlgorithm(algorithms, "Hungry Sort");
        AppState state = makeState(std::vector<int>{5, 4, 3, 2, 1}, 19U);
        NullRenderer renderer;
        const RunSummary summary = hungry->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && state.values.size() == 1;
        record(tests, "hungry leaves one survivor", passed, "Expected the algorithm to consume the array down to one bar.");
    }

    {
        const AlgorithmSpec* cowboy = findAlgorithm(algorithms, "Cowboy Sort");
        AppState state = makeState(std::vector<int>{5, 4, 3, 2, 1}, 19U);
        NullRenderer renderer;
        const RunSummary summary = cowboy->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Meltdown && renderer.frameCount < 100;
        record(tests, "cowboy simulates a crash", passed, "Expected a bounded simulated crash, not real undefined behavior.");
    }

    {
        const AlgorithmSpec* quantum = findAlgorithm(algorithms, "Quantum Sort");
        AppState state = makeState(std::vector<int>{6, 1, 5, 2, 4, 3}, 20U);
        NullRenderer renderer;
        const RunSummary summary = quantum->run(state, renderer);
        const bool bounded = renderer.frameCount < 100;
        const bool validResult = summary.result == AlgorithmResult::Sorted || summary.result == AlgorithmResult::TimedOut;
        record(tests, "quantum stays bounded", bounded && validResult, "Expected a short bounded collapse with a valid result.");
    }

    {
        const AlgorithmSpec* snakeOil = findAlgorithm(algorithms, "Snake Oil Sort");
        AppState state = makeState(std::vector<int>{9, 3, 8, 2, 7, 1}, 21U);
        NullRenderer renderer;
        const RunSummary summary = snakeOil->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && isSortedAscending(state.values);
        record(tests, "snake oil ends sorted", passed, "Expected ascending output behind the marketing.");
    }

    {
        const AlgorithmSpec* equity = findAlgorithm(algorithms, "Equity Sort");
        AppState state = makeState(std::vector<int>{4, 9, 2, 7}, 22U);
        NullRenderer renderer;
        const RunSummary summary = equity->run(state, renderer);
        bool allMax = !state.values.empty();
        for (std::size_t index = 0; index < state.values.size(); ++index) {
            if (state.values[index] != 9) {
                allMax = false;
                break;
            }
        }
        const bool passed = summary.result == AlgorithmResult::Sorted && allMax && isSortedAscending(state.values);
        record(tests, "equity promotes everything to max", passed, "Expected all values to become the original maximum.");
    }

    {
        const AlgorithmSpec* conspiracy = findAlgorithm(algorithms, "Conspiracy Sort");
        AppState state = makeState(std::vector<int>{8, 5, 7, 2, 6}, 22U);
        NullRenderer renderer;
        const RunSummary summary = conspiracy->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && isSortedAscending(state.values);
        record(tests, "conspiracy sorts behind the scenes", passed, "Expected ascending output despite misplaced accusations.");
    }

    {
        const AlgorithmSpec* impostor = findAlgorithm(algorithms, "Impostor Sort");
        AppState state = makeState(std::vector<int>{9, 1, 8, 2, 7}, 22U);
        NullRenderer renderer;
        const RunSummary summary = impostor->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && isSortedAscending(state.values);
        record(tests, "impostor ends sorted", passed, "Expected insertion-sort behavior with low self-esteem.");
    }

    {
        const AlgorithmSpec* chernobyl = findAlgorithm(algorithms, "Chernobyl Sort");
        AppState state = makeState(std::vector<int>{4, 1, 3, 2, 5, 0}, 23U);
        NullRenderer renderer;
        const RunSummary summary = chernobyl->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Sorted && isSortedAscending(state.values);
        record(tests, "chernobyl sorts if left alone", passed, "Expected uranium-like ascending output when uninterrupted.");
    }

    {
        const AlgorithmSpec* chernobyl = findAlgorithm(algorithms, "Chernobyl Sort");
        bool trackedMovement = false;
        for (unsigned int seed = 1; seed <= 32 && !trackedMovement; ++seed) {
            AppState state = makeState(std::vector<int>{9, 2, 6, 1, 5}, seed);
            RadioactiveTrackingRenderer renderer;
            chernobyl->run(state, renderer);
            trackedMovement = renderer.moved;
        }
        record(tests, "chernobyl radioactive marker follows the value", trackedMovement, "Expected the radioactive highlight to move during calm-phase swaps.");
    }

    {
        const AlgorithmSpec* chernobyl = findAlgorithm(algorithms, "Chernobyl Sort");
        AppState state = makeState(std::vector<int>{4, 1, 3, 2, 5, 0}, 24U);
        InterruptingRenderer renderer(3);
        const RunSummary summary = chernobyl->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Meltdown &&
                            renderer.resetCount >= 1 &&
                            renderer.frameCount > 3;
        record(tests, "chernobyl melts down when interrupted", passed, "Expected an interrupt to trigger meltdown frames.");
    }

    {
        const AlgorithmSpec* uranium = findAlgorithm(algorithms, "Uranium Sort");
        AppState state = makeState(std::vector<int>{9, 2, 6, 1, 5}, 25U);
        InterruptingRenderer renderer(2);
        const RunSummary summary = uranium->run(state, renderer);
        const bool passed = summary.result == AlgorithmResult::Interrupted;
        record(tests, "regular sorts can be interrupted", passed, "Expected non-Chernobyl sorts to stop cleanly.");
    }

    {
        std::stringstream fakeInput;
        std::stringstream fakeOutput;
        Terminal terminal(fakeInput, fakeOutput);
        terminal.setAnsiEnabled(false);
        ConsoleRenderer renderer(terminal);

        AppState state = makeState(std::vector<int>{1, 40}, 29U);
        state.currentAlgorithmName = "Renderer Test";
        state.currentComplexity = "O(output)";
        state.currentDescription = "Verifies screen text exists.";

        FrameState frame;
        frame.activeLeft = 0;
        frame.radioactiveIndex = 1;
        frame.radiationRadius = 1;
        frame.warningBanner = "Test warning banner";
        frame.footerNote = "Footer marker";

        renderer.renderFrame(state, frame, "Status marker", 0);
        const std::string rendered = fakeOutput.str();
        const bool passed = rendered.find("Status marker") != std::string::npos &&
                            rendered.find("Test warning banner") != std::string::npos &&
                            rendered.find("Footer marker") != std::string::npos &&
                            rendered.find("[40]") != std::string::npos &&
                            rendered.find("Press Q or Esc") != std::string::npos;
        record(tests, "renderer prints bars and controls", passed, "Expected status, banner, footer, controls, and bar labels in output.");
    }

    {
        bool allRan = true;
        for (std::size_t index = 0; index < algorithms.size(); ++index) {
            AppState state = makeState(std::vector<int>{6, 3, 5, 2, 4, 1}, static_cast<unsigned int>(31 + index));
            NullRenderer renderer;
            const RunSummary summary = algorithms[index].run(state, renderer);
            if (renderer.frameCount == 0 || summary.message.empty()) {
                allRan = false;
                break;
            }
        }
        record(tests, "zero-delay mode runs every algorithm", allRan, "Expected every algorithm to produce frames without sleeping.");
    }

    int failures = 0;
    for (std::size_t index = 0; index < tests.size(); ++index) {
        const TestRecord& test = tests[index];
        output << (test.passed ? "[PASS] " : "[FAIL] ") << test.name << " - " << test.detail << std::endl;
        if (!test.passed) {
            ++failures;
        }
    }

    output << tests.size() << " test(s) run, " << failures << " failure(s)." << std::endl;
    return failures == 0 ? 0 : 1;
}
