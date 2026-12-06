# CPP-Donkey-Kong-Project

A two-person CSE 3150 C++ project and an Allegro 5 foundation for an original arcade-style platformer inspired by 1981-era Donkey Kong. The current build opens a movement lab with an original pixel-art character, connected platforms, and two ladders.

## Requirements

- C++17 compiler (UCRT64 GCC on Windows or Apple Clang on macOS)
- CMake 3.16 or newer, Ninja, pkg-config (provided by pkgconf), Allegro 5.2, and Git

### Windows with MSYS2 UCRT64

Install [MSYS2](https://www.msys2.org/) and open its **UCRT64** terminal, including when using VS Code. Update MSYS2 with `pacman -Syu`. If asked to close the terminal, reopen UCRT64 and rerun the update. Run the following from the cloned repository.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-allegro
echo "$MSYSTEM"
pkg-config --modversion allegro-5 allegro_primitives-5
cmake -S . -B build -G Ninja
cmake --build build
./build/arcade_foundation.exe
```

`MSYSTEM` should print `UCRT64`. Install MSYS2's Git with `pacman -S --needed git` if Git is unavailable inside that terminal.

### macOS with Homebrew

Install Apple's Command Line Tools with `xcode-select --install` if needed and set up [Homebrew](https://brew.sh/). Use a native shell and Homebrew installation for the Mac's architecture. Run the following from the cloned repository.

```bash
brew install cmake ninja pkgconf allegro
sw_vers
uname -m
clang++ --version
pkg-config --modversion allegro-5 allegro_primitives-5 allegro_main-5
cmake -S . -B build -G Ninja
cmake --build build
./build/arcade_foundation
```

### Movement lab

| Control | Action |
| --- | --- |
| Left / A, Right / D | Walk left or right |
| Up / W, Down / S | Enter or move along a ladder when aligned |
| Space | Jump once per press from the ground |
| R | Reset to the lab spawn |
| F3 | Toggle collision guides and window-title telemetry |
| Escape | Exit |

The left ladder connects the starting floor to the middle walkway. Follow that walkway uphill to the second ladder, which connects the two sloped surfaces. Walk to either end of the middle or top walkway to test falling. F3 shows pink platform lines and gold ladder bounds. The hitbox and feet marker are green when grounded and cyan when jumping, falling, or climbing. The title shows the exact state, grounded status, feet position, and velocity.

### Tests

Run the deterministic controller tests after building:

```bash
ctest --test-dir build --output-on-failure
```

Then launch the game and check the application and artwork:

1. Hold and release both movement directions and try both together. Check that the player stops on release, opposite directions cancel, and left/right poses mirror. Try the arrow keys and letter aliases.
2. On the floor, hold Space through landing, then release and press it again. Confirm one jump per press. Try a second press midair, then try a directional jump and press the opposite direction while airborne.
3. Climb the first ladder from the floor. Release the climb key partway up, try Space, then continue to the top and walk away. Descend from the top. Repeat in both directions on the sloped ladder. Check that foot contact follows the seams uphill and downhill, and that walking off an edge drops the player onto a lower surface when one is beneath them.
4. Toggle F3 and compare the facing directions, walking cycle, tucked jump, braced fall, and rear-facing ladder poses. At the sloped ladder, check that the reach cycle begins after centering and freezes when the climb key is released. Press R during a paused climb and check that the character returns to the spawn in Idle. Walk off the bottom floor and check the automatic lab reset.
5. Hold a movement key, switch to another window, release the key there, and return. Confirm the player stays still. Check the default 672 × 768 viewport, resize the window, and confirm the canvas stays centered, proportional, and crisp at integer scales.
6. Test Escape and the window close button on separate launches. Check for status 0 with `echo $?` immediately after each run.

See [the movement walkthrough](docs/DESIGN.md#player-controller) for tuning defaults and [the level integration contract](docs/DESIGN.md#connecting-a-production-level) for geometry requirements.

### Troubleshooting

- **Allegro or pkg-config missing.** Check `command -v cmake ninja pkg-config`. On Windows use UCRT64 tools and run the executable from that shell so Allegro's DLLs are on the path. On macOS check `brew --prefix allegro` and the pkg-config command above. If the formula is installed but its modules are undiscoverable, retry with `export PKG_CONFIG_PATH="$(brew --prefix allegro)/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"`. Keep the compiler and packages on the same architecture.
- **macOS linker reports a missing entry point.** Verify that `pkg-config --libs allegro_main-5` succeeds. The shared CMake target links that addon on macOS, and the entry-point source uses Allegro's required two-argument `main` signature.
- **CMake cached another generator or compiler.** Configure into a fresh directory such as `build-retry`, then build and run from it.
- **Window creation fails.** Read the error printed in the terminal and retry from an interactive desktop session.

## Project layout and ownership

| Path | Purpose and owner |
| --- | --- |
| `CMakeLists.txt`, `src/main.cpp`, `src/core/`, `include/core/` | Build, entry point, and game coordination. Shared. |
| `src/gameplay/`, `include/gameplay/` | Developer 1 owns character movement, collision response, enemies, barrels, hammer, animation, and effects. |
| `include/levels/LevelGeometry.hpp` | Shared, read-only interface from level to gameplay. |
| `src/levels/`, `src/ui/`, `include/ui/`, `assets/levels/` (planned) | Developer 2 owns level geometry, UI, scoring, lives, bonus, and progression. |
| `docs/` | Shared design, collaboration, and AI use records. |
| `tests/` | Deterministic player movement and collision tests. |
