#pragma once

#include <iosfwd>

struct AppOptions {
    int frameDelayMs = 75;
    int arraySize = 0;
    unsigned int seed = 0;
    bool useSeed = false;
    bool selfTest = false;
    bool showHelp = false;
};

AppOptions parseArguments(int argc, char** argv, std::ostream& error);
int runApplication(const AppOptions& options);
