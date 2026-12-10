# Final quality assurance

## Repository and corrections

The Windows checkout started on `main` at `0577c5f`, six commits behind GitHub’s `b16ce91` (PR #22). The working copy already contained the incoming sources and assets, apart from two older headers. Comparing the files against the fetched Git blobs established which changes belonged to the incoming commits. The local branch moved forward without discarding user edits or merging another branch. The progression and scoring branch and the teammate’s pause, UI, and level integration changes were already included in the fetched history.

| Severity | Reproduction and cause | Correction and verification |
| --- | --- | --- |
| Critical | The starting local build stopped in `StageGameplay.cpp` at `nextJumpAwardId_` because its local header was stale. A clean build of the fetched integration also failed in the application. `Application.hpp` lacked the high-score type and had an older `run` signature. `GameSession` lacked the methods called by the coordinator, and `CMakeLists.txt` omitted `HighScore.cpp` from the linked library. | Reconciled the stale headers with the incoming changes, restored the session API and implementation, and linked the existing record store once through `arcade_gameplay`. Clean builds exercise the actual app entry point and the tests against that library. |
| High | The fetched application did not post gameplay awards to the run, advance the bonus clock, pay the completion bonus, or consistently checkpoint the record. The inline fallback score model still used obsolete award values and the old extra-life threshold. | `Application::update` now routes the fixed-step events to `GameSession`, updates popups from the resulting awards, and applies one bonus at a valid clear. The final life triggers Game Over and saves the record. Demo uses its own session. Two board regressions now assert the established scoring rules. `run_scoring`, `ui_session`, `girder_stage`, `conveyor_board`, `high_score`, and `score_popups` exercise the policy and related state changes. |

The inline scorer and restored scorer were consolidated in `GameSession`. The existing stage providers, sprites, audio assets, movement parameters, and developer controls stayed in place. No tracked files were deleted. See [run scoring and progression](RUN_SCORING.md) for the intended timing and award values.

## Feature inventory

| Area | Evidence and scope |
| --- | --- |
| Startup, menu, and input | `lab_help` runs the shipped executable, and `girder_stage` checks menu hit regions. The actual Windows window and input checks are recorded below. |
| Mario and collision | `player_movement` checks fixed-step jump trajectories, slopes, landings, ladder transitions, broken ladders, and edge behavior. `ui_session` checks that hazard credit waits for a safe landing. The pass made no movement tuning changes. |
| Girder Climb | `girder_stage` follows the production climb, exercises the alternate ladder rules, collects all three items, reaches the goal, pays the bonus, and finishes the departure once. `barrel_hazards` adds seeded steering, releases, caps, and landing cases. |
| Mixing Yard | `conveyor_stage` and `conveyor_board` exercise belt carry, retracting ladders, tub movement, hammer and pickup awards, and both routes to the rescue. |
| Hoist Yard | `elevator_stage`, `elevator_board`, and `stage_lifecycle` cover lift carry, spring contact, pit death, and a production route. |
| Boltworks | `rivet_stage` and `rivet_board` cover traversals, rivet removal, opened gaps, clear events, and the defeat sequence. |
| Combat and stage ownership | `stage_combat` and `stage_integration` cover hammer, oil, fireball, death, configurable placements, event emission, and resets through the shared level definitions. |
| Progression and cinematics | `cinematics`, `new_game_levels`, `run_scoring`, and the board suites cover opening and height timing, provider identity, clear events, and route slots through L=06, including repeated barrel visits and the post-rivet level change. |
| Score, lives, and bonus | `run_scoring`, `ui_session`, and `score_popups` check duplicate suppression, bonus policy and expiry, cumulative score, the one-time 7000-point life, and score display data. `high_score` covers persistence, malformed data, and failure recovery. |
| Graphics and animation | The board and cinematic tests cover animation states and timing. The Windows smoke checks supplement those tests. A full frame-by-frame art review at every window size remains open. |
| Audio | `audio_cues` and `audio_manager_silent` cover cue routing and device-unavailable handling. The separate device check below measures playback initialization and output. Subjective listening remains open. |
| Developer Demo | `developer_tools` covers selectors, spawn anchors, and test-only gameplay commands. Demo awards use `demoSession_` and never reach the production record store. |

## Resource ownership and performance

- The application keeps the Allegro system alive until its audio, display, canvas, timer, and queue have been released. `AudioManager::Impl` releases its samples, instances, mixers, and voice, including on setup failure. `HighScore` scopes the exclusive file lock to read, compare, and replace. Stage restart reloads configured entities and clears per-attempt state while preserving cumulative points.
- The score policy holds one entry per recognized interaction during an attempt and clears it when `beginLife()` runs. Fixed-step results and the reset soak below provide repeatability evidence. The test does not measure a late-cycle interactive frame rate, process memory trends, or leaks.
- The feature-freeze audit introduced no new production levels, dependencies, or asset copies into source control.

## Build and verification commands

Use UCRT64 on Windows. On macOS install the Homebrew dependencies in the README and run the same CMake commands with the native Apple Clang toolchain. Use a fresh build directory for each configuration.

```sh
cmake -S . -B build-qa-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DARCADE_WARNINGS=ON
cmake --build build-qa-debug --parallel 1
ctest --test-dir build-qa-debug --output-on-failure
cmake -S . -B build-qa-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DARCADE_WARNINGS=ON
cmake --build build-qa-release --parallel 1
ctest --test-dir build-qa-release --output-on-failure
```

From the Release directory, run `stage_lifecycle_tests --soak` and `audio_manager_tests --device`. Append `.exe` on Windows.

## Results

- **Windows UCRT64** with GCC 16.2, CMake 4.5.1, and Allegro 5.2.11. All 22 tests passed in Debug, and all 22 passed in Release. The final warning-enabled build logs contained zero compiler warning diagnostics. Both output trees matched all 28 source WAVs by SHA-256.
- **Lifecycle and audio**. The Release fixed-step soak completed 500 reset cycles in about 0.09 seconds, and the audio-device test passed from outside the executable directory. The soak measures the deterministic gameplay fixture, so interactive session length, memory trends, and audible quality remain unmeasured.
- **Native Windows**. The shipped game opened the main menu, ran the Night Shift opening and Ascent Record introduction, entered live Girder Climb, paused, returned to the menu, and opened the production Mixing Yard board in the Developer Demo with collision diagnostics. A separate launcher used production geometry with isolated placement and score-file fixtures. It awarded 2400 in eight pickups and 5000 for the clear, showed four lives, and entered Boltworks at L=01 with 7400. The retry fixture exhausted the lives and displayed Game Over at 7400. A fresh process showed zero run points and loaded 7400 as the record. Demo then recorded 600 test points from pickups independently of that record.
- **Sanitizers and macOS**. The full sanitizer configuration failed to link on this Windows toolchain because `libasan` and `libubsan` were unavailable. This run produced no sanitizer or leak result. Native macOS remains pending.

## Remaining verification and demonstration

1. On Windows and native macOS, open the same Git commit. Launch the production game, play a continuous campaign through the first rivet clear into L=02 and the first elevator visit, then lose the remaining lives. Watch score carry, bonus, the life display, the restart prompt, and loading the best score in a fresh process.
2. In production and Demo, pause or switch focus during play, resize the window, check the audio options and cue timing by ear, then quit during play and during a cinematic. Check keyboard and mouse menu selection and repeat Demo entry and exit.
3. For the course demonstration, `Application::update` and `completeBoard` coordinate the fixed-step loop and screen transitions. `LevelDefinition::load` applies the stage-owned layout. `StageGameplay::update` emits gameplay facts. `GameSession::consumeTick` and `advanceBoardClock` apply awards and timing. `HighScore::save` owns record persistence, and `AudioDirector::consume` maps the gameplay facts to cues.

The remaining teammate task is the native macOS verification of the shared commit. The suggested commit title is “Restore run scoring and verify final release.” A review summary can cover the restored scoring, board bonus, extra life, and record checkpoints, the link fix, the production-board regressions, and the Windows results and platform limits.

**Readiness** — Ready after remaining manual verification.
