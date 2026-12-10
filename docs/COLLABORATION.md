# Collaboration

## Ownership

| Developer | Files and decisions |
| --- | --- |
| Developer 1 | Gameplay code under `src/gameplay/` and `include/gameplay/`. Owns the player, character movement and collision response, enemies, barrel and hammer mechanics, character animation, visual effects, and gameplay sound. Owns character sprites and gameplay audio. |
| Developer 2 | Level and UI code under `src/levels/`, `include/levels/`, `src/ui/`, and `include/ui/`. Owns level geometry, level data, environmental features, menus, HUD, score, high scores, lives, bonus, progression, and screen flow. Place the scoring and lives modules in an agreed game-systems directory when there is code to add. |
| Both | Core integration, build configuration, public contracts, testing, reviews, documentation, and the final presentation. |

## Feature branches and pull requests

1. Switch to `main` and update it with `git pull --ff-only`.
2. Create a branch with `git switch -c <feature-branch>`. Start with `feature/player-movement` for Developer 1 and `feature/level-layout` for Developer 2 once Phase 0 is on `main`.
3. Implement the assigned feature. Keep commits focused and use [DESIGN.md](DESIGN.md) as the shared reference.
4. Build and test locally using the commands in the README. Review `git status` and `git diff` before committing.
5. Commit the relevant files and push with `git push -u origin <feature-branch>`. Open a pull request into `main` with what changed, how it was tested, and any interface decisions.
6. Have the other developer review the changes and test the branch on the other platform. Address review notes, record results and OS/architecture, and merge after validation.

## Interface changes and conflict avoidance

Developer 2 supplies production object placement, counts, and stage presets through `LevelGeometry`, `StageMarkers`, `BarrelCourse`, and `CombatCourse`. Developer 1 owns object functionality, physics, interactions, graphics, and animation. Keep production object definitions in the level module and lab placements in `MovementLabLayout.cpp`. Review changes to placement indices and event payloads jointly. [Level integration guide](LEVEL_INTEGRATION.md)

For Phase 4 integration, Developer 2 supplies the production provider and renderer, the 25m completion region and traversal constraints, and the scoring, lives, and progression consumers. Both developers review the `StageGameplay` calls in the application coordinator and test the first production route on Windows and macOS. The lab route stays available for isolating gameplay defects.

For Phase 5A, Developer 2 authors `ConveyorCourse` placement, phases, routes, spawn limits, and character bounds alongside the existing geometry and combat options. Developer 1 owns belt response, retractable ladder collision, hazard interactions, the associated events, and component artwork. `ConveyorLabLayout.cpp` isolates the developer test layout. Review the `StageGameplay::reset` addition, the live geometry accessor, oil and fireball policy, and the gameplay event changes together. [Conveyor configuration example](LEVEL_INTEGRATION.md#conveyor-configuration)

For Phase 5B, Developer 2 authors `ElevatorCourse` shafts, travel bounds and endpoints, spring origins and routes, and lethal regions. Use the shared stage records for fireball, collectible, rescue, and goal placement. Developer 1 owns the moving-platform physics, spring trajectories and hitboxes, event generation, and reusable sprites. Both developers should review the new optional reset argument, stable elevator IDs, lifecycles, and event consumers before wiring production data. The F7 fixture lives in `ElevatorLabLayout.cpp`. [Elevator configuration example](LEVEL_INTEGRATION.md#elevator-configuration)

For Phase 5C, Developer 2 splits the authored girders into stable platform sections, assigns the rivets and Firefox routes, and chooses the defeat and reunion anchors. Developer 1 owns traversal, gap collision, enemy behavior, and reusable presentation. The coordinator consumes `RequiredRivetsCleared`, starts the defeat cue, and decides where to go after `CharacterSequenceCompleted`. `RivetLabLayout.cpp` contains the F8 test fixture. [Rivet configuration example](LEVEL_INTEGRATION.md#rivet-configuration)

For Phase 6A, the production renderer can keep calling `drawStageCombat` or use its separate object and foreground draws around the player. If a level configures a lethal oil flame, pass its region to `drawOilDrum` so the art follows the same boundary. The developer sprite preview uses F9. Stage composition and placement remain with Developer 2. [Visual design and origins](VISUAL_DESIGN.md)

For Phase 6B, Developer 2 can connect screen entry, stage selection, the bonus-warning flag, pause, focus and settings controls to the audio manager and director. Use the existing gameplay event batch, with one submission after each simulation update and sequence decision. Review the two new presentation facts and the optional `specialRelease` field if the production coordinator uses exhaustive event switches. Developer 1 owns the cues, mixer, synthesis generator and asset set. [Audio integration example](AUDIO.md#production-handoff)

Keep level geometry in the level module and consume it through the agreed read-only interface. Avoid parallel edits to `Application`, shared headers, and CMake source lists by coordinating those changes before starting. Agree on the affected API, its owner, and who will migrate callers. Update the contract and its callers in the same PR, or agree on the order of two small PRs when both owners are involved.

Keep generated builds, local editor config, libraries, and executables out of commits. For build changes and shared-interface changes, both developers should configure and build with Ninja on their respective platforms and exercise affected behavior. On a fresh checkout, check launch, render, resize, keyboard input, and both clean exits using the README checklist.
