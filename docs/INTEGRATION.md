# Phase 7A production integration

## Synchronization audit

PR #20 combined production Boltworks and expanded Demo with the teammate's alternate ladders and score popups. The audit restores a single active stage-loading path, retains accepted score popups in New Game, and verifies the shared physics and ladder registration. [Current synchronization report](SYNCHRONIZATION_AUDIT.md)

## Phase 7D-B update

The linear New Game order is Girder Climb, Hoist Yard, and Boltworks. The provider's `BoardType` lets a future coordinator select or repeat those boards by identity. The production conveyor board, campaign order, height introduction, and bonus countdown remain open. Demo's selector uses those same providers independently of the New Game index.

Pass the authoritative score-independent bonus fraction into `HazardInput::remainingBonusFraction` when the countdown is ready, and keep the cycle difficulty distinct from its internal hazard band. The current release model approximates the documented early and late pacing. It runs with a neutral bonus when the coordinator omits the input. `RequiredRivetsCleared` starts `KongDefeatCue`, and the current clear screen waits for the sequence to complete. Future scoring can consume separate rivet, Firefox-clearance and Kong-proximity facts. [Production board handoff](RIVET_BOARD.md)

## Phase 7D-A update

New Game currently loads Girder Climb, then Hoist Yard after the clear screen. `NewGameLevels.cpp` registers the two independent `LevelDefinition` providers. The application loads each through the same reset, event, rendering and audio paths. Demo remains the entry to the four development fixtures. The baseline, scenarios and measurements below record their original phase.

`GameSession` advances a linear index, awards existing pickup points, and tracks lives across retries. The US board-order acceptance table below remains the coordinator's target. A future coordinator can select the same elevator provider at any board ordinal. It needs separate fields for difficulty level, ordinal, board type, shown height and hazard difficulty, plus rules for same-board retry and the transition into the next board. Bonus countdown, opening, height introduction and the remaining two production boards are pending. [Hoist Yard configuration and validation](ELEVATOR_BOARD.md)

## Baseline

`feature/final-integration` starts at `d53cfbf`, the Phase 6C merge. Local `main` and GitHub `main` match. The accessible GitHub branch inventory includes `feature/ui-red-platforms` and `feature/mac-compatibility`; both are behind `main` with zero unique commits, and no open pull request was found. The checkout contains Julian Welch's shared platform renderer and the gameplay, character art, and audio delivered through Phase 6C. It has no production stage provider, production coordinator, menus, HUD, score, lives, bonus, or high-score implementation. Any teammate work outside the inspected repository is unverified.

The Windows UCRT64 baseline built with Ninja and passed all nine CTest suites. The executable entered the movement lab by default. The four lab layouts are authored only for development.

## Baseline integration matrix

The status column refers to **production** use. An implemented system can be fully exercised in the lab and still await production wiring.

