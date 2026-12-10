# CPP-Donkey-Kong-Project

A two-person CSE 3150 C++ project and an Allegro 5 foundation for an original arcade-style platformer inspired by 1981-era Donkey Kong. New Game plays Girder Climb, Hoist Yard, and Boltworks. Demo offers all three production boards, the four development layouts, and tools for testing gameplay and animation.

## Requirements

- C++17 compiler (UCRT64 GCC on Windows or Apple Clang on macOS)
- CMake 3.16 or newer, Ninja, pkg-config (provided by pkgconf), Allegro 5.2, and Git

### Windows with MSYS2 UCRT64

Install [MSYS2](https://www.msys2.org/) and open its **UCRT64** terminal, including when using VS Code. Update MSYS2 with `pacman -Syu`. If asked to close the terminal, reopen UCRT64 and rerun the update. Run the following from the cloned repository.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-allegro
echo "$MSYSTEM"
pkg-config --modversion allegro-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5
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
pkg-config --modversion allegro-5 allegro_primitives-5 allegro_main-5 allegro_audio-5 allegro_acodec-5
cmake -S . -B build -G Ninja
cmake --build build
./build/arcade_foundation
```

### Main menu and New Game

Launch without arguments to open the main menu. Choose **New Game** for the production run, **Demo** for the board selector and testing tools, **Audio Options** for volume and mute, or **Quit**. Use Up/Down and Enter, or click a button. `--lab` highlights Demo in the menu. Run `--help` for launch options.

In New Game, climb the alternating ladders to rescue Pauline on the top floor. Arrows/WASD move and climb, Space jumps, P pauses, Escape returns to the menu, and R starts a fresh run. Each purse, parasol or hat awards 500 points. A safely landed barrel jump awards 100 per barrel. Collecting a hammer awards no points; smashing barrels or fireballs retains its existing awards. Death spends one life, restores the stage and preserves score. Reaching or passing 2,000 points earns one extra life per run, including a fourth HUD icon when all starting lives remain. The rescue leads to a Level Clear screen; Enter loads the next registered level, or starts a fresh run after the final level. Escape returns to the menu. Demo shortcuts are disabled during New Game.

Press Enter after clearing Girder Climb to continue to Hoist Yard, then again after clearing Hoist Yard to enter Boltworks. Use the lift shafts and time the east ladder past the springs in Hoist Yard. Remove all eight fasteners in Boltworks. New Game uses the current ordered list in `src/levels/NewGameLevels.cpp`. [Hoist Yard route](docs/ELEVATOR_BOARD.md) · [Boltworks and Girder Climb](docs/RIVET_BOARD.md)

### Demo controls

Choose Demo, then select a production board or one of the four laboratories. The production conveyor remains unavailable. The controls below apply in Demo. [Complete Demo guide](docs/DEVELOPER_DEMO.md)

| Control | Action |
| --- | --- |
| Left / A, Right / D | Walk left or right |
| Up / W, Down / S | Enter or move along a ladder when aligned |
| Space | Jump once per press from the ground |
| B | Switch between combat and movement-only testing. Clears active hazards. |
| R | Reset the current stage and clear held gameplay input |
| 1–5 | Set internal hazard difficulty |
| T / Delete | Toggle all automatic spawns, or clear hazards and turn off automatic spawns |
| O | Toggle the lab oil state |
| Z / X / C | Release a regular roller, wild drop, or blue drop |
| F | Spawn a fireball at a supported authored start, subject to capacity |
| P | Pause or resume the lab, including character sequences |
| V | Open the sequence viewer |
| F1 / F2 | Open developer controls or the board selector |
| F3 | Toggle collision guides and window-title telemetry |
| F4 / F5 | Open the spawn panel or, while paused, advance one tick |
| Home / F6 | Jump to Girder Climb or the conveyor lab |
| F7 / F8 | Jump to production Hoist Yard or Boltworks |
| F9 | Open or close the developer sprite preview |
| F10 | Toggle master audio mute |
| F11 / F12 | Decrease or increase master volume |
| Escape | Return to the menu |

In the Movement Lab, the left ladder connects the starting floor to the middle walkway. Follow that walkway uphill to the second ladder, which connects the two sloped surfaces. Walk to either end of the middle or top walkway to test falling. F3 shows pink platform lines and gold ladder bounds. The hitbox and feet marker are green when grounded and cyan when jumping, falling, or climbing. The title shows the exact state, grounded status, feet position, and velocity.

The blue opener lights the oil drum and queues the first fireball. Hammer pickups are on the floor and the middle walkway. Contact starts an automatic two-pose swing. You can keep walking while powered up. Jumping and starting a ladder climb are unavailable until the hammer expires. The lab waits for the death animation to complete before resetting. Use **T** to pause automatic throws while you test individual hazards. **F3** shows fireball population and decisions, the current hammer attack box and timer, fall distance, death cause, and the earlier barrel diagnostics.

The purse, parasol, and hat are lab pickup fixtures. The rescue actor waves on the upper walkway. With F3 enabled, the gold box marks the separate completion region. Climb the first two complete ladders from the floor, then walk left across the upper slope to reach it. The lab pauses gameplay during the thrower's departure and holds the final pose until **R**. The **V** preview demonstrates the final-rescue reaction separately.

### Tests

Run the deterministic gameplay, configuration, repeated lifecycle, startup and audio tests after building:

```bash
ctest --test-dir build --output-on-failure
```

The audio tests have no playback device requirement. For a separate device and asset check, run `./build/audio_manager_tests.exe --device` on Windows or `./build/audio_manager_tests --device` on macOS. CMake copies the WAVs into `build/assets/audio`. The game resolves that directory from its executable and can launch from another working directory. If audio is unavailable, gameplay continues in silence and the terminal shows the diagnostic. [Audio design and asset inventory](docs/AUDIO.md)

The Phase 6C audit records later-US arcade reference behavior, project measurements, validation, and production integration questions. [Arcade accuracy audit](docs/ARCADE_ACCURACY.md) · [Teammate handoff](docs/ARCADE_ACCURACY_HANDOFF.md)

For clean diagnostics, select a fresh Ninja build directory per configuration. Change `Debug` and `build-debug` to `Release` and `build-release` for the second run.

```bash
cmake -S . -B build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DARCADE_WARNINGS=ON
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure
```

Supported GCC or Clang toolchains can opt into `-DARCADE_SANITIZERS=address,undefined` in a separate build. Configuration probes the requested toolchain and reports missing runtimes. The normal build uses neither option by default. For the deterministic soak, run `./build-debug/stage_lifecycle_tests --soak` (append `.exe` on Windows). [Reliability results](docs/RELIABILITY.md)

Then launch the game and check the application and artwork:

1. Press **F3**, then **R** with automatic throws enabled. Watch the blue barrel land, the oil ignite, and the first fireball emerge after its delay. Press **T** to pause automatic throws and **C** to feed another blue barrel to the drum. Compare with **Z**, which releases a regular barrel.
2. Walk right along the floor to collect the hammer. Compare the two F3 attack boxes, tap Space, then let the hammer expire and try jumping again. Use **F** to send a fireball toward a swing or allow an unprotected body hit. Observe the death animation and automatic reset.
3. With combat enabled, walk off the bottom floor and check the out-of-bounds cause. Drop from the middle walkway to the bottom floor and check the excessive-fall cause. Toggle **B** for the movement checks below.
4. Pick up an item and check that it disappears and the title reports one event. Press **P**, hold a movement key, and confirm time and movement stop. Resume, climb to the upper platform, and walk left into the F3 gold region. Pause midway through the departure, resume it, and confirm one sequence completion. Use **R** to restore the pickups and actor.

#### Movement checks

1. Hold and release both movement directions and try both together. Check that the player stops on release, opposite directions cancel, and left/right poses mirror. Try the arrow keys and letter aliases.
2. On the floor, hold Space through landing, then release and press it again. Confirm one jump per press. Try a second press midair, then try a directional jump and press the opposite direction while airborne.
3. Climb the first ladder from the floor. Release the climb key partway up, try Space, then continue to the top and walk away. Descend from the top. Repeat in both directions on the sloped ladder. Check that foot contact follows the seams uphill and downhill, and that walking off an edge drops the player onto a lower surface when one is beneath them.
4. Toggle F3 and compare the facing directions, walking cycle, tucked jump, braced fall, and rear-facing ladder poses. At the sloped ladder, check that the reach cycle begins after centering and freezes when the climb key is released. Press R during a paused climb and check that the character returns to the spawn in Idle. Walk off the bottom floor and check the automatic lab reset.
5. Hold a movement key, switch to another window, release the key there, and return. Confirm the player stays still. Check the default 672 × 768 viewport, resize the window, and confirm the canvas stays centered, proportional, and crisp at integer scales.
6. Check that Escape returns to the menu in both New Game and Demo. Use Quit and the window close button on separate launches; check for status 0 with `echo $?` immediately after each exit.

#### Conveyor lab checks

1. Press **F6** and **F3**. Watch Mario drift without input on the lower belt. Compare **Left** and **Right** against the title's belt, walking, and effective velocities. Tap **Space** without a direction to see drift stop until landing. Check a complete reversal and use **P** to freeze moving devices.
2. Climb the left ladder to the fixed middle belt. Climb the right ladder during its retracted wait, hold **Up** as it extends, and finish on the upper belt. Try entering it from above while the gap is visible. Walk to the marked goal region to see the departure start from the gorilla's current position.
3. On separate attempts, clear a lower tub with a jump, strike one using the floor hammer, and allow one to hit Mario. Watch the middle belt feed its oil drum. **F** requests a fireball immediately, and the stage timer can spawn one independently. Compare hammer contact against a tub and contact with the oil flame. Reset with **R** and switch back with **F6**.

#### Elevator lab checks

1. Press **F7** and **F3**, then jump right from the starting ledge onto the ascending lift. Wait on the lift and walk a few pixels. Check that the rider ID and foot contact stay stable, and that vertical lift travel adds no fall distance. Jump toward the middle ledge before the shaft endpoint. Repeat and stay on the lift through its endpoint to see the death animation.
2. From the middle ledge, time a jump onto the descending lift and aim for the right-hand platform. Compare an upward interception, a descending landing, and a miss. Check the lower hazard region on a separate attempt. The middle-room ladder and the right-hand ladders let you check fireball routes and pickup contact separately.
3. Watch the springs on the upper walkway across several releases. Compare their starting offsets, bounce positions, and drops. Use **1** and **5** to compare cadence. Pause with **P**, reset with **R**, and check that a fresh seed appears in the title. Time the upper ladder and enter the goal to play the departure. Use **F6** to return to the conveyor lab.

#### Rivet lab checks

1. Press **F8** and **F3**. Walk onto the gold lower rivet and stop. The title should show it armed while the visible bridge stays intact. Walk off to finish removal, then jump back across the opening. On another attempt, walk back into the opening to check falling.
2. Watch the side on which a Firefox appears as you move through the midpoint. After taking the left-side hammer, destroy a Firefox with a forward swing. Move to the opposite side before its replacement arrives. Try a fresh attempt without the hammer and observe a Firefox turn at the gap.
3. Walk right across the lower rivet, climb the right ladder, and cross the upper rivet to the left. The lab should hold play, drop Kong, and show the reunion. Press **P** to pause partway through and **R** to restore the original structure. Use **F2** to return to the other laboratories.

#### Visual checks

Press **F9** from any lab to inspect the sprites together. **P** stops the preview clock, **Left** and **Right** step it, and **F3** adds guides for foot anchors and hammer extents. Return with **F9** to resume the previous lab. Use **F3** there to check actual collision boxes. Resize below and above the 224 × 256 logical canvas to inspect nearest-neighbor scaling and letterboxing. [Visual design and origins](docs/VISUAL_DESIGN.md)

See [the movement walkthrough](docs/DESIGN.md#player-controller), [the barrel and thrower walkthrough](docs/DESIGN.md#barrel-hazards), and [the level integration guide](docs/LEVEL_INTEGRATION.md).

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
| `tests/` | Deterministic movement, barrel routing and steering, and combat tests. |
