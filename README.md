# CPP-Donkey-Kong-Project

A two-person CSE 3150 C++ project and an Allegro 5 foundation for an original arcade-style platformer inspired by 1981-era Donkey Kong. The current build opens a hazard lab with an original gorilla thrower, rolling barrels, and the movement lab's connected platforms and two ladders.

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

### Hazard lab

| Control | Action |
| --- | --- |
| Left / A, Right / D | Walk left or right |
| Up / W, Down / S | Enter or move along a ladder when aligned |
| Space | Jump once per press from the ground |
| B | Turn hazards on or off. Turning them off clears the barrels. |
| R | Reset the player, oil, and seeded barrel schedule |
| 1–5 | Set internal barrel difficulty |
| T | Pause or resume automatic throws |
| O | Toggle the lab oil state |
| Z / X / C | Release a regular roller, wild drop, or blue drop |
| F3 | Toggle collision guides and window-title telemetry |
| Escape | Exit |

The left ladder connects the starting floor to the middle walkway. Follow that walkway uphill to the second ladder, which connects the two sloped surfaces. Walk to either end of the middle or top walkway to test falling. F3 shows pink platform lines and gold ladder bounds. The hitbox and feet marker are green when grounded and cyan when jumping, falling, or climbing. The title shows the exact state, grounded status, feet position, and velocity.

The gorilla on the upper walkway cues each automatic release with a reach and a visible held barrel. The blue opener lights the lab oil drum. A hit resets the lab. Turn hazards off with **B** to run movement checks without barrels. Use **T** with hazards enabled to try manual throws in isolation. **F3** adds the latest ladder ID, outcome, reason, player offsets and input, and random byte (`-1` when the rule needed no draw). It also shows active barrel information and event IDs. Guides are amber while rolling or settling, coral in free fall or during a throw, and cyan on a ladder.

### Tests

Run the deterministic controller and hazard tests after building:

```bash
ctest --test-dir build --output-on-failure
```

Then launch the game and check the application and artwork:

1. Press **F3**, then **R** with automatic throws enabled. Watch the blue barrel drop and the title report `Blue reached oil`. Press **T** to pause automatic throws.
2. With oil lit, press **5**, then **Z**. Try holding toward the upper ladder as the barrel reaches it. Repeat with neither direction held or both held. Read the last decision in the title. Rows `L0`, `L1`, and `L2` identify the left, middle, and broken right ladders. Toggle oil off with **O** for a forced descent, then toggle it on after commitment and watch the barrel continue.
3. Compare an **X** wild drop with a **C** blue drop. To test a clearance, meet a rolling barrel head-on where it has space on both sides. Jump toward it from about 25 logical pixels away and look for `Clear` after landing. Jump late to compare the hit response.
4. Toggle hazards off with **B** for the movement checks below. Re-enable them and resume automatic throws with **T** if paused.

#### Movement checks

1. Hold and release both movement directions and try both together. Check that the player stops on release, opposite directions cancel, and left/right poses mirror. Try the arrow keys and letter aliases.
2. On the floor, hold Space through landing, then release and press it again. Confirm one jump per press. Try a second press midair, then try a directional jump and press the opposite direction while airborne.
3. Climb the first ladder from the floor. Release the climb key partway up, try Space, then continue to the top and walk away. Descend from the top. Repeat in both directions on the sloped ladder. Check that foot contact follows the seams uphill and downhill, and that walking off an edge drops the player onto a lower surface when one is beneath them.
4. Toggle F3 and compare the facing directions, walking cycle, tucked jump, braced fall, and rear-facing ladder poses. At the sloped ladder, check that the reach cycle begins after centering and freezes when the climb key is released. Press R during a paused climb and check that the character returns to the spawn in Idle. Walk off the bottom floor and check the automatic lab reset.
5. Hold a movement key, switch to another window, release the key there, and return. Confirm the player stays still. Check the default 672 × 768 viewport, resize the window, and confirm the canvas stays centered, proportional, and crisp at integer scales.
6. Test Escape and the window close button on separate launches. Check for status 0 with `echo $?` immediately after each run.

See [the movement walkthrough](docs/DESIGN.md#player-controller), [the barrel and thrower walkthrough](docs/DESIGN.md#barrel-hazards), and [the level integration contract](docs/DESIGN.md#connecting-a-production-level).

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
| `tests/` | Deterministic player and barrel movement, collision, and event tests. |
