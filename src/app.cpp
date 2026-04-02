#include "app.h"

#include "algorithms.h"
#include "renderer.h"
#include "terminal.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

unsigned int defaultSeed() {
    return static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count()
    );
}

void applySelection(AppState& state, const AlgorithmSpec& spec, int index) {
    state.selectedAlgorithmIndex = index;
    state.currentAlgorithmName = spec.name;
    state.currentComplexity = spec.fakeComplexity;
    state.currentDescription = spec.description;
}

void resetMenuState(AppState& state) {
    state.selectedAlgorithmIndex = -1;
    state.currentAlgorithmName = "None";
    state.currentComplexity = "N/A";
    state.currentDescription = "Choose a cursed algorithm.";
}

bool parseUnsigned(const std::string& text, unsigned int& value) {
    std::stringstream stream(text);
    unsigned int parsed = 0;
    char extra = '\0';
    if (stream >> parsed && !(stream >> extra)) {
        value = parsed;
        return true;
    }

    return false;
}

bool parseInt(const std::string& text, int& value) {
    std::stringstream stream(text);
    int parsed = 0;
    char extra = '\0';
    if (stream >> parsed && !(stream >> extra)) {
        value = parsed;
        return true;
    }

    return false;
}

void printHelp(std::ostream& output) {
    output << "Usage: cursed_sorting [--delay-ms N] [--seed N] [--size N] [--self-test]" << std::endl;
}

} // namespace

AppOptions parseArguments(int argc, char** argv, std::ostream& error) {
    AppOptions options;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];

        if (argument == "--self-test") {
            options.selfTest = true;
            continue;
        }

        if (argument == "--help" || argument == "-h") {
            options.showHelp = true;
            continue;
        }

        if (argument == "--seed" && index + 1 < argc) {
            unsigned int parsed = 0;
            if (!parseUnsigned(argv[++index], parsed)) {
                error << "Invalid seed value." << std::endl;
                options.showHelp = true;
                continue;
            }
            options.seed = parsed;
            options.useSeed = true;
            continue;
        }

        if (argument.find("--seed=") == 0) {
            unsigned int parsed = 0;
            if (!parseUnsigned(argument.substr(7), parsed)) {
                error << "Invalid seed value." << std::endl;
                options.showHelp = true;
                continue;
            }
            options.seed = parsed;
            options.useSeed = true;
            continue;
        }

        if (argument == "--delay-ms" && index + 1 < argc) {
            int parsed = 0;
            if (!parseInt(argv[++index], parsed) || parsed < 0) {
                error << "Invalid delay value." << std::endl;
                options.showHelp = true;
                continue;
            }
            options.frameDelayMs = parsed;
            continue;
        }

        if (argument == "--size" && index + 1 < argc) {
            int parsed = 0;
            if (!parseInt(argv[++index], parsed) || parsed < 2) {
                error << "Invalid size value. Use an integer of 2 or greater." << std::endl;
                options.showHelp = true;
                continue;
            }
            options.arraySize = parsed;
            continue;
        }

        if (argument.find("--delay-ms=") == 0) {
            int parsed = 0;
            if (!parseInt(argument.substr(11), parsed) || parsed < 0) {
                error << "Invalid delay value." << std::endl;
                options.showHelp = true;
                continue;
            }
            options.frameDelayMs = parsed;
            continue;
        }

        if (argument.find("--size=") == 0) {
            int parsed = 0;
            if (!parseInt(argument.substr(7), parsed) || parsed < 2) {
                error << "Invalid size value. Use an integer of 2 or greater." << std::endl;
                options.showHelp = true;
                continue;
            }
            options.arraySize = parsed;
            continue;
        }

        error << "Unknown argument: " << argument << std::endl;
        options.showHelp = true;
    }

    if (options.showHelp) {
        printHelp(error);
    }

    return options;
}

int runApplication(const AppOptions& options) {
    Terminal terminal(std::cin, std::cout);
    terminal.enableAnsiIfPossible();

    ConsoleRenderer renderer(terminal);
    const std::vector<AlgorithmSpec> algorithms = buildAlgorithmCatalog();

    AppState state;
    state.frameDelayMs = options.frameDelayMs;
    state.configuredArraySize = options.arraySize;
    state.rng.seed(options.useSeed ? options.seed : defaultSeed());
    state.values = generateRandomArray(state);
    resetMenuState(state);

    bool running = true;
    while (running) {
        state.statusText = "Awaiting your poor decision...";
        resetMenuState(state);
        renderer.renderMenu(state, algorithms);

        const int choice = terminal.readInt("Selection: ");
        if (choice == 0) {
            running = false;
            break;
        }

        if (choice == static_cast<int>(algorithms.size()) + 1) {
            state.values = generateRandomArray(state);
            state.statusText = "Fresh bars generated. Your mistakes reset.";
            continue;
        }

        if (choice < 1 || choice > static_cast<int>(algorithms.size())) {
            state.statusText = "Invalid choice. Even the array is judging you.";
            renderer.renderFrame(state, FrameState(), state.statusText, 1000);
            continue;
        }

        const int selectedIndex = choice - 1;
        const AlgorithmSpec& selected = algorithms[static_cast<std::size_t>(selectedIndex)];
        applySelection(state, selected, selectedIndex);
        renderer.resetInterruptRequest();
        state.lastRun = selected.run(state, renderer);
        state.statusText = state.lastRun.message;

        while (running) {
            renderer.renderPostRun(state, algorithms);
            const int next = terminal.readInt("Selection: ");
            if (next == 1) {
                break;
            }
            if (next == 2) {
                state.values = generateRandomArray(state);
                resetMenuState(state);
                state.statusText = "Fresh bars generated. Reality has been reset.";
                break;
            }
            if (next == 0) {
                running = false;
                break;
            }

            renderer.renderFrame(state, FrameState(), "Invalid choice. The paperwork rejected your answer.", 700);
        }
    }

    renderer.renderExitScreen();
    return 0;
}