| System and owner | Source, inputs and outputs | Baseline status, gap and validation |
| --- | --- | --- |
| Startup, display and fixed tick · Shared | `main.cpp`, `Application.cpp`, CMake, Allegro keyboard/display/timer, 224 × 256 backbuffer | Partially implemented. Windows lab path runs. Production coordinator and default entry are missing. Make lab launch explicit and verify argument handling and exit. |
| Production stages and HUD · Developer 2 | Future provider for all four stage types, rendering order and HUD; existing `LevelGeometry`, `StageMarkers`, course types, `PlatformRenderer` | Missing. Shared renderer exists in the lab. Locate provider before testing traversal and HUD coverage. |
| Mario, collision and input · Developer 1 / shared entry | `Player.cpp`, `SurfaceCollision.cpp`, `Application.cpp`; fixed-step input, live surfaces, ladder bounds | Implemented independently. Regression covers slopes, ladders, accepted jumps and moving support. Lab reset keeps held key bits; clear them at attempt boundaries. |
| 25m barrel course · Developer 1 / authored placement by Developer 2 | `BarrelHazards.cpp`, `StageCombat.cpp`; `BarrelCourse` and `CombatCourse`; releases, clearance, oil, fireball and hammer events | Implemented independently. Lab available; add repeat-load and production-config checks. Production placement and goal are missing. |
| 50m conveyor course · Developer 1 / authored placement by Developer 2 | `ConveyorStage.cpp`; belts, tubs, retractable ladders and Kong; tub and combat events | Implemented independently. Conveyor suite covers carry, reversal, tub routing and ladder retraction. Production route and goal are missing. |
| 75m elevator course · Developer 1 / authored placement by Developer 2 | `ElevatorStage.cpp`, `SpringHazards.cpp`; shafts, lethal regions and spring presets; rider state, spawn, impact, clearance and death events | Implemented independently. Elevator suite covers relative-motion landing, recycle, terminal failure and seeded springs. Production ascent and goal are missing. |
| 100m rivet course · Developer 1 / authored placement by Developer 2 | `RivetStage.cpp`, `StageCombat.cpp`; removable sections, Firefox layout, Kong contact and defeat anchors; final-rivet and sequence events | Implemented independently. Rivet suite covers gap, enemy routing and reunion; production layout and next-cycle wiring are missing. |
| Shared configuration · Both | `LevelGeometry`, `StageMarkers`, `BarrelCourse`, `CombatCourse`, conveyor/elevator/rivet courses | Partially implemented. Some invalid indices are silently skipped. A preflight should identify invalid direct references, unsupported anchors and impossible goal bindings before startup. |
| Character sequences, camera and sprite order · Developer 1 / Developer 2 HUD | `StageObjectives.cpp`, sprite renderers, `CharacterSequenceCompleted` | Implemented independently. Lab starts departure and final rivet sequences, draws original pixel art and has no HUD. Opening and height screen depend on the coordinator. |
| Scoring and high scores · Developer 2 | `GameplayEvent.hpp`; per-entity clearances and destruction, pickup and rivet identities | Blocked by another system. Scoring consumer missing. Existing tests verify gameplay facts. Review delivered facts under repeated loads. |
| Lives, bonus, progression and game over · Developer 2 | `StageGameplay::killPlayer`, one-shot death and completion batches, `HazardInput::difficulty`, `AudioDirector` | Missing. Lab has a timed reset only. Verify developer-side lifecycle and hand off final life, timer expiration, cycle, and fresh-game scenarios. |
| Pause and attempt reset · Shared | `Application.cpp`, `StageTickMode`, `StageGameplay::reset`, audio mixer pause | Partially implemented. Lab supports pause and reset. Reuse one runtime across types to detect state carried across stage boundaries. |
| Audio and runtime assets · Developer 1 / coordinator selects screen and stage | `AudioDirector`, `AudioManager`, `assets/audio`; confirmed events and observed states | Implemented independently. Test playback, silent mode, pause and track replacement. Production opening and game-over calls are missing. |
| Cross-platform production · Both | C++17, Allegro add-ons, CMake/Ninja and bundled WAVs | Integrated but unverified on native macOS for the lab. Windows lab validation available. Production dependencies block both platforms. |

## Current launch and configuration

Windows uses `./build/arcade_foundation.exe --lab`; macOS uses `./build/arcade_foundation --lab`. `--help` explains the available entry. With no option, startup reports that production is unavailable and exits before Allegro initialization. Wire the future production coordinator in `src/main.cpp` and leave laboratory access explicit. Lab resets and switches discard held keys, jump and manual hazard requests. The selected lab difficulty and automatic-throw preference persist intentionally.

Each production board supplies one set of existing contracts. `LevelGeometry` contains static surfaces, ladders and the selected Mario spawn. `StageMarkers` adds alternate starts, Pauline, collectibles and optional goals. `BarrelCourse` and `CombatCourse` add throwers, ladder routes, drums, hammers, enemy spawns and oil rules. Stage apparatus comes from `ConveyorCourse`, `ElevatorCourse` and `RivetCourse`. Empty optional lists are supported. `StageGameplay::geometry(authored)` supplies the effective belts, moving ladders, lifts and removable sections to collision and rendering. Render the shared platform layer and HUD in the same 224 × 256 world transform, with the HUD drawn after the world. [Placement examples](LEVEL_INTEGRATION.md)

Run the optional `validateStageConfiguration` once on authored data during development, before calling `reset`. The result lists fields and placement indices that need correction. It checks finite geometry, supported starts and ladder endpoints, goal bindings, spawn references, pickup plausibility under default player motion, tub routes, lift dimensions, and rivet surfaces. It reuses existing lift, conveyor and rivet rules. Traversal, simultaneous hazards, and reachable goals under live timing still require playtesting. A production provider must supply the appropriate goal or required rivets and its own valid character cues.

