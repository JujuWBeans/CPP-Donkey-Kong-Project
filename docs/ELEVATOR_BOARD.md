# Phase 7D-A · Hoist Yard

Phase 7D-B revalidated the full live route after the shared 40 px/s walking cadence change. `ElevatorBoardTests.cpp` records the updated timing. Hoist Yard is selectable in Demo and now leads to Boltworks in the linear New Game registry.

Hoist Yard is the second production board in New Game. The Windows baseline at `2790f59` had Girder Climb as its only registered board. The conveyor, elevator and rivet layouts were available through Demo. That baseline passed 14 CTest suites.

## Stage layout

The board uses a 224 × 256 logical playfield. Coordinates below use feet or surface-top positions, with Y increasing downward. The amber decks, mint ladders, paired shaft rails and lower pit markers are drawn in code from the authored geometry. The shared renderer still draws the moving platforms, characters, hazards and HUD.

| Deck | X span | Y | Connection |
| --- | --- | --- | --- |
| Loading deck | 14–54 | 226 | Spawn at (43, 226). Jump right onto the rising lift. |
| Transfer | 94–123 | 195 | Jump off the rising lift. Climb at X 111. |
| Switchback | 104–129 | 158 | Purse at (123, 150). Leap right to the descending lift. |
| East landing | 179–216 | 174 | Jump east before the lift drops too far. Parasol at (211, 166). Climb at X 202. |
| East stairs | 165–219 | 127 | Wait below the spring lane and climb at X 177 after a spring passes. |
| Spring runway | 101–219 | 89 | Springs come from the east. Move left to the exit ladder at X 148. Kong is at (201, 89). |
| Lookout | 134–168 | 53 | Pauline is at (161, 53). The supported goal requires an upward dismount at X 148. |

The rising shaft spans X 58–80 and Y 144–249. It carries three decks spaced 35 px apart. The descending shaft spans X 143–161 and Y 89–239. It carries three decks spaced 50 px apart. Both move at 30 px/s and circulate. Riding through a shaft's exit is lethal. The pit below Y 246 is lethal across the board.

One timed fireball spawns at (119, 195) after roughly 3.15 s and can use the transfer ladder, so delaying at the switchback has a cost. Springs begin at (216, 89) with a seeded 0–12 px leftward offset and travel left at 120 px/s. The 0.35 s bounce has an 11 px configured height. A spring passing X 103 finishes its bounce, then drops at 180 px/s and is removed at Y 254. The first release is scheduled after 1.4 s. Subsequent intervals range from 2.0 to 1.5 s over the runtime's five difficulty inputs. New Game currently supplies its default input, so the fixed route tests use 2.0 s intervals. The authored barrel, oil drum, and hammer lists are empty.

## Integration

`src/levels/ElevatorBoard.cpp` supplies the existing `LevelDefinition`. `Application` loads it through `LevelDefinition::load` and reads the live geometry from `StageGameplay::geometry`. The default environment keeps the girder renderer, while the hoist-yard environment draws this board's own fixed scenery. The board selects `Music::Elevator` and passes a 1.5 s Kong departure cue to the shared objective runtime.

`StageGoalReached` starts the cue and freezes active play. `CharacterSequenceCompleted` opens the existing clear screen. `ItemCollected` awards 500 points per collectible through `GameSession`. `PlayerDeathStarted` spends one life. The same board reloads after the death animation if lives remain. The shared application controls these transitions, applies the one-time bonus life rule, and keeps score between boards. Bring the future progression and bonus system into the coordinator and keep this board's provider reusable. [Coordinator contract and US order target](INTEGRATION.md#stage-progression-acceptance)

## Reference comparison

The reference board uses opposing lifts, a spring route across its upper girder, a fireball threat, and a climb to the rescue. The published arcade guide lists two fireballs and three optional belongings. Hoist Yard uses an original seven-deck switchback, independent shaft loops, one fireball, two optional belongings, original construction artwork and a different route to the upper ladders. Its scenery, positions, hazard density and departure timing are project designs. [Arcade board and item guide](https://www.mariowiki.com/75m) · [Arcade galleries](https://www.mariowiki.com/Gallery:Donkey_Kong_(game))

The annotated arcade listing shows a one-pixel lift step every other frame beyond level 1. At about 60.606 hardware frames per second that averages 30.3 px/s. The spring listing shows two horizontal pixels per active update and three vertical pixels per retirement update. Hoist Yard uses the corresponding rates at a 60 Hz project tick, with a continuous lift path, analytic spring bounce and its own spawn scheduler. [Lift service](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#service75mBoard) · [Spring update](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#advanceSpring)

## Reproduce the tests

```powershell
cmake --build build --parallel 1
ctest --test-dir build --output-on-failure
ctest --test-dir build -R elevator_board --output-on-failure
```

All 15 CTest suites passed on Windows UCRT64. The production test loads the same provider as the application and completes the full route, including after one initial idle tick, with both pickups, both lift directions, all four ladders, live spring traffic and a fireball on the center ladder. It also checks exact-once completion, one-life pit and lift deaths, retry and cross-board cleanup. The route is written as tick counts in `tests/ElevatorBoardTests.cpp`.

The regular Windows executable entered Girder Climb from New Game. A temporary Windows launcher loaded the Hoist Yard production provider, showed the moving lifts and fireball, and demonstrated the pit retry and life deduction. A separate fixed-tick input replay through the native Allegro event loop reached Level Clear with 1,000 points and all three lives. It caught a narrow ladder approach and a departure path over the lives display. The final replay verified the wider ladder and a clear HUD. Full human play from Girder Climb through Hoist Yard, subjective audio review and native macOS validation remain pending.

For windowed play, launch without arguments, choose New Game, clear Girder Climb and press Enter. Jump onto the ascending deck when it nears the start. Move to its right edge and take off slightly below the transfer deck. On the switchback, wait for an approaching descending deck and land before it passes the east landing. After climbing at X 202, watch a spring cross the X 177 ladder before climbing. Make for X 148 during the gap and climb to the goal. Try holding a lift to its endpoint to check the death, then retry and check that the pickups and hazard schedule return while your score and remaining lives persist. Use the same procedure on macOS to verify native input, audio and scaling.
