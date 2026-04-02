#pragma once

#include "types.h"

#include <vector>

class IRenderer;

struct AlgorithmSpec {
    const char* name;
    const char* fakeComplexity;
    const char* description;
    RunSummary (*run)(AppState& state, IRenderer& renderer);
};

std::vector<AlgorithmSpec> buildAlgorithmCatalog();
bool isSortedAscending(const std::vector<int>& values);
std::vector<int> generateRandomArray(AppState& state);
int randomInt(AppState& state, int low, int high);
