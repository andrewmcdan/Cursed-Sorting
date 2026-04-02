#include "renderer.h"

#include "algorithms.h"
#include "terminal.h"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string repeatChar(char value, int count) {
    if (count <= 0) {
        return std::string();
    }

    return std::string(static_cast<std::size_t>(count), value);
}

bool inRadiationZone(int index, int source, int radius) {
    if (source < 0 || radius < 0) {
        return false;
    }

    return std::abs(index - source) <= radius;
}

std::string colorize(const std::string& text, const char* colorCode, bool ansiEnabled) {
    if (!ansiEnabled) {
        return text;
    }

    std::ostringstream output;
    output << colorCode << text << "\x1B[0m";
    return output.str();
}

std::string algorithmResultLabel(AlgorithmResult result) {
    switch (result) {
        case AlgorithmResult::Sorted:
            return "Sorted";
        case AlgorithmResult::DeclaredSorted:
            return "Declared Sorted";
        case AlgorithmResult::Interrupted:
            return "Interrupted";
        case AlgorithmResult::TimedOut:
            return "Timed Out";
        case AlgorithmResult::Meltdown:
            return "Meltdown";
    }

    return "Unknown";
}

std::string glitchText(std::string text, int level) {
    static const char substitutions[] = {'#', '!', '/', '\\', '?', '%', '&', '@'};
    if (level <= 0) {
        return text;
    }

    for (std::size_t index = 0; index < text.size(); ++index) {
        if ((static_cast<int>(index) + level) % 7 == 0 && text[index] != ' ') {
            text[index] = substitutions[(index + static_cast<std::size_t>(level)) % (sizeof(substitutions) / sizeof(substitutions[0]))];
        }
    }

    return text;
}

} // namespace

ConsoleRenderer::ConsoleRenderer(Terminal& terminal)
    : terminal_(terminal) {}

bool ConsoleRenderer::renderFrame(const AppState& state,
                                  const FrameState& frame,
                                  const std::string& status,
                                  int delayMs) {
    appendLog(status);
    drawFrame(state, frame, status, false, 0, false);
    return terminal_.waitForMsOrInterrupt(delayMs);
}

void ConsoleRenderer::resetInterruptRequest() {
    terminal_.resetInterruptRequest();
}

void ConsoleRenderer::renderMenu(const AppState& state,
                                 const std::vector<AlgorithmSpec>& algorithms) {
    appendLog(state.statusText);
    drawFrame(state, FrameState(), state.statusText, true, &algorithms, false);
}

void ConsoleRenderer::renderPostRun(const AppState& state,
                                    const std::vector<AlgorithmSpec>& algorithms) {
    appendLog(state.lastRun.message);
    drawFrame(state, FrameState(), state.lastRun.message, false, &algorithms, true);
}

void ConsoleRenderer::renderExitScreen() {
    terminal_.clearScreen();
    terminal_.out() << "Exiting cursed sorting lab." << std::endl;
}

