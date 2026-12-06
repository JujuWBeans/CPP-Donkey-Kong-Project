# CPP-Donkey-Kong-Project

A two-person CSE 3150 C++ project and an Allegro 5 foundation for an original arcade-style platformer inspired by 1981-era Donkey Kong. Phase 0 opens a diagnostic window with original geometric graphics and a movable marker.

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

### Diagnostic controls and smoke test

- Confirm the window opens at 672 × 768 (3× the 224 × 256 canvas) and the mint stripes have crisp edges.
- Hold each arrow key to move the white marker. Release it and confirm the marker stops. Move it against an edge and confirm it stays in bounds.
- Resize to a wider shape and check that the canvas stays centered and keeps its proportions with black bars.
- Press **Escape** and confirm the process returns to the terminal. Launch it again and test the window close button. Both should return status 0 (`echo $?` immediately after exit).

### Troubleshooting

- **Allegro or pkg-config missing.** Check `command -v cmake ninja pkg-config`. On Windows use UCRT64 tools and run the executable from that shell so Allegro's DLLs are on the path. On macOS check `brew --prefix allegro` and the pkg-config command above. If the formula is installed but its modules are undiscoverable, retry with `export PKG_CONFIG_PATH="$(brew --prefix allegro)/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"`. Keep the compiler and packages on the same architecture.
- **macOS linker reports a missing entry point.** Verify that `pkg-config --libs allegro_main-5` succeeds. The shared CMake target links that addon on macOS, and the entry-point source uses Allegro's required two-argument `main` signature.
- **CMake cached another generator or compiler.** Configure into a fresh directory such as `build-retry`, then build and run from it.
- **Window creation fails.** Read the error printed in the terminal and retry from an interactive desktop session.

## Project layout and ownership

| Path | Purpose and owner |
| --- | --- |
| `CMakeLists.txt`, `src/main.cpp`, `src/core/`, `include/core/` | Build, entry point, and game coordination. Shared. |
| `src/gameplay/`, `include/gameplay/`, `assets/sprites/characters/`, `assets/sounds/gameplay/` (planned) | Developer 1 owns character movement, collision response, enemies, barrels, hammer, animation, and effects. |
| `src/levels/`, `include/levels/`, `src/ui/`, `include/ui/`, `assets/levels/` (planned) | Developer 2 owns level geometry, UI, scoring, lives, bonus, and progression. |
| `docs/` | Shared design, collaboration, and AI use records. |
| `tests/` (planned) | Add automated tests as gameplay contracts gain implementations. |

Both developers review shared contracts, test integration, and maintain cross-platform compatibility, documentation, and the final presentation. See [Design](docs/DESIGN.md), [Collaboration](docs/COLLABORATION.md), and [AI usage](docs/AI_USAGE.md).
