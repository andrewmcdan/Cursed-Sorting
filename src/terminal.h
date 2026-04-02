#pragma once

#include <iosfwd>
#include <string>

class Terminal {
public:
    Terminal(std::istream& input, std::ostream& output);

    bool enableAnsiIfPossible();
    void setAnsiEnabled(bool enabled);
    bool ansiEnabled() const;

    void clearScreen();
    bool waitForMsOrInterrupt(int milliseconds);
    int readInt(const std::string& prompt);
    void resetInterruptRequest();
    bool interruptRequested();

    std::ostream& out();

private:
    bool pollInterruptKey();

    std::istream& input_;
    std::ostream& output_;
    bool ansiEnabled_ = false;
    bool interruptRequested_ = false;
};
