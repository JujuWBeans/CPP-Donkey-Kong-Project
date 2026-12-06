# AI usage

## Tool and prompt

OpenAI Codex was used in the Codex desktop app. The student-provided request was **CSE 3150 — Original Donkey Kong Arcade Recreation, Phase 0: Cross-Platform Collaborative Project Foundation**. It asked Codex to inspect the repository and toolchain, implement a C++17/CMake/Allegro diagnostic application, write build and collaboration documentation, establish contracts for two developers, and validate the result where possible.

The prompt specified a fixed 60 Hz loop, a 224 × 256 logical canvas, a 3× default window, original placeholder graphics, and separate ownership for gameplay versus levels and game systems. It also requested manual student review before any commit, push, or pull request. This is a summary of the supplied prompt.

## Assistance and affected files

- Codex authored `CMakeLists.txt` and `.gitignore` for the shared build and generated-file exclusions.
- Codex authored `src/main.cpp`, `src/core/Application.cpp`, and `include/core/Application.hpp` for initialization, the event loop, input, rendering, state, and resource cleanup.
- Codex expanded `README.md` and drafted `docs/DESIGN.md`, `docs/COLLABORATION.md`, and this disclosure.
- Codex consulted the [Allegro main addon manual](https://liballeg.org/a5docs/trunk/main.html), [Allegro graphics manual](https://liballeg.org/a5docs/trunk/graphics.html), [MSYS2 Allegro package](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-allegro), and [Homebrew Allegro formula](https://formulae.brew.sh/formula/allegro) for platform guidance.
- Codex built the project with the local Windows UCRT64 tools. A graphical smoke test measured the window and canvas pixels at 3× and 2×, checked movement and release using posted Right Arrow key events, and checked that Escape and a window close request returned exit code 0. Codex also checked compiler warnings and Git exclusions.

## Limitations

The screen exercises the runtime with geometric placeholders. The shared development contracts are documented as Phase 1 interfaces and have yet to be exercised by gameplay code. Native macOS testing is pending and should be recorded by the teammate after a local build and smoke test.

## Student contribution log

Each student can record dated entries describing their own design decisions, code or documentation contributions, review findings, and tests they actually ran. Include files or commit IDs when available.