void ConsoleRenderer::drawFrame(const AppState& state,
                                const FrameState& frame,
                                const std::string& status,
                                bool showMenu,
                                const std::vector<AlgorithmSpec>* algorithms,
                                bool showPostRun) {
    const int leftPaneWidth = 58;
    const int rightPaneWidth = 38;
    const int maxBarWidth = 34;

    terminal_.clearScreen();
    std::ostream& output = terminal_.out();

    const bool ansi = terminal_.ansiEnabled();
    output << "============================================================" << '\n';
    output << "                  CURSED TERMINAL SORTING LAB               " << '\n';
    output << "============================================================" << '\n';

    std::vector<std::string> leftLines;
    std::vector<std::string> rightLines;

    leftLines.push_back(fitToWidth("Bars", leftPaneWidth));
    leftLines.push_back(std::string(static_cast<std::size_t>(leftPaneWidth), ' '));

    if (!state.values.empty()) {
        const int maxValue = *std::max_element(state.values.begin(), state.values.end());

        for (std::size_t index = 0; index < state.values.size(); ++index) {
            const int width = std::max(1, (state.values[index] * maxBarWidth) / maxValue);
            const bool isActive = static_cast<int>(index) == frame.activeLeft || static_cast<int>(index) == frame.activeRight;
            const bool isRadioactive = static_cast<int>(index) == frame.radioactiveIndex;
            const bool isIrradiated = inRadiationZone(static_cast<int>(index), frame.radioactiveIndex, frame.radiationRadius);
            const bool isSpecial = static_cast<int>(index) == frame.specialIndex;

            char barChar = '#';
            const char* color = "\x1B[37m";
            std::string tag;

            if (isRadioactive) {
                barChar = '@';
                color = "\x1B[32;1m";
                tag = " <radioactive>";
            } else if (isSpecial) {
                barChar = frame.specialBarChar;
                color = frame.specialColorCode.empty() ? "\x1B[35;1m" : frame.specialColorCode.c_str();
                tag = frame.specialTag;
            } else if (frame.chaosMode && isActive) {
                barChar = '!';
                color = "\x1B[31;1m";
                tag = " <critical>";
            } else if (isActive) {
                barChar = '=';
                color = "\x1B[36;1m";
                tag = " <active>";
            } else if (isIrradiated) {
                barChar = '*';
                color = "\x1B[33;1m";
                tag = " <irradiated>";
            }

            std::ostringstream line;
            line << std::setw(2) << index << " [" << std::setw(2) << state.values[index] << "] " << repeatChar(barChar, width) << tag;
            leftLines.push_back(colorize(fitToWidth(line.str(), leftPaneWidth), color, ansi));

            if (frame.chaosMode && frame.chaosCopies > 0 && static_cast<int>(index) % 3 == 0) {
                for (int copy = 0; copy < frame.chaosCopies; ++copy) {
                    leftLines.push_back(colorize(fitToWidth("   " + glitchText(line.str(), frame.glitchLevel + copy + static_cast<int>(index)),
                                                           leftPaneWidth),
                                                 "\x1B[31m",
                                                 ansi));
                }
            }
        }
    }

    if (!frame.footerNote.empty()) {
        leftLines.push_back(std::string(static_cast<std::size_t>(leftPaneWidth), ' '));
        const std::vector<std::string> footerLines = wrapText(frame.footerNote, leftPaneWidth);
        for (std::size_t index = 0; index < footerLines.size(); ++index) {
            leftLines.push_back(fitToWidth(footerLines[index], leftPaneWidth));
        }
    }

    rightLines.push_back("Status Log");
    rightLines.push_back("");
    if (!frame.warningBanner.empty()) {
        rightLines.push_back("ALERT");
        const std::vector<std::string> warningLines = wrapText(frame.warningBanner, rightPaneWidth);
        rightLines.insert(rightLines.end(), warningLines.begin(), warningLines.end());
        rightLines.push_back("");
    }

    {
        std::ostringstream line;
        line << "Algorithm: " << state.currentAlgorithmName;
        const std::vector<std::string> wrapped = wrapText(line.str(), rightPaneWidth);
        rightLines.insert(rightLines.end(), wrapped.begin(), wrapped.end());
    }
    {
        std::ostringstream line;
        line << "Complexity: " << state.currentComplexity;
        const std::vector<std::string> wrapped = wrapText(line.str(), rightPaneWidth);
        rightLines.insert(rightLines.end(), wrapped.begin(), wrapped.end());
    }
    {
        std::ostringstream line;
        line << "Sorted: " << (isSortedAscending(state.values) ? "yes" : "no");
        rightLines.push_back(line.str());
    }
    rightLines.push_back("");
    rightLines.push_back("Latest");
    {
        const std::vector<std::string> wrapped = wrapText(status, rightPaneWidth);
        rightLines.insert(rightLines.end(), wrapped.begin(), wrapped.end());
    }
    if (!showMenu && !showPostRun) {
        rightLines.push_back("");
        const std::vector<std::string> wrapped = wrapText("Controls: Press Q or Esc to stop the current sort.",
                                                          rightPaneWidth);
        rightLines.insert(rightLines.end(), wrapped.begin(), wrapped.end());
    }
    rightLines.push_back("");
    rightLines.push_back("Recent");

    const std::size_t maxLogEntries = 10;
    const std::size_t startIndex = statusLog_.size() > maxLogEntries ? statusLog_.size() - maxLogEntries : 0;
    for (std::size_t index = startIndex; index < statusLog_.size(); ++index) {
        const std::vector<std::string> wrapped = wrapText(statusLog_[index], rightPaneWidth - 2);
        for (std::size_t lineIndex = 0; lineIndex < wrapped.size(); ++lineIndex) {
            rightLines.push_back(lineIndex == 0 ? "- " + wrapped[lineIndex] : "  " + wrapped[lineIndex]);
        }
    }

    const std::size_t splitHeight = std::max(leftLines.size(), rightLines.size());
    for (std::size_t index = 0; index < splitHeight; ++index) {
        const std::string left = index < leftLines.size() ? leftLines[index]
                                                          : std::string(static_cast<std::size_t>(leftPaneWidth), ' ');
        const std::string right = index < rightLines.size() ? fitToWidth(rightLines[index], rightPaneWidth)
                                                            : std::string(static_cast<std::size_t>(rightPaneWidth), ' ');
        output << left << " | " << right << '\n';
    }

    if (showMenu && algorithms != 0) {
        output << '\n';
        output << "Algorithms:" << '\n';
        for (std::size_t index = 0; index < algorithms->size(); ++index) {
            const AlgorithmSpec& spec = (*algorithms)[index];
            output << "  " << (index + 1) << ". " << spec.name << " [" << spec.fakeComplexity << "]" << '\n';
            output << "     " << spec.description << '\n';
        }
        output << "  " << (algorithms->size() + 1) << ". Regenerate Array" << '\n';
        output << "  0. Quit" << '\n';
    }

    if (showPostRun) {
        output << '\n';
        output << "Result    : " << algorithmResultLabel(state.lastRun.result) << '\n';
        output << "Next step :" << '\n';
        output << "  1. Try another algorithm on this same array" << '\n';
        output << "  2. Generate a new random array" << '\n';
        output << "  0. Quit" << '\n';
    }

    output.flush();
}

