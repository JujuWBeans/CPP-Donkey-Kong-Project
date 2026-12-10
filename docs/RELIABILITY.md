# Phase 7B reliability review

## Baseline and priorities

`feature/final-stability` began at `23667e1`, the integration merge. The implementation at that commit still exposes four development labs and a production-unavailable startup diagnostic. The existing Windows build passed all 11 CTest suites without compiler diagnostics under its original flags. The tracked historical patch with a trailing double quote appeared as a deleted path and a Windows-mapped alias whose bytes matched the Git blob.

| Priority | Finding and baseline evidence | Action |
| --- | --- | --- |
| Critical | `RivetStage::sync` copies all incoming platforms into a previously sized live vector. `ElevatorStage::advance` copies its saved count from a possibly shorter caller vector. Broken stage-loader assumptions can produce out-of-bounds access. | Fail before copying when required topology changes without reset. Exercise both shorter and longer geometry in a regression. |
| High | Windows cannot represent a tracked patch filename ending in a literal quote. | Preserve the exact historical patch under a portable name and verify equivalent isolated source builds. |
| High | Each oil drum retained every blue barrel ID it ever saw. | Deduplicate the current event batch. The barrel producer retires consumed barrels and the coordinator only sends newly emitted events to oil. |
| High | After a long main-thread stall, the app can replay all queued timer events, potentially starving rendering and bunching gameplay/audio. | Bound old timer catch-up, retain input/window events, and keep the fixed 60 Hz timestep. |
| Medium | Optional audio can retain partially initialized handles until application shutdown. | Release the subset immediately when setup fails, with the same destruction order as normal exit. |
| Medium | The original build had no explicit project warning or sanitizer configurations. | Add opt-in diagnostics and validate support before relying on a sanitizer run. |
| Critical, production | Title, production configurations and coordinator remain unavailable. | Preserve ownership and follow the production issue register. [Integration report](INTEGRATION.md) |

## Ownership and fixed-step behavior

- `Application::run` owns the display, canvas, timer and event queue through scoped pointers and Allegro deleters. The queue is destroyed before its timer and display sources. They all go out of scope before the Allegro system. Keyboard key codes are checked before indexing the held-key array.
- `AudioManager::Impl` owns one voice, one mixer, the WAV samples, one music instance, and a bounded effect pool. Instance destruction runs before samples and the mixer. An initialization failure releases the partial owner immediately and retains silent control state. Normal play loads samples at startup.
- The collision routines borrow platform references for individual calls. Stable IDs communicate between systems across ticks. `ElevatorStage::advance` and `RivetStage::sync` guard their live geometry copies. `StageGameplay::update` rejects changes to authored platform or ladder counts before a retained index can be used. Changing the topology requires a stage reset.
- `StageGameplay::update` ignores nonpositive and nonfinite time steps. The application keeps 60 Hz updates separate from rendering and skips timer work older than its most recent eight ticks. Input and display events keep their queue order. Pause and focus loss continue to gate active simulation.
- Barrels, fires, tubs, and springs use configured caps and erase retired entries. The event buffer is cleared at each tick. Oil keeps only current-batch identities and the capacity-limited pending fireball requests. The combat regression exercises 4,096 arrival batches with duplicates.
- Sprites are compiled pixel art rendered into a reusable 224 × 256 canvas. CMake copies the 28 WAVs, Allegro resolves their executable-relative resource directory, and no gameplay tick loads files. The audio asset license remains with the WAVs.

## Windows archive and source hygiene

`git checkout-index` against the baseline failed with `Invalid argument` on the literal quote in the patch path. The portable archive preserves blob `8643e7cda5b70fce07ed1d38b1ac21b5afb46530`. The unrelated tracked command-output files `tatus` and `witch main` were identified and left in place. Build trees were kept outside the equivalent source snapshot. The original Windows build was preserved.

## Code review

Start with the closure order in `Application::run` and the member declaration order in `AudioManager::Impl`. Explain how custom deleters give RAII to C handles and how the partial-initialization path retains the same ownership rules. Then follow `StageGameplay::update` through fixed-step guards, platform IDs, geometry copies and the per-tick event batch. `OilDrum::acceptBlue` is a short example of using a producer's lifetime guarantee to bound memory. The coordinator still owns downstream score/life decisions and stage data, so the teammate handoff is the same entry point for both types of integration.

## Build and diagnostic procedure

The isolated source snapshot contains the working source, headers, tests, CMake, assets and documentation. Debug and Release each use a separate Ninja output tree. This validates the build inputs independently of the existing development build. A real clone of the committed rename remains a separate follow-up.

The flags `-Wall -Wextra -Wpedantic` initially reported omitted aggregate members. Optional vectors and optionals now spell out their existing empty defaults. GCC Release also reported a possible uninitialized vector through the disengaged optional's assignment path. `RivetStage::reset` now constructs that live copy explicitly with `emplace`.

The full sanitizer configuration attempted to link `-lasan` and `-lubsan`. Both libraries were absent in this UCRT64 installation. GCC's trap-only undefined-behavior checks are available through `-DCMAKE_CXX_FLAGS="-fsanitize=undefined -fsanitize-undefined-trap-on-error"`. This mode traps instrumented undefined behavior and provides no AddressSanitizer heap checks or leak detection.

On macOS, install Homebrew Allegro, CMake, Ninja and pkgconf, then run the README's clean Debug and Release commands at the same commit. Run CTest and the optional device test and open `./build-release/arcade_foundation --lab`. Exercise resize, focus, close during death and victory, and verify portable assets from a different working directory. Native macOS remains pending. Production validation remains blocked on the issue register.

## Measurements

The Windows test machine reported a Ryzen 7 8840HS and Windows build 26300. The toolchain was UCRT64 GCC 16.2.0, CMake 4.5.1, Ninja 1.13.2 and Allegro 5.2.11.

The 500-cycle headless soak executes 596,500 scheduled ticks, including paused, dead and presentation ticks. Each cycle checks repeated stage loads, hazard limits, hammer/death behavior, callbacks through the recording audio output, and the rivet ending. The baseline unoptimized runtime took 0.745 s. The verified Debug run took 0.749 s and Release took 0.101 s. Build optimization differs across these runs, so the figures do not establish a source-level speedup. Rendering and individual tick latency were outside this timing sample.

One native Release run observed five live fireballs and four live barrels. Private memory sampled between 121.0 and 122.4 MiB, working set stayed at about 130 MiB, and the Windows handle count was 1,405–1,406 across 18 rounds of three lab switches plus reset. This is a short process sample. A longer graphical memory or leak analysis would require additional instrumentation.

## Windows validation results

Fresh isolated Debug and Release outputs each built and passed all 11 CTest suites. After the optional-construction and aggregate-default fixes, the final warning-enabled passes reported zero warnings. The trap-only configuration also passed all 11 suites and the 500-cycle soak in 1.282 s. Full ASan and UBSan runtime coverage and leak instrumentation are unavailable on this toolchain.

The native scripted lab run exercised accepted jumps and ladder traversal, focus loss and reactivation through Windows activation events, resizing, pause and resume, explicit hazard population, repeated switching, and closing during active play, death and victory. The device check loaded all cue assets from an alternate working directory. All 28 staged WAV hashes matched the sources. No forced OS-stall trace or subjective listening was performed.

The developer labs are ready for local review. Submission readiness remains blocked on production stage data, the coordinator and native macOS verification. [Open integration issues](KNOWN_ISSUES.md)
