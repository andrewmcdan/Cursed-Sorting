#pragma once

#include <random>
#include <string>
#include <vector>

enum class AlgorithmResult {
    Sorted,
    DeclaredSorted,
    Interrupted,
    TimedOut,
    Meltdown
};

enum class PostRunAction {
    SameArray,
    NewArray,
    Quit
};

struct RunSummary {
    AlgorithmResult result = AlgorithmResult::DeclaredSorted;
    std::string message;
};

struct FrameState {
    int activeLeft = -1;
    int activeRight = -1;
    int radioactiveIndex = -1;
    int radiationRadius = -1;
    int specialIndex = -1;
    char specialBarChar = '#';
    std::string specialTag;
    std::string specialColorCode;
    bool chaosMode = false;
    int chaosCopies = 0;
    int glitchLevel = 0;
    std::string warningBanner;
    std::string footerNote;
};

struct AppState {
    std::vector<int> values;
    std::string currentAlgorithmName = "None";
    std::string currentComplexity = "N/A";
    std::string currentDescription = "Choose a cursed algorithm.";
    std::string statusText = "Awaiting your poor decision...";
    int selectedAlgorithmIndex = -1;
    int frameDelayMs = 75;
    int configuredArraySize = 0;
    std::mt19937 rng;
    RunSummary lastRun;
};
