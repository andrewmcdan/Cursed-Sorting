#include "app.h"
#include "self_test.h"

#include <iostream>

int main(int argc, char** argv) {
    const AppOptions options = parseArguments(argc, argv, std::cerr);
    if (options.showHelp) {
        return 1;
    }

    if (options.selfTest) {
        return runSelfTests(std::cout);
    }

    return runApplication(options);
}
