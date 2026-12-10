# Phase 7D-C cinematics and progression

The starting point was `0577c5f`, with the expanded Girder Climb ladders, score popups, three production layouts and the developer tools. New Game went straight to Girder Climb, advanced through the provider list in order, and asked for Enter after each clear.

## Production flow

| Trigger | Presentation and handoff |
| --- | --- |
| New Game or fresh run | Night Shift → Ascent Record → load Girder Climb |
| Ordinary board goal | Freeze the attempt → play the authored departure → advance once → Ascent Record → load the next board |
| Last required rivet | Collapse the authored structure → Kong lands → Mario and Pauline reunite with a whole heart → advance the cycle |
| Death with lives left | Finish the death animation → show the same Ascent Record → rebuild the same board |
| Last life | Finish the death animation → Game Over |

`Application` owns screen changes and input. Its 60 Hz timer drives `CinematicTimeline` and the existing `StageGameplay` presentation path. `GameSession` owns score, lives, campaign cycle, route slot, overall board advances and the selected provider. Board progression handles one `CharacterSequenceCompleted` per successfully started sequence. A rejected completion cue advances after the goal event so a bad provider cannot leave the campaign stuck. Preflight and integration tests check the registered definitions. The alternate `Application(vector<LevelDefinition>)` constructor retains finite linear progression for injected stages.

| Cycle | US route with all providers available |
| --- | --- |
| 1 | Barrels → Rivets |
| 2 | Barrels → Elevators → Rivets |
| 3 | Barrels → Conveyors → Elevators → Rivets |
| 4 | Barrels → Conveyors → Barrels → Elevators → Rivets |
| 5 and later | Barrels → Conveyors → Barrels → Elevators → Barrels → Rivets |

