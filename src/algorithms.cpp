#include "algorithms.h"
#include "renderer.h"

#include <algorithm>
#include <sstream>
#include <string>

namespace {

int scaledDelay(const AppState& state, int multiplier, int minimum = 0) {
    const int raw = state.frameDelayMs * multiplier;
    if (raw <= 0) {
        return 0;
    }

    return std::max(minimum, raw);
}

int chernobylCalmDelay(const AppState& state) {
    return std::max(1000, scaledDelay(state, 10, 1000));
}

RunSummary interruptedSummary() {
    RunSummary summary;
    summary.result = AlgorithmResult::Interrupted;
    summary.message = "Sorting interrupted. Management accepts no responsibility.";
    return summary;
}

bool renderStep(const AppState& state,
                IRenderer& renderer,
                const FrameState& frame,
                const std::string& status,
                int delayMs,
                RunSummary& summary) {
    if (renderer.renderFrame(state, frame, status, delayMs)) {
        return true;
    }

    summary = interruptedSummary();
    return false;
}

void moveTrackedIndexOnSwap(int& trackedIndex, int left, int right) {
    if (trackedIndex == left) {
        trackedIndex = right;
    } else if (trackedIndex == right) {
        trackedIndex = left;
    }
}

RunSummary playChernobylMeltdown(AppState& state,
                                 IRenderer& renderer,
                                 FrameState frame) {
    RunSummary summary;
    summary.result = AlgorithmResult::Meltdown;
    summary.message = "Containment lost. You hit stop. The reactor took that personally.";

    renderer.resetInterruptRequest();

    static const char* warnings[] = {
        "Manual shutdown request received.",
        "Shutdown rods are moving with suspicious confidence.",
        "Warning: bars are reproducing.",
        "Containment integrity now theoretical.",
        "Control room morale collapsing faster than the reactor.",
        "Emergency procedure replaced with louder warnings.",
        "At this point Ctrl+C sounds responsible.",
        "Graphite on the roof."
    };

    const int totalStages = std::min(84, static_cast<int>(state.values.size()) + 60);
    for (int stage = 0; stage < totalStages; ++stage) {
        frame.activeLeft = stage % static_cast<int>(state.values.size());
        frame.activeRight = (frame.activeLeft + 1) % static_cast<int>(state.values.size());
        frame.radioactiveIndex = randomInt(state, 0, static_cast<int>(state.values.size()) - 1);
        frame.radiationRadius = std::min(static_cast<int>(state.values.size()), stage / 2 + 2);
        frame.chaosMode = stage >= 1;
        frame.chaosCopies = std::min(6, 2 + stage / 3);
        frame.glitchLevel = stage + 4;
        frame.warningBanner = warnings[std::min(stage, static_cast<int>(sizeof(warnings) / sizeof(warnings[0])) - 1)];
        frame.footerNote = stage < 8
            ? "Emergency note: pressing stop only made it angrier."
            : "Emergency note: the stop button has become a storytelling device.";

        const int reshuffles = 1 + stage / 3;
        for (int reshuffle = 0; reshuffle < reshuffles; ++reshuffle) {
            const int left = randomInt(state, 0, static_cast<int>(state.values.size()) - 1);
            const int right = randomInt(state, 0, static_cast<int>(state.values.size()) - 1);
            std::swap(state.values[left], state.values[right]);
        }

        const int delay = std::max(0, 70 - stage);

        std::ostringstream status;
        status << "SCRAM command acknowledged. Catastrophe multiplier x" << (stage + 2) << ".";
        renderer.renderFrame(state, frame, status.str(), delay);

        if (stage >= 2) {
            frame.warningBanner = warnings[std::min(stage + 1, static_cast<int>(sizeof(warnings) / sizeof(warnings[0])) - 1)];
            frame.glitchLevel += 1;

            std::ostringstream aftershock;
            aftershock << "Telemetry lost. Replacing science with panic level " << (stage + 1) << ".";
            renderer.renderFrame(state, frame, aftershock.str(), delay > 0 ? delay / 2 : 0);
        }

        if (stage >= 10 && stage % 3 == 0) {
            frame.glitchLevel += 2;
            frame.chaosCopies = std::min(8, frame.chaosCopies + 1);

            std::ostringstream cascade;
            cascade << "Secondary explosion cluster " << (stage / 3) << " has entered the chat.";
            renderer.renderFrame(state, frame, cascade.str(), 0);
        }
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    frame.chaosMode = true;
    frame.chaosCopies = 6;
    frame.glitchLevel = totalStages + 8;
    frame.warningBanner = "Containment lost.";
    frame.footerNote = "The PC did not explode. That part was theatrical. Mostly.";
    renderer.renderFrame(state, frame, "Graphite on the roof.", 0);
    renderer.renderFrame(state, frame, "You are now emotionally considering Ctrl+C.", 0);
    renderer.renderFrame(state, frame, "This is still a simulation. Your terminal is simply being judged.", 0);
    return summary;
}

RunSummary runDenialSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::DeclaredSorted;
    summary.message = "No inversions were acknowledged. Everything is fine.";

    FrameState frame;
    if (!renderStep(state, renderer, frame, "Conducting a wellness check on the array...", scaledDelay(state, 4), summary)) {
        return summary;
    }

    for (std::size_t index = 1; index < state.values.size(); ++index) {
        frame.activeLeft = static_cast<int>(index - 1);
        frame.activeRight = static_cast<int>(index);

        std::string status = "These values are in a perfectly healthy relationship.";
        if (state.values[index - 1] <= state.values[index]) {
            status = "No problems detected. Please stop inventing disorder.";
        }

        if (!renderStep(state, renderer, frame, status, scaledDelay(state, 2, 20), summary)) {
            return summary;
        }
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runPassiveAggressiveSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "Everything moved eventually after sufficient judgment.";

    FrameState frame;
    if (!renderStep(state, renderer, frame, "No rush. The numbers will rearrange themselves if they care enough.", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const int count = static_cast<int>(state.values.size());
    for (int pass = 0; pass < count - 1; ++pass) {
        bool swapped = false;
        for (int index = 0; index < count - 1 - pass; ++index) {
            frame.activeLeft = index;
            frame.activeRight = index + 1;

            std::ostringstream compare;
            compare << "Oh, I guess " << state.values[index] << " just felt entitled to stand before " << state.values[index + 1] << ".";
            if (!renderStep(state, renderer, frame, compare.str(), scaledDelay(state, 2, 18), summary)) {
                return summary;
            }

            if (state.values[index] > state.values[index + 1]) {
                std::swap(state.values[index], state.values[index + 1]);
                swapped = true;

                std::ostringstream swapMessage;
                swapMessage << "Fine. If " << state.values[index] << " insists on being dramatic, it can move.";
                if (!renderStep(state, renderer, frame, swapMessage.str(), scaledDelay(state, 2, 18), summary)) {
                    return summary;
                }
            }
        }

        frame.activeLeft = -1;
        frame.activeRight = -1;
        if (!swapped) {
            break;
        }
    }

    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runEqualitySort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "All values now enjoy equal outcomes.";

    if (state.values.empty()) {
        return summary;
    }

    FrameState frame;
    if (!renderStep(state, renderer, frame, "Computing the average so nobody has to feel different anymore...", scaledDelay(state, 4), summary)) {
        return summary;
    }

    long long total = 0;
    for (std::size_t index = 0; index < state.values.size(); ++index) {
        total += state.values[index];
    }
    const int average = static_cast<int>(total / static_cast<long long>(state.values.size()));

    for (std::size_t index = 0; index < state.values.size(); ++index) {
        frame.activeLeft = static_cast<int>(index);
        frame.activeRight = -1;
        state.values[index] = average;

        std::ostringstream status;
        status << "Equalizing bar " << index << ". New approved value: " << average << ".";
        if (!renderStep(state, renderer, frame, status.str(), scaledDelay(state, 1, 15), summary)) {
            return summary;
        }
    }

    frame.activeLeft = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runQuantumSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    FrameState frame;

    if (!renderStep(state, renderer, frame, "Placing the array into a superposition of outcomes...", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const int observationPasses = std::max(4, std::min(8, static_cast<int>(state.values.size() / 2)));
    for (int pass = 0; pass < observationPasses && state.values.size() > 1; ++pass) {
        frame.activeLeft = randomInt(state, 0, static_cast<int>(state.values.size()) - 2);
        frame.activeRight = frame.activeLeft + 1;

        std::ostringstream status;
        status << "Observation pass " << (pass + 1) << ": waveform remains smugly indeterminate.";
        if (!renderStep(state, renderer, frame, status.str(), scaledDelay(state, 2, 18), summary)) {
            return summary;
        }
    }

    std::sort(state.values.begin(), state.values.end());

    if (state.values.size() > 1 && randomInt(state, 0, 99) >= 60) {
        const int index = randomInt(state, 0, static_cast<int>(state.values.size()) - 2);
        std::swap(state.values[index], state.values[index + 1]);
        frame.activeLeft = index;
        frame.activeRight = index + 1;
        summary.result = AlgorithmResult::TimedOut;
        summary.message = "Collapsed into a legally distinct arrangement.";
    } else {
        frame.activeLeft = -1;
        frame.activeRight = -1;
        summary.result = AlgorithmResult::Sorted;
        summary.message = "Collapsed into the least disappointing sorted state.";
    }

    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runSnakeOilSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "Snake Oil Sort completed. Performance gains were entirely testimonial-based.";

    FrameState frame;
    if (!renderStep(state, renderer, frame, "Activating AI-powered, blockchain-secured sorting narrative...", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const int count = static_cast<int>(state.values.size());
    for (int start = 0; start < count - 1; ++start) {
        int bestIndex = start;
        frame.activeLeft = start;
        frame.activeRight = bestIndex;

        for (int index = start + 1; index < count; ++index) {
            frame.activeRight = index;
            std::ostringstream status;
            status << "Scanning for premium opportunity candidates between indices " << start << " and " << index << ".";
            if (!renderStep(state, renderer, frame, status.str(), scaledDelay(state, 1, 12), summary)) {
                return summary;
            }

            if (state.values[index] < state.values[bestIndex]) {
                bestIndex = index;
                frame.activeRight = bestIndex;
                if (!renderStep(state,
                                renderer,
                                frame,
                                "Disruptive synergy detected. Updating flagship candidate.",
                                scaledDelay(state, 1, 12),
                                summary)) {
                    return summary;
                }
            }
        }

        frame.activeRight = bestIndex;
        if (bestIndex != start) {
            std::swap(state.values[start], state.values[bestIndex]);
            if (!renderStep(state,
                            renderer,
                            frame,
                            "Positional optimization event complete. Please tell your investors.",
                            scaledDelay(state, 2, 18),
                            summary)) {
                return summary;
            }
        } else {
            if (!renderStep(state,
                            renderer,
                            frame,
                            "No swap required. The product was already market-leading.",
                            scaledDelay(state, 1, 12),
                            summary)) {
                return summary;
            }
        }
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runScisorsSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "Emergency haircut complete. The array looks presentable now.";

    FrameState frame;
    if (!renderStep(state,
                    renderer,
                    frame,
                    "Scisors Sort opened with no certification and too much confidence.",
                    scaledDelay(state, 4),
                    summary)) {
        return summary;
    }

    const int maxPasses = std::max(8, static_cast<int>(state.values.size()) * 6);
    for (int pass = 0; pass < maxPasses && !isSortedAscending(state.values); ++pass) {
        bool changed = false;
        for (std::size_t index = 1; index < state.values.size(); ++index) {
            frame.activeLeft = static_cast<int>(index - 1);
            frame.activeRight = static_cast<int>(index);

            if (!renderStep(state,
                            renderer,
                            frame,
                            "Checking whether any bars need an aggressive trim...",
                            scaledDelay(state, 1, 14),
                            summary)) {
                return summary;
            }

            if (state.values[index - 1] > state.values[index]) {
                changed = true;

                std::ostringstream warning;
                warning << "Inversion detected at " << (index - 1)
                        << ". Cutting every previous bar in half.";
                if (!renderStep(state, renderer, frame, warning.str(), scaledDelay(state, 2, 20), summary)) {
                    return summary;
                }

                for (std::size_t cut = 0; cut < index; ++cut) {
                    frame.activeLeft = static_cast<int>(cut);
                    frame.activeRight = static_cast<int>(index);
                    state.values[cut] = std::max(1, state.values[cut] / 2);

                    std::ostringstream cutStatus;
                    cutStatus << "Snip. Bar " << cut << " now measures " << state.values[cut] << ".";
                    if (!renderStep(state, renderer, frame, cutStatus.str(), scaledDelay(state, 1, 12), summary)) {
                        return summary;
                    }
                }
            }
        }

        if (!changed) {
            break;
        }
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;

    if (!isSortedAscending(state.values)) {
        summary.result = AlgorithmResult::TimedOut;
        summary.message = "Scisors Sort ran out of scissors before achieving inner peace.";
    }

    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runHungrySort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "CaseOh consumed the competition. A single bar remains, therefore sorted.";

    if (state.values.empty()) {
        return summary;
    }

    FrameState frame;
    int eater = randomInt(state, 0, static_cast<int>(state.values.size()) - 1);
    frame.specialIndex = eater;
    frame.specialBarChar = '&';
    frame.specialTag = " <hungry>";
    frame.specialColorCode = "\x1B[35;1m";
    if (!renderStep(state,
                    renderer,
                    frame,
                    "Hungry Sort selected its champion eater. This seems unfair.",
                    scaledDelay(state, 4),
                    summary)) {
        return summary;
    }

    while (state.values.size() > 1) {
        int target = 0;
        if (eater == 0) {
            target = 1;
        } else if (eater == static_cast<int>(state.values.size()) - 1) {
            target = eater - 1;
        } else {
            target = randomInt(state, 0, 1) == 0 ? eater - 1 : eater + 1;
        }

        frame.activeLeft = std::min(eater, target);
        frame.activeRight = std::max(eater, target);
        frame.specialIndex = eater;

        std::ostringstream bite;
        bite << "CaseOh locks onto bar " << target << " and prepares a tactical snack.";
        if (!renderStep(state, renderer, frame, bite.str(), scaledDelay(state, 2, 18), summary)) {
            return summary;
        }

        state.values[eater] += std::max(1, state.values[target] / 2);
        state.values.erase(state.values.begin() + target);
        if (target < eater) {
            --eater;
        }

        frame.activeLeft = eater;
        frame.activeRight = -1;
        frame.specialIndex = eater;

        std::ostringstream consume;
        consume << "Consumption complete. " << state.values.size() << " bar(s) remain.";
        if (!renderStep(state, renderer, frame, consume.str(), scaledDelay(state, 2, 18), summary)) {
            return summary;
        }
    }

    frame.activeLeft = 0;
    frame.activeRight = -1;
    frame.specialIndex = 0;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runEquitySort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "All bars were promoted to top performer status.";

    if (state.values.empty()) {
        return summary;
    }

    FrameState frame;
    const int highest = *std::max_element(state.values.begin(), state.values.end());
    if (!renderStep(state,
                    renderer,
                    frame,
                    "Equity Sort identified the largest bar and started copy-pasting success.",
                    scaledDelay(state, 4),
                    summary)) {
        return summary;
    }

    for (std::size_t index = 0; index < state.values.size(); ++index) {
        frame.activeLeft = static_cast<int>(index);
        frame.activeRight = -1;
        state.values[index] = highest;

        std::ostringstream status;
        status << "Bar " << index << " now enjoys the market-leading value of " << highest << ".";
        if (!renderStep(state, renderer, frame, status.str(), scaledDelay(state, 1, 12), summary)) {
            return summary;
        }
    }

    frame.activeLeft = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runConspiracySort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "The deep-state indices have been neutralized. Officially.";

    if (state.values.empty()) {
        return summary;
    }

    FrameState frame;
    frame.warningBanner = "Suspicious ordering activity detected.";
    if (!renderStep(state,
                    renderer,
                    frame,
                    "Conspiracy Sort is building a case against innocent indices.",
                    scaledDelay(state, 4),
                    summary)) {
        return summary;
    }

    const int count = static_cast<int>(state.values.size());
    for (int pass = 0; pass < count - 1; ++pass) {
        bool swapped = false;
        for (int index = 0; index < count - 1 - pass; ++index) {
            frame.activeLeft = index;
            frame.activeRight = index + 1;
            frame.specialIndex = randomInt(state, 0, count - 1);
            frame.specialBarChar = '?';
            frame.specialTag = " <suspect>";
            frame.specialColorCode = "\x1B[35;1m";

            std::ostringstream accuse;
            accuse << "Index " << frame.specialIndex
                   << " looks suspiciously unsorted. Investigating neighbors " << index
                   << " and " << (index + 1) << ".";
            if (!renderStep(state, renderer, frame, accuse.str(), scaledDelay(state, 1, 14), summary)) {
                return summary;
            }

            if (state.values[index] > state.values[index + 1]) {
                std::swap(state.values[index], state.values[index + 1]);
                swapped = true;

                if (!renderStep(state,
                                renderer,
                                frame,
                                "A corrective swap has been authorized for reasons we refuse to disclose.",
                                scaledDelay(state, 1, 14),
                                summary)) {
                    return summary;
                }
            }
        }

        if (!swapped) {
            break;
        }
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    frame.specialIndex = -1;
    frame.warningBanner.clear();
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runImpostorSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "The array is sorted, although Impostor Sort remains unconvinced.";

    FrameState frame;
    if (!renderStep(state,
                    renderer,
                    frame,
                    "Impostor Sort would like to apologize in advance for any competence.",
                    scaledDelay(state, 4),
                    summary)) {
        return summary;
    }

    for (std::size_t index = 1; index < state.values.size(); ++index) {
        int key = state.values[index];
        int scan = static_cast<int>(index) - 1;
        frame.activeRight = static_cast<int>(index);

        std::ostringstream intro;
        intro << "Trying to insert " << key << ". Sorry if this is the wrong approach.";
        if (!renderStep(state, renderer, frame, intro.str(), scaledDelay(state, 2, 18), summary)) {
            return summary;
        }

        while (scan >= 0 && state.values[scan] > key) {
            frame.activeLeft = scan;
            frame.activeRight = scan + 1;
            state.values[scan + 1] = state.values[scan];

            std::ostringstream shift;
            shift << "Moving " << state.values[scan]
                  << " to the right. I can undo this if everyone hates it.";
            if (!renderStep(state, renderer, frame, shift.str(), scaledDelay(state, 1, 14), summary)) {
                return summary;
            }

            --scan;
        }

        state.values[scan + 1] = key;
        frame.activeLeft = scan + 1;
        frame.activeRight = static_cast<int>(index);

        std::ostringstream place;
        place << "Placed " << key << " at index " << (scan + 1) << ". Probably still wrong somehow.";
        if (!renderStep(state, renderer, frame, place.str(), scaledDelay(state, 1, 14), summary)) {
            return summary;
        }
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runMitosisSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::TimedOut;
    summary.message = "Mitosis Sort produced more bars than answers.";

    if (state.values.empty()) {
        summary.result = AlgorithmResult::Sorted;
        summary.message = "Nothing divided because nothing existed.";
        return summary;
    }

    FrameState frame;
    frame.specialBarChar = '+';
    frame.specialTag = " <dividing>";
    frame.specialColorCode = "\x1B[35;1m";

    if (!renderStep(state, renderer, frame, "Mitosis Sort began asking why the bars are multiplying.", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const std::size_t originalSize = state.values.size();
    const std::size_t maxSize = std::max<std::size_t>(originalSize + 8, originalSize * 2);
    int stages = 0;

    while (state.values.size() < maxSize && stages < static_cast<int>(originalSize) + 6) {
        const int source = randomInt(state, 0, static_cast<int>(state.values.size()) - 1);
        frame.specialIndex = source;
        frame.activeLeft = source;
        frame.activeRight = -1;

        if (!renderStep(state, renderer, frame, "Cell division event detected. There are now too many bars.", scaledDelay(state, 2, 18), summary)) {
            return summary;
        }

        int child = std::max(1, state.values[source] / 2);
        state.values[source] = std::max(1, state.values[source] - child / 2);
        state.values.insert(state.values.begin() + source + 1, child);
        frame.specialIndex = source + 1;

        std::ostringstream status;
        status << "Bar " << source << " divided. Population now " << state.values.size() << ".";
        if (!renderStep(state, renderer, frame, status.str(), scaledDelay(state, 2, 18), summary)) {
            return summary;
        }

        ++stages;
    }

    std::sort(state.values.begin(), state.values.end());
    frame.specialIndex = -1;
    frame.activeLeft = -1;

    summary.result = AlgorithmResult::Sorted;
    summary.message = "The bars multiplied aggressively but eventually lined up by size.";
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runStalinSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "All dissenting bars were removed. The survivors are in perfect agreement.";

    if (state.values.empty()) {
        return summary;
    }

    FrameState frame;
    if (!renderStep(state, renderer, frame, "Stalin Sort is reviewing ideological compliance...", scaledDelay(state, 4), summary)) {
        return summary;
    }

    std::size_t index = 1;
    while (index < state.values.size()) {
        frame.activeLeft = static_cast<int>(index - 1);
        frame.activeRight = static_cast<int>(index);

        if (state.values[index] < state.values[index - 1]) {
            std::ostringstream status;
            status << "Bar " << index << " was not in order and has been deleted from history.";
            if (!renderStep(state, renderer, frame, status.str(), scaledDelay(state, 2, 18), summary)) {
                return summary;
            }

            state.values.erase(state.values.begin() + static_cast<std::ptrdiff_t>(index));
            frame.activeRight = -1;
            continue;
        }

        if (!renderStep(state, renderer, frame, "This bar remains ideologically aligned.", scaledDelay(state, 1, 12), summary)) {
            return summary;
        }
        ++index;
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runGrowthSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::TimedOut;
    summary.message = "Everything kept growing at different rates. Order remained a rumor.";

    FrameState frame;
    frame.specialBarChar = '^';
    frame.specialTag = " <growing>";
    frame.specialColorCode = "\x1B[32;1m";

    if (!renderStep(state, renderer, frame, "Growth Sort started with insertion sort and terrible biological oversight.", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const int count = static_cast<int>(state.values.size());
    const int maxPasses = std::max(2 * count, 12);
    for (int pass = 0; pass < maxPasses; ++pass) {
        for (int index = 1; index < count; ++index) {
            int key = state.values[index];
            int scan = index - 1;

            frame.activeRight = index;
            if (!renderStep(state, renderer, frame, "Attempting insertion while the bars continue to grow unsupervised...", scaledDelay(state, 1, 14), summary)) {
                return summary;
            }

            while (scan >= 0 && state.values[scan] > key) {
                frame.activeLeft = scan;
                frame.activeRight = scan + 1;
                state.values[scan + 1] = state.values[scan];

                if (!renderStep(state, renderer, frame, "Shuffling a bar right before it outgrows the shelf.", scaledDelay(state, 1, 12), summary)) {
                    return summary;
                }
                --scan;
            }

            state.values[scan + 1] = key;
        }

        const int growthBursts = std::max(1, count / 4);
        for (int burst = 0; burst < growthBursts; ++burst) {
            const int chosen = randomInt(state, 0, count - 1);
            frame.specialIndex = chosen;
            state.values[chosen] += randomInt(state, 1, 4);

            std::ostringstream status;
            status << "Bar " << chosen << " experienced spontaneous growth and is now " << state.values[chosen] << ".";
            if (!renderStep(state, renderer, frame, status.str(), scaledDelay(state, 1, 12), summary)) {
                return summary;
            }
        }

        if (isSortedAscending(state.values) && pass > count / 2) {
            summary.result = AlgorithmResult::Sorted;
            summary.message = "Against the odds, the bars grew themselves into order.";
            break;
        }
    }

    frame.specialIndex = -1;
    frame.activeLeft = -1;
    frame.activeRight = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runDoomscrollSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::TimedOut;
    summary.message = "Doomscroll Sort moved a few bars and learned far too much about unrelated disasters.";

    if (state.values.size() < 2) {
        summary.result = AlgorithmResult::Sorted;
        summary.message = "There was nothing to doomscroll about.";
        return summary;
    }

    static const char* distractions[] = {
        "Breaking: local weather somehow worse than this array.",
        "Trending: experts debate whether the bars are thriving or merely coping.",
        "New meme discovered. Productivity has been postponed.",
        "Economy update: one bar moved, morale unchanged.",
        "Celebrity news: adjacent indices seen in awkward public disagreement."
    };

    FrameState frame;
    if (!renderStep(state, renderer, frame, "Doomscroll Sort opened one tab too many and lost the afternoon.", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const int maxSteps = std::max(20, static_cast<int>(state.values.size()) * 3);
    for (int step = 0; step < maxSteps && !isSortedAscending(state.values); ++step) {
        frame.activeLeft = randomInt(state, 0, static_cast<int>(state.values.size()) - 2);
        frame.activeRight = frame.activeLeft + 1;

        const char* headline = distractions[randomInt(state, 0, static_cast<int>(sizeof(distractions) / sizeof(distractions[0])) - 1)];
        if (!renderStep(state, renderer, frame, headline, scaledDelay(state, 2, 18), summary)) {
            return summary;
        }

        if (step % 5 == 4 && state.values[frame.activeLeft] > state.values[frame.activeRight]) {
            std::swap(state.values[frame.activeLeft], state.values[frame.activeRight]);

            if (!renderStep(state, renderer, frame, "A single productive swap occurred between distractions.", scaledDelay(state, 1, 12), summary)) {
                return summary;
            }
        }
    }

    if (isSortedAscending(state.values)) {
        summary.result = AlgorithmResult::Sorted;
        summary.message = "Doomscroll Sort somehow finished between headlines.";
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 7), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runCowboySort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Meltdown;
    summary.message = "Cowboy Sort accessed memory it absolutely should not have. Simulated crash complete.";

    if (state.values.empty()) {
        return summary;
    }

    FrameState frame;
    frame.warningBanner = "No bounds checks. No validation. No fear.";
    frame.specialBarChar = '!';
    frame.specialTag = " <unsafe>";
    frame.specialColorCode = "\x1B[31;1m";

    if (!renderStep(state, renderer, frame, "Cowboy Sort kicked down the saloon doors and ignored every safety rule.", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const int count = static_cast<int>(state.values.size());
    const int maxSteps = std::max(8, count * 2);
    for (int step = 0; step < maxSteps; ++step) {
        frame.activeLeft = randomInt(state, 0, count - 1);
        frame.activeRight = randomInt(state, 0, count - 1);
        frame.specialIndex = frame.activeLeft;

        if (!renderStep(state, renderer, frame, "Yeehaw. Performing an unauthorized positional stunt.", scaledDelay(state, 1, 8), summary)) {
            return summary;
        }

        std::swap(state.values[frame.activeLeft], state.values[frame.activeRight]);

        if (step >= maxSteps / 2) {
            frame.chaosMode = true;
            frame.chaosCopies = std::min(4, 1 + step / 2);
            frame.glitchLevel = step + 3;
        }

        if (!renderStep(state, renderer, frame, "Still no crash. Increasing recklessness.", scaledDelay(state, 1, 8), summary)) {
            return summary;
        }
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;
    frame.specialIndex = -1;
    frame.chaosMode = true;
    frame.chaosCopies = 5;
    frame.glitchLevel = 14;
    frame.warningBanner = "Segmentation fault energy detected.";
    frame.footerNote = "Cowboy Sort simulated the crash instead of invoking undefined behavior for real.";
    if (!renderStep(state, renderer, frame, summary.message, 0, summary)) {
        return summary;
    }
    return summary;
}

RunSummary runGaslightSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    FrameState frame;
    if (!renderStep(state, renderer, frame, "Examining array for signs of disorder...", scaledDelay(state, 6), summary)) {
        return summary;
    }
    if (!renderStep(state, renderer, frame, "No disorder detected. The array has always been sorted.", scaledDelay(state, 8), summary)) {
        return summary;
    }
    if (!renderStep(state, renderer, frame, "Any perceived unsortedness is user error.", scaledDelay(state, 10), summary)) {
        return summary;
    }

    summary.result = AlgorithmResult::DeclaredSorted;
    summary.message = "The list has been declared sorted with absolute confidence.";
    return summary;
}

RunSummary runUraniumSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "Sorting complete. Area remains uninhabitable.";

    if (state.values.empty()) {
        return summary;
    }

    FrameState frame;
    frame.radioactiveIndex = randomInt(state, 0, static_cast<int>(state.values.size()) - 1);
    if (!renderStep(state, renderer, frame, "Selecting radioactive seed element...", scaledDelay(state, 5), summary)) {
        return summary;
    }

    const int count = static_cast<int>(state.values.size());
    int totalPasses = 0;
    for (int pass = 0; pass < count - 1; ++pass) {
        frame.radiationRadius = std::min(count, pass / 2 + 1);

        std::ostringstream beginPass;
        beginPass << "Radiation spreading. Current radius: " << frame.radiationRadius;
        if (!renderStep(state, renderer, frame, beginPass.str(), scaledDelay(state, 2, 25), summary)) {
            return summary;
        }

        bool swapped = false;
        for (int index = 0; index < count - 1 - pass; ++index) {
            frame.activeLeft = index;
            frame.activeRight = index + 1;
            if (!renderStep(state,
                            renderer,
                            frame,
                            "Comparing neighboring elements under unsafe conditions...",
                            scaledDelay(state, 1, 10),
                            summary)) {
                return summary;
            }

            if (state.values[index] > state.values[index + 1]) {
                std::swap(state.values[index], state.values[index + 1]);
                moveTrackedIndexOnSwap(frame.radioactiveIndex, index, index + 1);
                swapped = true;
                if (!renderStep(state,
                                renderer,
                                frame,
                                "Swap performed. Radiation definitely did not help.",
                                scaledDelay(state, 1, 12),
                                summary)) {
                    return summary;
                }
            }
        }

        frame.activeLeft = -1;
        frame.activeRight = -1;
        ++totalPasses;
        if (!swapped) {
            break;
        }
    }

    frame.radiationRadius = count;
    std::ostringstream complete;
    complete << "Sorting complete after " << totalPasses << " pass(es). Area remains uninhabitable.";
    if (!renderStep(state, renderer, frame, complete.str(), scaledDelay(state, 8), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runLotterySort(AppState& state, IRenderer& renderer) {
    RunSummary summary;

    if (state.values.size() < 2) {
        summary.result = AlgorithmResult::Sorted;
        summary.message = "The numbers found themselves immediately.";
        return summary;
    }

    FrameState frame;
    if (!renderStep(state, renderer, frame, "The numbers are trusting the process...", scaledDelay(state, 4), summary)) {
        return summary;
    }

    const int maxAttempts = std::max(300, static_cast<int>(state.values.size()) * 90);
    int attempts = 0;

    while (!isSortedAscending(state.values) && attempts < maxAttempts) {
        const int index = randomInt(state, 0, static_cast<int>(state.values.size()) - 2);
        frame.activeLeft = index;
        frame.activeRight = index + 1;

        const bool verboseFrame = attempts < 20 || attempts % 12 == 0;
        if (verboseFrame) {
            if (!renderStep(state,
                            renderer,
                            frame,
                            "Selecting a random adjacent pair and hoping for the best...",
                            scaledDelay(state, 1, 8),
                            summary)) {
                return summary;
            }
        }

        if (state.values[index] > state.values[index + 1]) {
            std::swap(state.values[index], state.values[index + 1]);
            if (!renderStep(state,
                            renderer,
                            frame,
                            "Lucky swap. Skill remains absent.",
                            scaledDelay(state, 1, 10),
                            summary)) {
                return summary;
            }
        }

        ++attempts;
    }

    frame.activeLeft = -1;
    frame.activeRight = -1;

    if (isSortedAscending(state.values)) {
        std::ostringstream done;
        done << "Miraculously sorted after " << attempts << " random attempt(s).";
        summary.result = AlgorithmResult::Sorted;
        summary.message = done.str();
        if (!renderStep(state, renderer, frame, done.str(), scaledDelay(state, 7), summary)) {
            return summary;
        }
    } else {
        std::ostringstream stalled;
        stalled << "Stopped after " << attempts
                << " attempt(s). The array requested more time to find itself.";
        summary.result = AlgorithmResult::TimedOut;
        summary.message = stalled.str();
        if (!renderStep(state, renderer, frame, stalled.str(), scaledDelay(state, 7), summary)) {
            return summary;
        }
    }

    return summary;
}

RunSummary runBureaucraticSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    FrameState frame;
    if (!renderStep(state,
                    renderer,
                    frame,
                    "Opening case file for positional optimization event...",
                    scaledDelay(state, 5),
                    summary)) {
        return summary;
    }

    const int count = static_cast<int>(state.values.size());
    for (int pass = 0; pass < count - 1; ++pass) {
        bool swapped = false;

        for (int index = 0; index < count - 1 - pass; ++index) {
            frame.activeLeft = index;
            frame.activeRight = index + 1;
            if (!renderStep(state,
                            renderer,
                            frame,
                            "Form 27-B submitted for adjacent comparison.",
                            scaledDelay(state, 2, 20),
                            summary)) {
                return summary;
            }

            if (state.values[index] > state.values[index + 1]) {
                if (!renderStep(state,
                                renderer,
                                frame,
                                "Swap request sent to Regional Array Manager.",
                                scaledDelay(state, 3, 25),
                                summary)) {
                    return summary;
                }
                if (!renderStep(state,
                                renderer,
                                frame,
                                "Swap request pending legal review...",
                                scaledDelay(state, 4, 30),
                                summary)) {
                    return summary;
                }
                if (!renderStep(state,
                                renderer,
                                frame,
                                "Swap approved. Preparing official movement of integers.",
                                scaledDelay(state, 3, 25),
                                summary)) {
                    return summary;
                }

                std::swap(state.values[index], state.values[index + 1]);
                swapped = true;
                if (!renderStep(state,
                                renderer,
                                frame,
                                "Swap executed. Documentation archived.",
                                scaledDelay(state, 2, 20),
                                summary)) {
                    return summary;
                }
            } else {
                if (!renderStep(state,
                                renderer,
                                frame,
                                "No swap required. Filing unnecessary paperwork anyway.",
                                scaledDelay(state, 1, 15),
                                summary)) {
                    return summary;
                }
            }
        }

        frame.activeLeft = -1;
        frame.activeRight = -1;
        if (!swapped) {
            break;
        }
    }

    summary.result = AlgorithmResult::Sorted;
    summary.message = "Sorting complete. Please allow 6 to 8 weeks for confirmation.";
    if (!renderStep(state, renderer, frame, summary.message, scaledDelay(state, 8), summary)) {
        return summary;
    }
    return summary;
}

RunSummary runChernobylSort(AppState& state, IRenderer& renderer) {
    RunSummary summary;
    summary.result = AlgorithmResult::Sorted;
    summary.message = "Reactor-assisted sorting complete. Against all reason, nothing exploded.";

    if (state.values.size() < 2) {
        FrameState frame;
        frame.radioactiveIndex = 0;
        frame.radiationRadius = 1;
        if (!renderStep(state, renderer, frame, "Reactor online. Press Q or Esc if you hate stability.", scaledDelay(state, 4), summary)) {
            return playChernobylMeltdown(state, renderer, frame);
        }
        return summary;
    }

    FrameState frame;
    frame.radioactiveIndex = randomInt(state, 0, static_cast<int>(state.values.size()) - 1);
    frame.warningBanner = "Reactor output nominal.";
    frame.footerNote = "Press Q or Esc to stop. That would be unwise.";
    if (!renderStep(state, renderer, frame, "Chernobyl Sort entering calm, heavily supervised reactor-assisted mode.", chernobylCalmDelay(state), summary)) {
        return playChernobylMeltdown(state, renderer, frame);
    }

    const int count = static_cast<int>(state.values.size());
    int totalPasses = 0;
    for (int pass = 0; pass < count - 1; ++pass) {
        frame.radiationRadius = std::min(count, pass / 2 + 1);

        std::ostringstream beginPass;
        beginPass << "Core stable. Radiation radius: " << frame.radiationRadius
                  << ". Everything is taking its time, which is definitely comforting.";
        if (!renderStep(state, renderer, frame, beginPass.str(), chernobylCalmDelay(state), summary)) {
            return playChernobylMeltdown(state, renderer, frame);
        }

        bool swapped = false;
        for (int index = 0; index < count - 1 - pass; ++index) {
            frame.activeLeft = index;
            frame.activeRight = index + 1;
            if (!renderStep(state,
                            renderer,
                            frame,
                            "Comparing neighboring elements under very deliberate reactor policy...",
                            chernobylCalmDelay(state),
                            summary)) {
                return playChernobylMeltdown(state, renderer, frame);
            }

            if (state.values[index] > state.values[index + 1]) {
                std::swap(state.values[index], state.values[index + 1]);
                moveTrackedIndexOnSwap(frame.radioactiveIndex, index, index + 1);
                swapped = true;
                if (!renderStep(state,
                                renderer,
                                frame,
                                "Swap performed. The reactor approves with unsettling patience.",
                                chernobylCalmDelay(state),
                                summary)) {
                    return playChernobylMeltdown(state, renderer, frame);
                }
            }
        }

        frame.activeLeft = -1;
        frame.activeRight = -1;
        ++totalPasses;
        if (!swapped) {
            break;
        }
    }

    std::ostringstream complete;
    complete << "Sorting complete after " << totalPasses << " pass(es). You resisted the stop button.";
    if (!renderStep(state, renderer, frame, complete.str(), chernobylCalmDelay(state), summary)) {
        return playChernobylMeltdown(state, renderer, frame);
    }
    return summary;
}

} // namespace

bool isSortedAscending(const std::vector<int>& values) {
    for (std::size_t index = 1; index < values.size(); ++index) {
        if (values[index - 1] > values[index]) {
            return false;
        }
    }

    return true;
}

std::vector<int> generateRandomArray(AppState& state) {
    const int size = state.configuredArraySize > 0 ? state.configuredArraySize : randomInt(state, 11, 24);
    std::vector<int> values(static_cast<std::size_t>(size));
    for (int& value : values) {
        value = randomInt(state, 2, 40);
    }
    return values;
}

int randomInt(AppState& state, int low, int high) {
    std::uniform_int_distribution<int> distribution(low, high);
    return distribution(state.rng);
}

std::vector<AlgorithmSpec> buildAlgorithmCatalog() {
    std::vector<AlgorithmSpec> algorithms;
    algorithms.push_back({"Gaslight Sort", "O(1)", "Declares the list sorted and blames you for noticing otherwise.", &runGaslightSort});
    algorithms.push_back({"Denial Sort", "O(n) feelings", "Refuses to acknowledge inversions and calls the array healthy.", &runDenialSort});
    algorithms.push_back({"Mitosis Sort", "O(n * cells)", "Why the bars are multiplying is now a biological question.", &runMitosisSort});
    algorithms.push_back({"Stalin Sort", "O(n) purges", "Deletes every bar that refuses to already be in order.", &runStalinSort});
    algorithms.push_back({"Scisors Sort", "O(n^2) haircuts", "Cuts every previous bar in half whenever it sees an inversion.", &runScisorsSort});
    algorithms.push_back({"Growth Sort", "O(n^2) hormones", "Insertion sort while the bars keep growing at different rates.", &runGrowthSort});
    algorithms.push_back({"Uranium Sort", "O(n^2) but glowing", "Bubble sort with radiological side effects.", &runUraniumSort});
    algorithms.push_back({"Lottery Sort", "O(luck)", "Randomly compares neighbors until destiny intervenes.", &runLotterySort});
    algorithms.push_back({"Doomscroll Sort", "O(n) distractions", "Gets sidetracked by headlines between the occasional useful swap.", &runDoomscrollSort});
    algorithms.push_back({"Hungry Sort", "O(n) calories", "One bar eats the rest until only a technically sorted survivor remains.", &runHungrySort});
    algorithms.push_back({"Cowboy Sort", "O(yolo)", "Sorts recklessly until it simulates a crash with impressive confidence.", &runCowboySort});
    algorithms.push_back({"Passive-Aggressive Sort", "O(n^2) sighs", "Sorts correctly, but only after making everyone uncomfortable.", &runPassiveAggressiveSort});
    algorithms.push_back({"Bureaucratic Sort", "O(n^2 forms)", "Every swap requires a tragic amount of approval.", &runBureaucraticSort});
    algorithms.push_back({"Equality Sort", "O(n) outcomes", "Computes the average and eliminates the concept of comparison.", &runEqualitySort});
    algorithms.push_back({"Equity Sort", "O(n) shareholders", "Promotes every value to the largest one on the board.", &runEquitySort});
    algorithms.push_back({"Conspiracy Sort", "O(n^2) accusations", "Blames random indices while secretly bubble-sorting the evidence.", &runConspiracySort});
    algorithms.push_back({"Impostor Sort", "O(n^2) apologies", "Insertion sort, except it keeps saying it probably should not be here.", &runImpostorSort});
    algorithms.push_back({"Quantum Sort", "O(?)", "Observation forces the array to collapse into something legally questionable.", &runQuantumSort});
    algorithms.push_back({"Snake Oil Sort", "O(n^2) synergy", "Selection sort with louder marketing and fewer ethics.", &runSnakeOilSort});
    algorithms.push_back({"Chernobyl Sort", "O(run until you panic)", "Behaves like Uranium Sort until you hit stop and doom everybody.", &runChernobylSort});
    return algorithms;
}
