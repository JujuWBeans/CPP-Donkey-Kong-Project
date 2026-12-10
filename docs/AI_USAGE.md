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

Phase 0 used geometric placeholders to exercise the runtime. Its proposed geometry conventions were first exercised by gameplay code in Phase 1. Native macOS testing is pending and should be recorded by the teammate after a local build and smoke test.

## Phase 1

The student-provided request was **CSE 3150 — Original Donkey Kong Arcade Recreation, Phase 1: Mario Movement, Physics, Collision and Character Rendering**. It asked Codex to preserve the Phase 0 loop, build walking and arcade-style jumping, implement slopes and ladders against shared geometry, add an isolated test scene and original placeholder animation, and leave all Git submission steps to the students.

- Codex implemented geometry in `include/levels/LevelGeometry.hpp` and controller, lab, and sprite code in `include/gameplay/` and `src/gameplay/`.
- Codex updated `CMakeLists.txt`, the Phase 0 `Application` code, the README, and the design walkthrough. It added deterministic tests in `tests/PlayerTests.cpp`.
- Codex consulted the [Allegro event manual](https://liballeg.org/a5docs/trunk/events.html) for key events. The movement tuning is an approximation designed for this lab, and the character graphics are an original temporary palette sprite drawn in code.
- The Windows UCRT64 build and CTest suite passed. A separate Win32 smoke harness sampled sprite pixels and posted keyboard, deactivation, and close events. It checked input, the floor ladder, F3, reset, resizing, and both exit paths. Native macOS execution, a physical keyboard focus handoff, and production-level integration remain pending.

## Phase 1B

The Phase 1B prompt asked for a targeted visual and movement validation pass and supplied an arcade reference image. Codex used the reference for visual direction and drew an original lamp-cap character directly in `PlayerSprite.cpp`. The attachment supplied no sprite or level data for the build.

Codex updated the walking, jumping, falling, and climbing poses, fixed early climb animation during slope alignment, color-coded the F3 guides, and added deterministic checks for fall-speed capping, ladder seams, and climbing reset. The Windows UCRT64 build and CTest suite passed. The Windows smoke check used posted keys, window title telemetry, and pixel samples for the sprite, scaling, and F3 guides, and confirmed R reset and Escape. Native macOS and production-level testing remain pending.

## Phase 2

The student-provided brief asked for a stationary animated gorilla, timed barrel releases, slope and ladder routing, player hits and jump-over events, and an isolated test environment. The supplied image provided visual direction. Codex drew original code-native gorilla and barrel sprites for the lab.

Codex extracted the existing surface-following and landing queries for reuse, implemented the thrower, barrel, and hazard event modules, extended the coordinator and lab diagnostics, and added `BarrelTests.cpp`. It updated the README and design contracts for integration and tuning.

The original Windows movement suite passed before and after the change. The new deterministic hazard suite passed. A Windows smoke harness sampled idle, held, and released sprites, checked pose telemetry and concurrent barrels, observed a hit and reset, and checked hazard toggling, movement with hazards off, resizing, Escape, and window close. Clearance events were verified in deterministic tests. Native macOS and production-stage integration remain pending.

## Phase 2B

The student prompt requested later U.S. arcade-inspired barrel steering, predictable routes, an opening blue throw, special releases, deterministic tests, and collaboration notes. Codex consulted [Hodges’ routine analysis as reproduced in the Arcade Museum forum](https://forums.arcade-museum.com/threads/are-the-barrels-in-donkey-kong-programmed-to-try-and-kill-you.521894/page-2), [Atari Compendium](https://www.ataricompendium.com/game_library/easter_eggs/arcade/arcadedonkeykong.html), [StrategyWiki](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough), [Arcade-History](https://www.arcade-history.com/game/666/donkey-kong), and the [Free80sArcade reference page](https://www.free80sarcade.com/donkeykong.php). The original Hodges page was unavailable during this pass. The implementation uses independently written C++ and original sprite palette changes.

Codex added contextual steering, release patterns and barrel variants, oil arrival events, route overrides, and lab diagnostics. It extended the geometry contract with defaulted ladder flags and added deterministic tests. Both Windows suites passed. A statistical test ran 50,000 trials per input case and difficulty. A Windows graphical harness verified the blue opener and rendered palette, ignition, manual release controls, committed descent, reset, and Escape. Native macOS and production-level integration remain pending.

## Phase 3

The student prompt requested an arcade-inspired oil drum, capped fireball spawning, contextual fireball movement, a temporary automatic hammer, and a death sequence that hands off to the coordinator. Codex read the supplied arcade references and consulted the [period Joystik guide](https://vgpavilion.com/mags/1982/12/joystik/donkey-kong/), [arcade gameplay guide](https://strategywiki.org/wiki/Donkey_Kong/Gameplay), [Ramp Stage walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough), [fireball reference](https://www.mariowiki.com/Fireball_(Donkey_Kong)), and [annotated arcade listing](https://computerarcheology.com/Arcade/DonkeyKong/Code.html) for death animation behavior. The artwork and C++ were created for the lab. The tuning approximations are recorded in DESIGN.md.

Codex implemented and tested `OilDrum`, `Fireball`, `Hammer`, `StageCombat`, shared hitbox sweeps, and the combat artwork. The Windows baseline and final CTest suites passed. The graphical smoke harness used posted Windows key events, pixel sampling, and telemetry to check ignition, an emerging fireball, both hammer poses, death, and lab reset. Native macOS and production-stage testing remain pending.

## Phase 3B

The student requested an audit of object ownership, production placement contracts, and the purpose of the upper-right broken ladder. Codex traced that ladder to the Phase 2B barrel-steering change and preserved the fixture. Codex separated the lab layout from drawing, implemented stage-authored placement collections and optional oil-to-fireball links, added placement indices to relevant events, and documented team integration. Windows baseline and final regression suites covered absent and multiple objects, independent drum ignition, shared capacity, and the actual lab ladder. Pauline and future collectible and hazard records are placement metadata.

## Phase 4

The student brief requested production integration where teammate code was available, plus a rescue actor, collectible pickups, goal facts, and character sequences. Codex inspected the local history and the configured remote branch list. Neither supplied a production stage or the scoring, UI, and lives coordinator. Codex used the supplied screenshots as presentation context and consulted the [arcade gameplay guide](https://strategywiki.org/wiki/Donkey_Kong/Gameplay), [Ramp Stage walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough), and [annotated arcade listing](https://computerarcheology.com/Arcade/DonkeyKong/Code.html) for collectibles, completion, and restart behavior.

Codex implemented original character and pickup artwork, `StageObjectives`, and the `StageGameplay` integration API. It extended placement and event contracts, added the lab goal and developer preview, and wrote integration tests and the teammate handoff. The Windows build and all four CTest suites passed. The Windows smoke harness used posted keyboard input, pixel samples, and telemetry to check a pickup, pause, both ladder dismounts, goal entry, departure, reset, and final-rescue preview. Native macOS and production gameplay remain pending.

## Phase 5A

The student-provided brief asked for configurable conveyors, cement-tub routing and interactions, retractable ladders, upper-belt character behavior, stage-specific oil and fireballs, an isolated lab, and regression coverage. It asked for source-based arcade comparisons, a teammate configuration example, and a branch left ready for student review.

Codex inspected the Windows branch, GitHub branch refs, existing gameplay classes, the teammate's platform renderer, and the four baseline CTest suites. It researched belt updates and carry, ladder hanging, tub behavior, Kong's harmless contact and chest beat, oil and fireballs, and the 512-frame hammer timer. The [annotated board update](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#update50mConveyorObjects), [annotated hammer update](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#updateActiveHammer), [50m description](https://www.mariowiki.com/50m), [cement tub description](https://www.mariowiki.com/Cement_tub), [NinDB guide](https://nindb.net/guides/old/donkey-kong/index.html), and [Arcade-History guide](https://www.arcade-history.com/game/666) informed the behavior. Codex attempted the requested [StrategyWiki walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough), which was inaccessible during this pass.

Codex wrote the C++ implementation, original tub and device visuals, the conveyor-lab fixture, deterministic tests, and the integration documentation. It reused existing character poses and shared geometry, collision, hammer, death, and event systems. The Windows MSYS2 UCRT64 build and five CTest suites passed. A Win32 smoke harness checked the animated belt pixels at 672 × 768, stage switching, F3 telemetry, jumping, arrival on the fixed belt via the complete ladder, reversal and retraction telemetry, pause, reset, and Escape. Native macOS and play on a production conveyor layout remain unverified. This entry records the student prompt and the work Codex performed.

## Phase 5B

The student-provided brief requested continuously moving elevators, stable rider contacts, spring routes based on repeating arcade patterns, seeded variation, stage-controlled difficulty and placement, an isolated lab, and deterministic regressions. The student also requested publishing the completed Phase 5A changes for review and creating `feature/elevator-mechanics` for the new work.

Codex inspected the previous gameplay and the teammate's existing platform renderer, checked the repository branches, and ran the five baseline suites. Codex consulted the [75m stage reference](https://www.mariowiki.com/75m), [arcade lift and spring listing](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#advanceSpring), [arcade RAM notes](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html), and [Arcade-History's indexed guide](https://www.arcade-history.com/game/666). The StrategyWiki walkthrough was inaccessible in this pass. Codex implemented an independent bounce equation and authored timing presets from the documented principles. No original code, sprite tables, or audio entered the build.

Codex wrote the elevator runtime, the moving-surface collision and riding changes, the spring hazard, the original pixel artwork, the F7 fixture, automated tests, and integration documentation. The Windows MSYS2 UCRT64 build and all six CTest suites passed. The test suite exercises the actual fixture's opening jump onto the moving elevator. Graphical play, native macOS, and a production elevator layout were outside this validation run. Phase 5B changes were left local and uncommitted.

## Phase 5C

The student-provided brief requested edge-triggered rivet removal, real collision gaps, opposite-side Firefox spawning and replacements, hammer and scoring events, and a configurable collapse, defeat, and reunion sequence. It requested deterministic tests and documentation while reserving the production layout and progression for the teammate.

Codex inspected the working branch, GitHub branches, the existing level and combat interfaces, the teammate's renderer, and the six baseline test suites. It used the [arcade code annotations](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#collectEdgeRivet), [arcade RAM notes](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html), [100m reference](https://www.mariowiki.com/100m), [StrategyWiki walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough), [Arcade-History guide](https://www.arcade-history.com/game/666), and [GameFAQs rivet-stage guide](https://gamefaqs.gamespot.com/arcade/584001-donkey-kong/faqs/74551/rivet-stage). The C++ and new pixel artwork are original. The documented approximations include same-route jump confirmation, Fox AI and replacement pacing, vertical falling instead of the reported trapped-Firefox behavior, and victory animation timing.

Codex implemented the rivet runtime, live platform flags, the Firefox variant and scheduler, the configurable defeat cue, F8/F3 lab controls, deterministic tests, and teammate documentation. The Windows UCRT64 build and all seven CTest suites passed, and the C++ configuration example compiled. A temporary Win32 smoke harness sampled the intact and removed rivet pixels and exercised both rivets, the ladder, opposite-side spawn telemetry, the defeat and reunion timeline, pause, reset, and Escape. The harness and game processes were closed. Native macOS execution and integration with a production rivet layout remain unverified.

## Phase 6A

The student-provided brief and screenshots requested an arcade visual audit, original pixel art and animation polish across all existing stages, collision alignment, a developer preview, and regression tests. Codex compared the existing visual code and captures with the supplied references, the [Arcade Archives listing](https://www.arcadearchives.com/en/title/aca-059/), the [1981 arcade screenshots](https://www.mobygames.com/game/574/donkey-kong/screenshots/arcade/651779/), and the [annotated hammer updater](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#updateActiveHammer) and [RAM notes](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html).

Codex wrote and revised original text-grid frames, palette choices, effects, the shared pixel renderer, the developer preview, and the related documentation. No reference image, ROM data, external bitmap, or original arcade code entered the project. Codex adjusted the default hammer swing to eight fixed updates per pose based on the annotated timer, retained the 512-update duration, and added a frame-by-frame regression for both. Existing collision dimensions and stage placement remained in their gameplay and level systems.

All seven CTest suites passed on Windows UCRT64 before and after the changes. A temporary Win32 harness captured the before and after movement lab, both hammer phases in telemetry, death completion, the conveyor reversal and ladder retraction, elevator and spring activity, the rivet gap and defeat sequence, and the sprite preview at three window sizes. Codex inspected the captures. The task-owned game processes exited and the temporary harness was removed. Native macOS and production-stage play were outside this verification.

## Phase 6B

The student-provided brief requested original arcade-inspired synthesis, audio for confirmed movement and gameplay events, per-stage and hammer music, a configurable playback and pause layer, a teammate handoff, provenance and regression validation. Codex inspected Phase 6A and the existing Allegro startup, runtime and event contracts, then ran the seven baseline suites. Codex consulted the [annotated arcade listing](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html), the [arcade recording catalog](https://www.classicgaming.cc/classics/donkey-kong/sounds), [MAME's hardware notes](https://github.com/mamedev/mame/blob/master/src/mame/nintendo/dkong_a.cpp), [Braze hardware notes](https://www.brasington.org/arcade/tech/dkj/) and [Allegro's audio API reference](https://liballeg.org/a5docs/trunk/audio.html).

Codex wrote the C++ mixer, routing, lab controls, two test suites, deterministic synthesis generator and documentation. The generator wrote original short phrases and effects. The licensed WAVs contain only newly synthesized data, and rerunning the generator reproduced all WAV hashes. The Windows UCRT64 build and all nine CTest suites passed. Native Windows checks measured nonzero mixer data and verified pause, gain, priority and one-shot behavior. A live lab run exercised jumping, ignition, hammer pickup, pause and expiry, rescue preview, death and reset, stage and sprite preview transitions, volume and mute keys, and clean exit. A temporary asset copy with a missing effect and track verified continued playback setup. Subjective listening and native macOS remain unverified. [Audio design and provenance](AUDIO.md)

## Phase 6C

The student-provided brief requested a later-US arcade audit, fixed-step measurements, targeted fixes with deterministic regressions, and a separate production handoff. Codex audited the four gameplay labs and the level contracts, ran the nine baseline tests, and consulted the [annotated arcade listing](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html), [RAM notes](https://www.computerarcheology.com/Arcade/DonkeyKong/RAMUse.html), [MAME arcade driver](https://github.com/mamedev/mame/blob/master/src/mame/nintendo/dkong.cpp), and [arcade revision notes](https://www.ataricompendium.com/game_library/easter_eggs/arcade/arcadedonkeykong.html).

Codex wrote the audit, handoff, corrections and regression assertions. The changes address the barrel steering mask, permanent broken ladders, spring impact boundaries, airborne hammer activation and stale clearance credit. Codex measured the executable behavior with fixed-step fixtures. It verified all nine CTest suites on Windows UCRT64, the audio device smoke test, and native scripted play across the labs, including 25m departure, lift riding and death, and the rivet reunion. The native runs used lab geometry. Native macOS and subjective listening remain unverified. [Audit and evidence](ARCADE_ACCURACY.md)

## Phase 7A

The student-provided brief asked for production integration where teammate code was available, explicit lab access, configuration checks, repeatable lifecycle validation, and a shared issue register. Codex compared the checkout with GitHub main, the published branch inventory and open pull requests, identified the production dependencies, and ran the nine baseline suites. Codex consulted the [arcade board progression](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#advanceToNextBoard) and [bonus expiry sequence](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#dispatchBonusExpiredStep) while documenting coordinator expectations.

Codex wrote the launch and input-reset changes, configuration preflight, repeated lifecycle and elevator-route assertions, and the integration documents. The Windows UCRT64 build passed all eleven suites. Native scripted play completed the 25m, 50m and 100m lab sequences and verified 75m riding, death and reset. A separate deterministic test completed the 75m lab with live hazards. The audio device and copied-asset checks passed. No production play or native macOS run was possible in this checkout. [Integration report](INTEGRATION.md)

## Phase 7B

The student-provided brief requested a feature-freeze reliability review, clean Debug and Release builds, compiler and sanitizer checks, and repeated lifecycle validation. Codex inspected the merged baseline, reproduced the Windows path failure with an isolated index extraction, and preserved the historical patch by matching its Git blob hash.

Codex added geometry and timing guards, bounded the blue-barrel deduplication history, tightened partial audio cleanup, added opt-in build diagnostics and wrote focused tests. Codex compared Windows build modes, tested GCC's trap-only undefined-behavior instrumentation after the full runtime link failed, exercised Windows window and lifecycle paths, and recorded limitations and production dependencies. Codex used Allegro's [timer API reference](https://liballeg.org/a5docs/trunk/timer.html) and [Windows activation handling](https://raw.githubusercontent.com/liballeg/allegro5/5.2.11.0/src/win/wwindow.c) to check the event behavior. [Reliability report](RELIABILITY.md)

## Phase 7D-A

The student briefs requested a playable production elevator board, research on later-US arcade behavior and timing, a scoped production handoff, and quantitative validation. Codex inspected the updated New Game provider and coordinator, compared the board roles and measured rates against the [annotated arcade listing](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#service75mBoard), [RAM notes](https://www.computerarcheology.com/Arcade/DonkeyKong/RAMUse.html), and [arcade elevator guide](https://www.mariowiki.com/75m).

Codex authored the original Hoist Yard geometry and code-drawn scenery, registered it through the existing board provider, and wrote the production route and timing tests. The baseline passed 14 Windows UCRT64 CTest suites and the updated build passed 15. Native Windows scenarios used the regular executable for Girder Climb and temporary launchers with the same application and production Hoist Yard provider for a pit retry and a fixed-tick input replay to Level Clear. The graphical replay led to widening the center ladder and changing the departure path to clear the HUD. [Board design and validation](ELEVATOR_BOARD.md)

## Phase 7D-B

The student brief requested a production eight-rivet level, additions to the existing barrel ladder network, measured arcade timing, and a developer mode for testing the same production definitions and the legacy fixtures. Codex inspected the clean `feature/production-rivet-stage` baseline, ran all 15 baseline Windows suites, and checked the [annotated walking step](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#beginWalkStep), [barrel scheduler](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#scheduleBarrelRelease), [arcade RAM notes](https://www.computerarcheology.com/Arcade/DonkeyKong/RAMUse.html), and [rivet-board description](https://www.mariowiki.com/100m).

Codex authored the original Boltworks geometry and visual palette, added production ladder routes and the oil-to-fireball link, implemented arcade-rate ground cycles and occupied barrel reservations, and wired developer panels and commands through the existing application. Codex added reproducible barrel pressure measurements and tests for stage traversal, spawn validation, automatic scheduling and cleanup. The updated Windows UCRT64 build passed all 17 CTest suites. The native checks used the regular build for the Demo selectors and controls and a temporary input replay for the full Boltworks clear. The replay informed the position of the final heart and reunion below the lives display. [Stage and integration notes](RIVET_BOARD.md) · [Developer controls](DEVELOPER_DEMO.md)

## Synchronization audit

The student brief requested a Git and regression audit after parallel development. Codex inspected local history and the historical combined diff, verified live GitHub refs and PR #20, and reproduced the application compile failure. Codex restored the active stage loader and Demo isolation, combined the production ladder routes, and reinstated the documented walking and gravity defaults. The teammate's accepted score awards, popups and their tests were preserved. Codex combined both ladder regression suites, checked stable board identities and repeated provider loading, and measured the revised ladder network with the existing seeded pressure harness. [Audit evidence and validation](SYNCHRONIZATION_AUDIT.md)

Codex ran fresh Windows Debug and Release builds, the 18-suite CTest regression in each configuration, the audio-device smoke test, and a hash comparison of the 28 staged WAVs. Native checks exercised the regular executable for startup, score display, Demo switching and isolation, death, Game Over and restart. Temporary tick-driven native replays completed the production elevator and rivet boards.

## Phase 7D-C

The student brief specified fixed-step presentations, New Game and retry integration, board-specific completion, US-order compatibility and Demo testing. Codex inspected the merged baseline, researched the arcade routing and height data, authored the project's Night Shift and Ascent Record, wired progression through the existing coordinator, and added shared cinematic previews and focused regression tests. The baseline passed 18 Windows UCRT64 suites. The updated build passed all 19. Codex checked the Windows opening, height screen, retries, all nine Demo previews, manual spawning and sprite preview. Codex checked the final climbing pose with the offscreen game renderer. [Implementation and references](CINEMATICS.md)

## Phase 7D-C.1

The student brief requested an audit of the teammate branches, a production conveyor only if needed, and complete production, Demo and cinematic integration. Codex fetched the accessible refs, found the reusable lab and no production provider, checked the arcade reference, authored Mixing Yard, and registered it through the existing board identity. Codex wrote the original stage art and added deterministic route, event and campaign checks. All 19 baseline suites and all 20 updated suites passed on Windows UCRT64. Codex also exercised the Windows Demo board and its preview, manual spawns, movement-only belt carry, the real goal via a developer positioning fixture, a switch to Hoist Yard and New Game startup. [Board handoff and validation](CONVEYOR_BOARD.md)

## Final QA and GitHub synchronization

The student requested a feature-freeze QA pass and matching versions on the local computer and GitHub. The brief asked for an audit before changes, clean Debug and Release builds, regression tests, a reset soak, honest platform limits, and a written handoff. Codex compared the working tree with the fetched collaboration merge, reproduced the build failures, restored the run scoring and bonus event path, and added the existing record store to the executable’s linked library. Codex updated the two production-board score regressions and recorded the validation and outstanding manual checks. The final report distinguishes the deterministic fixtures from native gameplay observations. [Final quality assurance](FINAL_QA.md)

## Student contribution log

Each student can record dated entries describing their own design decisions, code or documentation contributions, review findings, and tests they actually ran. Include files or commit IDs when available.