All four providers are now registered. Mixing Yard fills the conveyor slot from cycle 3. Height starts at 25 m, advances once per played board and tops out at 150 m. A retry uses the current height and board and preserves the run score with the life already spent. The gauge shows a separate cycle number and destination because the same board can be visited at several heights. Internal hazard difficulty remains a separate input. [US order and height labels](https://www.ataricompendium.com/game_library/easter_eggs/arcade/arcadedonkeykong.html) · [Annotated progression and height state](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html)

## Opening and completion timing

Night Shift uses the project's original pixel art. Kong carries Pauline up a side maintenance ladder, crosses to a service platform and sets her down. A latch releases odd-indexed decks followed by even-indexed decks. The renderer interpolates a copy of the supplied geometry and reveals the authored ladder network after the decks settle. The original Ascent Record design uses a vertical gauge. Both screens use the game's 224 × 256 logical canvas.

| Project phase | Fixed duration | Action and sound |
| --- | ---: | --- |
| Arrival | 30 ticks / 0.50 s | Opening track, side-ladder approach |
| Climb | 120 ticks / 2.00 s | Alternating poses, attached Pauline and five rung sounds |
| Transfer | 42 ticks / 0.70 s | Reach the service platform and trip the latch |
| Release | 66 ticks / 1.10 s | Pauline steps clear and the decks settle |
| Reveal | 48 ticks / 0.80 s | Structure cue and hold on the revealed board |
| Ascent Record | 108 ticks / 1.80 s | Introduction track and then the board load |
| Girder Climb | 192 ticks / 3.20 s | Live Kong origin, top-deck approach, pickup and return up the maintenance ladder |
| Conveyor Lab, Hoist Yard | 90 ticks / 1.50 s each | Current conveyor or lift-board position and the board's configured departure |
| Mixing Yard | 159 ticks / 2.65 s | Current upper-belt position, rescue signal and an exit from the lookout |
| Boltworks | 159 ticks / 2.65 s | 18 tick hold, 51 tick collapse and fall, 24 tick impact hold, 66 tick reunion |

These are project timings and authored choreography. The annotated US listing documents 32 hardware frames for individual ordinary interlude pose holds, about 0.528 s at 60.606 Hz. It also documents distinct board handlers, a bounded index from 0 through 5, and an opening flag that death clears before another height interlude. The project plays the full opening only for a fresh run. Individual historical opening, fall and interlude durations were not measured against footage. [Opening and retry selection](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#clearScreenAndSelectIntro) · [Board-specific interlude](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#dispatchBoardClearedInterlude) · [Arcade machine timing](https://adb.arcadeitalia.net/dettaglio_mame.php?game_name=dkong)

Completion freezes input, apparatus, hazards, hammer duration and pickups. Ordinary rescue shows a joined heart and then a split signal. Boltworks uses the existing whole-heart reunion. `AudioDirector` uses the Opening, Introduction, StageClear, Death and Reunion tracks and one-shot effects tied to visual changes. Entering a screen or sequence clears incompatible effects and gameplay music. Progression is independent of audio availability. The prior coordinator supplies the same scoring policy. Production has no bonus countdown or completion award.

## Demo and validation

In Demo, press **V** and use Up/Down and Enter to preview. In the selector, Left/Right adjusts the height or conveyor Kong start offset. On the height row, **1–5** chooses a route context. During a preview, **P** pauses or resumes, **F5** steps one tick while paused, **R** replays, **F3** shows character origin coordinates and guides, **V** returns to the list and **Esc** restores the selected stage. The overlay shows phase and elapsed ticks. The preview moves the current developer stage aside and restores it when the preview closes.

Run `cmake --build build` and `ctest --test-dir build --output-on-failure`. The `cinematics` suite checks timeline bounds, carry offsets, staggered deck motion, route identities, repeated providers, height and retries, frozen apparatus, live conveyor origin and audio transitions. The existing production and lifecycle tests cover the actual objectives and collision paths.

The Windows UCRT64 build passed all 19 suites. The graphical Windows run showed New Game, the opening phases, the height card, Girder Climb, a retry with one life spent, and a fresh-run opening. It showed all nine Demo previews, a paused frame advancing from tick 4 to 5, replay returning to tick 0, origin readouts, a placed test barrel and the sprite viewer. An offscreen render of the final build checked the new rear climbing pose. Coverage for completing live production boards comes from the deterministic tests. Native macOS, subjective listening and a continuous graphical run through two campaign cycles remain unverified.

For a graphical follow-up, clear Girder Climb and all eight Boltworks fasteners in a live run. Observe the transition into cycle 2, then lose a life and check that the height stays fixed. In Demo, preview each sequence, verify the phase and origin readouts, and open F4 and F9 after closing a preview.

Mixing Yard supplies Kong's travel bounds, Pauline, the goal and its `CharacterCue` through its `BoardType::Conveyors` provider. Production and Conveyor Completion in Demo use this setup. Coordinate bonus policy, difficulty mapping and high scores in `GameSession` and `Application`. [Conveyor board](CONVEYOR_BOARD.md) · [Collaboration](COLLABORATION.md)

## File map

| Area | Created or modified |
| --- | --- |
| Timeline and screen drawing | Added `include/ui/CinematicTimeline.hpp` and `src/ui/CinematicTimeline.cpp`. Updated both `ArcadeUI` files and both `HazardSprites` files. |
| Run coordination | Added `src/ui/GameSession.cpp`. Updated `include/ui/GameSession.hpp` and both `Application` files. |
| Demo | Added `src/core/CinematicPreviews.cpp` and `src/core/CinematicPreviews.hpp`. Updated `src/core/DeveloperDemo.cpp`. |
| Completion and audio | Updated both `StageObjectives` and `AudioDirector` files, `src/gameplay/StageGameplay.cpp`, `src/gameplay/ObjectiveSprites.cpp` and `src/levels/GirderStage.cpp`. |
| Tests and build | Added `tests/CinematicTests.cpp`. Updated `tests/GirderStageTests.cpp` and `CMakeLists.txt`. |
| Documentation | Added this guide. Updated the README, AI usage, arcade accuracy, collaboration, design, Demo, integration and known issues docs. |
