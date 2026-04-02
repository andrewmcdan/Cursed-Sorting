#include "terminal.h"

#include <chrono>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <conio.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

Terminal::Terminal(std::istream& input, std::ostream& output)
    : input_(input), output_(output) {}

bool Terminal::enableAnsiIfPossible() {
#ifdef _WIN32
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (handle == INVALID_HANDLE_VALUE) {
        ansiEnabled_ = false;
        return ansiEnabled_;
    }

    DWORD mode = 0;
    if (!GetConsoleMode(handle, &mode)) {
        ansiEnabled_ = false;
        return ansiEnabled_;
    }

    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    ansiEnabled_ = SetConsoleMode(handle, mode) != 0;
#else
    ansiEnabled_ = true;
#endif
    return ansiEnabled_;
}

void Terminal::setAnsiEnabled(bool enabled) {
    ansiEnabled_ = enabled;
}

bool Terminal::ansiEnabled() const {
    return ansiEnabled_;
}

void Terminal::clearScreen() {
    output_ << "\x1B[2J\x1B[H";
}

bool Terminal::waitForMsOrInterrupt(int milliseconds) {
    if (pollInterruptKey()) {
        return false;
    }

    if (milliseconds <= 0) {
        return !interruptRequested_;
    }

    const int sliceMs = 10;
    int remaining = milliseconds;
    while (remaining > 0) {
#ifdef _WIN32
        const int currentSlice = remaining < sliceMs ? remaining : sliceMs;
        Sleep(static_cast<DWORD>(currentSlice));
#else
        const int currentSlice = remaining < sliceMs ? remaining : sliceMs;
        std::this_thread::sleep_for(std::chrono::milliseconds(currentSlice));
#endif
        remaining -= currentSlice;
        if (pollInterruptKey()) {
            return false;
        }
    }

    return !interruptRequested_;
}

int Terminal::readInt(const std::string& prompt) {
    resetInterruptRequest();

    while (true) {
        output_ << prompt;
        output_.flush();

        std::string line;
        if (!std::getline(input_, line)) {
            return 0;
        }

        std::stringstream stream(line);
        int value = 0;
        char extra = '\0';
        if (stream >> value && !(stream >> extra)) {
            return value;
        }

        output_ << "Please enter a valid number." << std::endl;
    }
}

std::ostream& Terminal::out() {
    return output_;
}

void Terminal::resetInterruptRequest() {
    interruptRequested_ = false;
#ifdef _WIN32
    while (_kbhit()) {
        _getch();
    }
#endif
}

bool Terminal::interruptRequested() {
    return pollInterruptKey();
}

bool Terminal::pollInterruptKey() {
    if (interruptRequested_) {
        return true;
    }

#ifdef _WIN32
    while (_kbhit()) {
        const int ch = _getch();
        if (ch == 0 || ch == 224) {
            if (_kbhit()) {
                _getch();
            }
            continue;
        }

        if (ch == 27 || std::tolower(ch) == 'q') {
            interruptRequested_ = true;
            return true;
        }
    }
#endif

    return interruptRequested_;
}