void ConsoleRenderer::appendLog(const std::string& status) {
    if (status.empty()) {
        return;
    }

    if (!statusLog_.empty() && statusLog_.back() == status) {
        return;
    }

    statusLog_.push_back(status);
    const std::size_t maxEntries = 80;
    if (statusLog_.size() > maxEntries) {
        statusLog_.erase(statusLog_.begin(), statusLog_.begin() + static_cast<std::ptrdiff_t>(statusLog_.size() - maxEntries));
    }
}

std::vector<std::string> ConsoleRenderer::wrapText(const std::string& text, int width) const {
    std::vector<std::string> lines;
    if (width <= 1) {
        lines.push_back(text);
        return lines;
    }

    std::stringstream stream(text);
    std::string word;
    std::string current;
    while (stream >> word) {
        if (static_cast<int>(word.size()) > width) {
            if (!current.empty()) {
                lines.push_back(current);
                current.clear();
            }

            std::size_t offset = 0;
            while (offset < word.size()) {
                lines.push_back(word.substr(offset, static_cast<std::size_t>(width)));
                offset += static_cast<std::size_t>(width);
            }
            continue;
        }

        if (current.empty()) {
            current = word;
            continue;
        }

        if (static_cast<int>(current.size() + 1 + word.size()) <= width) {
            current += " " + word;
        } else {
            lines.push_back(current);
            current = word;
        }
    }

    if (!current.empty()) {
        lines.push_back(current);
    }

    if (lines.empty()) {
        lines.push_back("");
    }

    return lines;
}

std::string ConsoleRenderer::fitToWidth(const std::string& text, int width) const {
    if (width <= 0) {
        return std::string();
    }

    if (static_cast<int>(text.size()) >= width) {
        return text.substr(0, static_cast<std::size_t>(width));
    }

    return text + std::string(static_cast<std::size_t>(width - static_cast<int>(text.size())), ' ');
}
