#pragma once

#include "types.h"

#include <string>
#include <vector>

class Terminal;
struct AlgorithmSpec;

class IRenderer {
public:
    virtual ~IRenderer() {}

    virtual bool renderFrame(const AppState& state,
                             const FrameState& frame,
                             const std::string& status,
                             int delayMs) = 0;
    virtual void resetInterruptRequest() = 0;
    virtual void renderMenu(const AppState& state,
                            const std::vector<AlgorithmSpec>& algorithms) = 0;
    virtual void renderPostRun(const AppState& state,
                               const std::vector<AlgorithmSpec>& algorithms) = 0;
    virtual void renderExitScreen() = 0;
};

class ConsoleRenderer : public IRenderer {
public:
    explicit ConsoleRenderer(Terminal& terminal);

    bool renderFrame(const AppState& state,
                     const FrameState& frame,
                     const std::string& status,
                     int delayMs) override;
    void resetInterruptRequest() override;
    void renderMenu(const AppState& state,
                    const std::vector<AlgorithmSpec>& algorithms) override;
    void renderPostRun(const AppState& state,
                       const std::vector<AlgorithmSpec>& algorithms) override;
    void renderExitScreen() override;

private:
    Terminal& terminal_;
    std::vector<std::string> statusLog_;

    void drawFrame(const AppState& state,
                   const FrameState& frame,
                   const std::string& status,
                   bool showMenu,
                   const std::vector<AlgorithmSpec>* algorithms,
                   bool showPostRun);
    void appendLog(const std::string& status);
    std::vector<std::string> wrapText(const std::string& text, int width) const;
    std::string fitToWidth(const std::string& text, int width) const;
};
