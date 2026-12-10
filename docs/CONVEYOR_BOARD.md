# Mixing Yard production conveyor board

## Availability and ownership

The Phase 7D-C branch began at `2a5d091`. A fresh fetch showed `origin/main` at `0577c5f` and the teammate's pause-menu and red-platform branches. Those branches had no production conveyor definition. The conveyor-mechanics branch at `7f494af` supplied reusable runtime systems and a development lab. The production registry had three entries. Demo correctly showed the missing provider, and the completion viewer used the lab fixture.

Developer 1 takes on the original Mixing Yard layout and conveyor presentation for joint review. The teammate retains menu, HUD, lives, scoring, bonus and progression policy ownership. No teammate branch was merged. The separate Conveyor Lab continues to use its own authored data.

## Arcade reference and project configuration

The US reference introduces conveyors in cycle 3. It uses multiple belt rows, moving ladder tips, cement trays, an oil source and horizontal Kong movement. The listing publishes a signed one-pixel step on alternate hardware frames. That is about 30.3 px/s at 60.606 Hz and 30 logical px/s at our 60 Hz step. The original uses different row drivers, including timers and a player-row override. Mixing Yard uses deterministic per-belt phases, fixed feed direction and a timed retreat for the two linked loading sections. The geometry, timings, item positions, hazards and art are authored for this project. [Annotated conveyor driver](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#update50mConveyorObjects) · [Alternate-frame step](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#signStepHalfRate) · [50m board reference](https://www.mariowiki.com/50m) · [US cycle order](https://www.ataricompendium.com/game_library/easter_eggs/arcade/arcadedonkeykong.html)

The 224 × 256 board has a stationary entrance, linked loading belts, a western sorting route, a short transfer jump, an eastern catwalk bypass, an upper moving gantry and a separate lookout. The central mixer has an independent oil drum and supports. The stage renderer draws the stationary girders and ladder endpoints from live geometry, and uses direction-driven tread offsets and high-contrast end markers for the belts.

| Mechanism | Mixing Yard values |
| --- | --- |
| Loading belt | Both adjoining sections start rightward and reverse together every 6.0 s |
| Mixer feed | Runs rightward continuously |
| Sorting belt | Starts leftward, reverses every 3.6 s, with a 0.6 s phase lead |
| Eastern belt | Starts rightward and reverses every 4.5 s |
| Upper gantry | Starts leftward and reverses every 2.3 s. Kong starts at X 182, with bounds 116–183 |
| Retractable ladders | Mixer Feed starts short. Sorting and Upper Belt start open. The three use independent travel rates, holds and phases |
| Tubs | Three routes, five direction-gated entrances and an authored cap of four active tubs |
| Oil and fire | The drum starts burning, and the feed belt delivers tubs into it. Fireball timers begin at 6.4 and 14.0 s on their authored routes, then reschedule at 11.5 and 13.5 s. The shared live cap is five |
| Pickups | Two optional hammers, one each of hat, purse and parasol |

The measured rates are 30 px/s for belt surface velocity, passive rider carry and unobstructed Kong and tub travel. A one-second lower-belt sample gave 70 px along the belt and 10 px in the opposite direction when walking against it. Mario's walking and jump parameters are shared with the other boards. The retractable ladder test verifies that an attached Mario waits at the available top and dismounts once the ladder connects. Fireballs use the same live connectivity.

The conveyor stage uses no barrel thrower. Oil feeds produce consumption events and a drum flash. Fireball scheduling is independent of tub arrival and the barrel opener. Tub clearance emits `PlayerJumpedOverCementTub` once on a safe landing. The existing scoring policy awards 500 for a hammer smash or collectible and has no tub-clearance point award. Production bonus timing and high scores remain coordinator work.

## Integration and testing

`conveyorBoard()` registers under `BoardType::Conveyors` with the conveyor track. The existing `GameSession` selects it after cycle 3's barrel board and selects Hoist Yard after its completion. `Application` and Demo load the same provider. Reach the lookout to complete the board. The ordinary departure starts at Kong's live coordinates, freezes the moving apparatus, and uses the existing heart, escape and audio path.

Choose **Mixing Yard** from Demo or press **F6** during Demo. **Conveyor Lab** remains separate. **F4** manually places valid tubs and fireballs, **F3** shows supports and motion, **Delete** disables automatic hazards, **B** switches to movement-only testing, and **R** resets the layout. The **V** sequence selector's Conveyor Completion uses the production stage. Left/Right on that row offsets Kong's starting X within the authored bounds. The preview supports P, F5, R, V and Esc.

For a route check, climb the west entrance and loading ladders, use the sorting ladder, then jump right near X 118 across the transfer gap. Climb the eastern retractable ladder and the lookout ladder, then walk left to the goal. The eastern bypass gives an alternate way to the eastern belt. The first test pass showed why the transfer runway must stay clear of hammers. The second hammer now sits on the optional lower catwalk.

Build with `cmake --build build` and run `ctest --test-dir build --output-on-failure`. The production suite checks stage configuration, all four board IDs, cycle-three handoff, signed rates, passive carry, tub routing and limits, oil and fireball behavior, ladder waiting and extension, manual spawns, stage reset and event counts for a tub clearance, tub smash, fireball death and collectibles. It clears the western route with automatic hazards on and off and checks the eastern bypass with automatic hazards off. It also checks cinematic anchoring, frozen simulation and one completion event. The existing generic conveyor and cinematic suites continue to cover fixture behavior and the full route order.

All **20** suites passed on Windows UCRT64. The native window showed Mixing Yard and the separate lab entry, live belts and the central mixer. The checks placed a tub and fireball, read the belt velocity and ladder gap in movement-only mode, reset with F6 and triggered the actual lookout goal with Demo positioning. Preview ran with an adjusted Kong position and stepped from tick 69 to 70 while paused. Replay returned to tick 0, switching loaded Hoist Yard, and New Game loaded Girder Climb. The full traverse with automatic hazards and the cycle-three handoff were checked by deterministic tests. Native macOS and subjective audio remain unverified.

## File map

| Area | Files |
| --- | --- |
| Production definition | Added `include/levels/ConveyorBoard.hpp`, `src/levels/ConveyorBoard.cpp`. Updated `LevelDefinition.hpp` and `NewGameLevels.cpp` |
| Environment and Demo | Updated the `ConveyorSprites` pair, `MovementLab.cpp`, `Application.cpp` and `DeveloperDemo.cpp` |
| Build and validation | Added `tests/ConveyorBoardTests.cpp`. Updated `CMakeLists.txt`, `CinematicTests.cpp` and `NewGameLevelsTests.cpp` |
| Documentation | Added this guide. Updated the README, collaboration, design, arcade accuracy, integration, cinematics, Demo, known issues and AI usage |
