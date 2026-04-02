# Cursed Sorting

Cursed Sorting is a terminal-based Windows sorting visualizer built around deliberately terrible algorithms. It renders an array as horizontal bars, logs status messages in a side pane, and lets you watch a collection of cursed sorting ideas either succeed, fail, lie, or melt down.

## What It Does

- Renders animated bar-based sorting in the terminal.
- Shows a live status/message log beside the bars.
- Supports interrupting long-running algorithms with `Q` or `Esc`.
- Includes deterministic hooks for testing with `--seed`, `--delay-ms`, and `--self-test`.
- Ships with 20 algorithms:
  `Gaslight`, `Denial`, `Mitosis`, `Stalin`, `Scisors`, `Growth`, `Uranium`, `Lottery`, `Doomscroll`, `Hungry`, `Cowboy`, `Passive-Aggressive`, `Bureaucratic`, `Equality`, `Equity`, `Conspiracy`, `Impostor`, `Quantum`, `Snake Oil`, and `Chernobyl`.

## Requirements

- Windows Terminal or the VS Code integrated terminal with ANSI color support.
- CMake 3.20 or newer.
- A modern C++17 compiler.
  Recommended: Visual Studio Build Tools 2022 with the Desktop C++ workload.

## Build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

The executable will be produced as `build/Release/cursed_sorting.exe` for multi-config generators like Visual Studio, or `build/cursed_sorting.exe` for single-config generators.

## Run

```powershell
.\build\Release\cursed_sorting.exe
```

Common options:

```text
--delay-ms N   Set the base animation delay in milliseconds.
--seed N       Use a fixed RNG seed for repeatable runs.
--size N       Force a fixed array size for the whole session.
--self-test    Run the built-in test suite instead of the app.
--help         Show usage.
```

Examples:

```powershell
.\build\Release\cursed_sorting.exe --size 40
.\build\Release\cursed_sorting.exe --delay-ms 20 --seed 12345
.\build\Release\cursed_sorting.exe --self-test
```

## Controls

- Enter a menu number to pick an algorithm.
- Enter `0` to quit.
- During sorting, press `Q` or `Esc` to stop.
- `Chernobyl Sort` is special: stopping it triggers the meltdown sequence instead of a normal interrupt.

## Notes

- This project is intentionally theatrical. Any crashes, meltdowns, or corruption are simulated unless explicitly stated otherwise.
- `Cowboy Sort` currently simulates a crash instead of actually invoking undefined behavior.
- `Idea.md` contains the algorithm backlog and source material for future additions.

## Development

Run the built-in checks after changes:

```powershell
.\build\Release\cursed_sorting.exe --self-test
```

If you are using VS Code with CMake Tools, make sure the extension is pointed at a real `cmake.exe` and that your selected kit uses a C++17-capable compiler.