```cpp
#include "audio/AudioDirector.hpp"
#include "gameplay/StageValidation.hpp"

// At stage load, with values supplied by the production provider:
const auto issues = validateStageConfiguration(level, barrels, combat, markers,
                                                conveyors, elevators, rivets);
if (!issues.empty()) {
    // Report every issue through the coordinator's development diagnostics.
    return;
}
stage.reset(level, barrels, combat, markers, events, conveyors, elevators, rivets);
const auto initial = AudioFrame::observe(stage);
cues.beginStage(stageMusic, initial);
cues.consume(++audioTick, 0.0, initial, events);
```

## Coordinator and event contract

1. At stage entry or respawn, select the appropriate stage data and start point, clear input, call `StageGameplay::reset`, and start that board's audio. `PlayerReset` and any primed enemies form the new batch. Ordinary arcade-style attempts use `RivetReset::RestoreAll`. Keep authored geometry immutable through the attempt. The actor, apparatus, hazards, pickups, and phase-local timers are rebuilt. Existing runtime IDs are for identifying facts in one consumer session and should never determine global progression.
2. At the start of each fixed tick, clear the event vector. Supply the current difficulty and one-shot jump edge. Keep active ticks for actual play and the established death animation. Use `StageTickMode::Paused` or skip the tick while paused. Use `Presentation` for a character sequence and keep title/menu/game-over screens outside the simulation. Clear held input when moving between menus and stages. Use `cues.setPaused` consistently with simulation and focus.
3. For a legitimate ordinary goal, dispatch `startSequence` with the configured departure cue. For `RequiredRivetsCleared`, dispatch `startRivetDefeat`. Handle a rejected cue as a configuration error. Wait for `CharacterSequenceCompleted` before the coordinator chooses the next board or difficulty cycle. An ordinary departure and the final reunion are distinct sequence kinds.
4. For lives, treat `PlayerDeathStarted` as entry into death presentation. Apply the life outcome once after `PlayerDeathAnimationCompleted`; either reset the current board or route to game over. Bonus expiration uses the same `killPlayer(DeathCause::Other, events)` one-shot guard. Schedule expiry according to the chosen arcade policy and stop counting during paused or inactive states. The later US arcade listing waits for landing after the bonus-expiry delay. The lab verifies one-shot death hooks without implementing the production bonus timer. [Arcade bonus-expiry sequence](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#dispatchBonusExpiredStep)
5. Send the completed batch to consumers once, including the post-update observed frame to audio. A goal or death handler may schedule a transition; keep the original batch available to consumers until it has been delivered. For scoring, use the event type and hazard/placement ID, with stage-scoped identity where IDs can repeat. Several clearances in one landing are individual facts. `HazardDestroyedByHammer` carries a hazard kind plus barrel or entity ID. `ItemCollected` carries a kind and placement index. `RivetRemoved` is separate from final completion. Oil consumption, spring impacts, pickups that only activate the hammer, and animation-completion events carry no implied score value. The scorer owns every award and total.
6. Use `AudioDirector::showScreen` at opening, introduction and game-over entry, and use the production warning flag with `setBonusWarning`. At reset select the new stage track and discard old effects even if a repeated stage type uses the same music. Volume and mute affect playback gain independently of game state. [Audio contract](AUDIO.md)

### Stage progression acceptance

The coordinator owns stage selection and difficulty policy. Verify these later US opening cycles by board type. Repeated 25m boards need a fresh stage attempt while retaining the intended campaign score, lives and global difficulty. The numeric arcade height label can differ from the board type.

| Cycle | Board types in order |
| --- | --- |
| 1 | Barrel → Rivet |
| 2 | Barrel → Elevator → Rivet |
| 3 | Barrel → Conveyor → Elevator → Rivet |
| 4 | Barrel → Conveyor → Barrel → Elevator → Rivet |
| 5 and later | Barrel → Conveyor → Barrel → Elevator → Barrel → Rivet |

[Arcade board advance](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#advanceToNextBoard) · [US order reference](https://donkeykong.gamebub.com/arcade.php)

## Repeatable validation

Run `cmake --build build` and `ctest --test-dir build --output-on-failure`. The preflight and repeated lifecycle test reuses one gameplay runtime over three runs, feeds confirmed batches through the real cue director with a recording output, and checks pause, retry, reused board type, mixed-stage cleanup, one-shot death and board completion, and a fresh load with zero optional objects. This is coverage for the gameplay side of production handoff.

Windows UCRT64 with Allegro 5.2.11 passed all **11** CTest suites. Native startup returned the missing-production diagnostic as expected. One `--lab` process launched from another working directory and ran all four fixtures. Escape exited with status zero. The device smoke test also passed from another working directory, and all 28 staged WAV hashes matched the tracked audio sources.

| Fixture | Phase 7A result |
| --- | --- |
| 25m | Native run confirmed jumping, blue barrel ignition, clean reset, hammer expiry, two ladder dismounts and the ordinary departure. Automated tests confirmed subsequent fireball spawn, steering, hazard and scoring facts. |
| 50m | Native run traversed both ladders, saw tub activity and a collectible fact, reached the goal and watched the departure finish. Automated conveyor checks exercised carry, reversal, retraction and tub consumption. |
| 75m | Native run verified stale input was cleared on stage switch, boarded a lift, died at its endpoint and respawned. A fixed-seed test separately finished the entire climb with springs and fireballs active, then observed one ordinary departure. |
| 100m | Native run removed both test rivets while an opposite-side Firefox spawned, waited through the reunion and restored both bridge segments on reset. Automated tests verified the defeat facts, blocked movement across a gap and presentation freeze. |

No production scenario was executed. Windows device and cue checks cover setup and routing. Subjective balance and HUD layering remain open.

On macOS, build the same revision using the Homebrew commands in the README. Run CTest, verify `--help` and the no-argument startup result, launch `--lab`, then run `./build/audio_manager_tests --device`. Try both launch commands from the build directory and a separate working directory to check assets. Record OS and architecture, build/result, text output and any focus, audio, or resize failures. Native macOS validation is pending.

Run these production scenarios when the provider and coordinator are available:

| Scenario | Steps and expected evidence |
| --- | --- |
| A · Startup | Launch without arguments, enter New Game, and confirm title, HUD and board controls. Resize during play and verify aspect ratio and crisp scaling. Menu keys should not move Mario. |
| B · 25m | Traverse girders and ladders, see the opener ignite oil, avoid or smash hazards, confirm per-event score and trigger one ordinary completion. |
| C · 50m | Cross opposing belts, wait at the retracting ladder, observe a tub route and oil consumption, and reach the production goal. |
| D · 75m | Board both lift directions, land on fixed platforms, pass spring hazards, test lethal endpoints and reach the upper goal. |
| E · 100m | Open and cross a rivet gap, observe Firefox routing, remove all required rivets, and observe collapse, defeat, reunion, and one completion notification. |
| F · Death and game over | Lose a life to a hazard and once to bonus expiry. Pause during death and verify one animation, life outcome and appropriate respawn or game-over path. Exhaust the final life and return to the menu. |
| G · Continued progression | Clear the opening and repeated cycles. Match the stage table, and check score/lives persistence and configured difficulty changes. |
| H · Fresh game | Return to title after a finished or ended game, start again, and check starting score, lives, bonus, stage, hazards, input and audio. |

Review `StageGameplay::reset` and `update` for constructor-owned models, stage references, deterministic seeds and fixed-step timing. Follow a final rivet through its gameplay event, dynamic geometry, a presentation enum and audio selection. Follow `Application::run` and the audio manager for resource lifetimes and RAII. The teammate supplies authored configuration and consumes events. The runtime owns live physics and animation.

## Readiness

Production readiness is blocked by the provider and coordinator. The [issue register](KNOWN_ISSUES.md) lists specific reproduction steps and owners. First obtain those contributions and run the production scenarios on Windows and macOS. Once they pass, Phase 7B can focus on a fresh Windows checkout, cross-platform reliability, resource checks, and a repeatable production smoke run.

Phase 7B exercised the current lab entry and hardened runtime ownership and timing. Production availability remains as described above. [Reliability report](RELIABILITY.md)
