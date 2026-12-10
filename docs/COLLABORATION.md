# Collaboration

## Ownership

| Developer | Files and decisions |
| --- | --- |
| Developer 1 | Owns gameplay mechanics, physics, character graphics and animation, gameplay audio, and character-based completion and reusable transition presentation. Owns the production elevator and future rivet board layouts, placement, stage policies, and environment art. Owns the future opening cinematic. |
| Developer 2 | Owns production barrel and conveyor board design, placements and environments. Owns the menu, HUD, scoring, high scores, lives, bonus countdown, difficulty and stage progression, and overall game-state coordination. |
| Both | Integrate stage transition presentation with the coordinator. Review shared level registration, public contracts, build changes, and cross-platform tests together. |

## Feature branches and pull requests

1. Switch to `main` and update it with `git pull --ff-only`.
2. Create a branch with `git switch -c <feature-branch>`. Start with `feature/player-movement` for Developer 1 and `feature/level-layout` for Developer 2 once Phase 0 is on `main`.
3. Implement the assigned feature. Keep commits focused and use [DESIGN.md](DESIGN.md) as the shared reference.
4. Build and test locally using the commands in the README. Review `git status` and `git diff` before committing.
5. Commit the relevant files and push with `git push -u origin <feature-branch>`. Open a pull request into `main` with what changed, how it was tested, and any interface decisions.
6. Have the other developer review the changes and test the branch on the other platform. Address review notes, record results and OS/architecture, and merge after validation.

## Interface changes and conflict avoidance

Each stage owner supplies production placements, counts, and policies through `LevelDefinition` and its geometry, marker, and course records. Developer 1 owns object functionality. Keep production data in `src/levels/` and fixtures in their lab layout files. Review placement indices and event payloads jointly. [Level integration guide](LEVEL_INTEGRATION.md)

For Phase 4 integration, Developer 2 supplies the production provider and renderer, the 25m completion region and traversal constraints, and the scoring, lives, and progression consumers. Both developers review the `StageGameplay` calls in the application coordinator and test the first production route on Windows and macOS. The lab route stays available for isolating gameplay defects.

For Phase 5A, Developer 2 authors `ConveyorCourse` placement, phases, routes, spawn limits, and character bounds alongside the existing geometry and combat options. Developer 1 owns belt response, retractable ladder collision, hazard interactions, the associated events, and component artwork. `ConveyorLabLayout.cpp` isolates the developer test layout. Review the `StageGameplay::reset` addition, the live geometry accessor, oil and fireball policy, and the gameplay event changes together. [Conveyor configuration example](LEVEL_INTEGRATION.md#conveyor-configuration)

For Phase 7D-A, Developer 1 authors Hoist Yard in `src/levels/ElevatorBoard.cpp`. Its `LevelDefinition` selects the environment palette and supplies all positions, courses, music, and the goal cue. The F7 fixture remains in `ElevatorLabLayout.cpp`. Developer 2 owns when the production registry entry is selected. Review the temporary New Game order and the event handoff together. [Production elevator board](ELEVATOR_BOARD.md)

For Phase 7D-B, Developer 1 owns the Boltworks production geometry, Firefox presets and artwork and is authorized to add ladder routes to Girder Climb. The original Girder Climb surfaces and placements remain under Developer 2. Developer 1 owns Demo tooling and shared movement work. Demo F8 selects production Boltworks and the Rivet Lab remains separately selectable. The coordinator consumes `RequiredRivetsCleared`, starts the existing defeat cue, and decides where to go after `CharacterSequenceCompleted`. [Board configurations](RIVET_BOARD.md) · [Developer Demo](DEVELOPER_DEMO.md)

For Phase 7D-C, Developer 1 owns sequence art, timing and Demo previews. Review the coordinator change in `src/ui/GameSession.cpp` and screen handoffs in `src/core/Application.cpp` with Developer 2. The production conveyor provider, campaign difficulty policy and completion bonus belong to Developer 2. The Girder Climb change attaches cinematic anchors to the existing top deck. [Cinematic handoff](CINEMATICS.md)

Phase 7D-C.1 moves the Mixing Yard production layout and conveyor presentation to Developer 1 for joint review. Developer 2 retains campaign policy, scoring, lives, HUD, high scores and bonus. The fetched teammate branches carried no conveyor layout to recover. The new provider uses the shared course and existing campaign identifiers. [Mixing Yard handoff](CONVEYOR_BOARD.md)

For Phase 7D-C.2, the student brief authorizes coordinated changes to the existing run owner and HUD. Developer 1 owns the jump adjustment. Review the bonus policy, lives and award tables in `GameSession`, checkpoint saves in `Application` and the scoreboard in `ArcadeUI` jointly with Developer 2. Review future cadence changes against the board-bonus inputs before modifying hazard defaults. [Run integration and measurements](RUN_SCORING.md)

The production renderer can call `drawStageCombat` or use its separate object and foreground draws around the player. If a level configures a lethal oil flame, pass its region to `drawOilDrum` so the art follows the same boundary. The developer sprite preview uses F9. [Visual design and origins](VISUAL_DESIGN.md)

For Phase 6B, Developer 2 can connect screen entry, stage selection, the bonus-warning flag, pause, focus and settings controls to the audio manager and director. Use the existing gameplay event batch, with one submission after each simulation update and sequence decision. Review the two new presentation facts and the optional `specialRelease` field if the production coordinator uses exhaustive event switches. Developer 1 owns the cues, mixer, synthesis generator and asset set. [Audio integration example](AUDIO.md#production-handoff)

Keep level geometry in the level module and consume it through the agreed read-only interface. Avoid parallel edits to `Application`, shared headers, and CMake source lists by coordinating those changes before starting. Agree on the affected API, its owner, and who will migrate callers. Update the contract and its callers in the same PR, or agree on the order of two small PRs when both owners are involved.

Keep generated builds, local editor config, libraries, and executables out of commits. For build changes and shared-interface changes, both developers should configure and build with Ninja on their respective platforms and exercise affected behavior. On a fresh checkout, check launch, render, resize, keyboard input, and both clean exits using the README checklist.
