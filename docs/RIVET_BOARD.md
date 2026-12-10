# Phase 7D-B · Boltworks and Girder Climb

## Boltworks

Boltworks is an original production board for the eight-rivet mechanic. Its 224 × 256 playfield uses five blue construction decks and a separate lookout, offset golden fasteners and amber ladders. The positions and art are project designs. The arcade reference supports eight removable fasteners, two hammers, a five-Fire limit and the general collapse and reunion sequence. [Arcade 100m reference](https://www.mariowiki.com/100m)

| Level | Y | Removable X spans | Ladder connections above |
| --- | ---: | --- | --- |
| Loading deck | 226 | — | 36, 195 |
| First work deck | 190 | 70–79 and 153–162 | 47, 185 |
| Second work deck | 155 | 58–67 and 166–175 | 45, 198 |
| Third work deck | 118 | 77–86 and 143–152 | 56, 134, 177 |
| Upper work deck | 80 | 69–78 and 149–158 | 181 |
| Lookout | 61 | — | — |

Mario starts at (30, 226). The hammer centers are (21, 181) and (208, 109). The purse, hat and parasol are anchored at (140, 218), (196, 147), and (87, 71). Kong's feet are at (110, 80) and Pauline's at (192, 61). The center spans between X 99 and 126 collapse after the final rivet. The reuse of `KongDefeatCue` moves Kong to the loading deck, then brings Mario and Pauline together below the lives display with a complete heart and the existing reunion music.

Each rivet owns an indexed 9-pixel section of real support. A qualifying departure or jump removes the section, cuts a gap in the girder artwork, and blocks a Firefox from walking across that opening. The Firefox course allows five active or reserved enemies and uses opposite-side selection from stations on the loading deck and the side decks. The first delay is 4.7 s, the ordinary release interval is 4.0 s before the existing difficulty reduction, and the replacement delay is 3.8 s. These are playable project presets. The arcade listing distinguishes five serviced records from additional initialized template records, so the project uses its single existing Firefox course. [Annotated board setup](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html#seed100mBoardObjects)

A route that reaches all eight starts on ladder X 36, then crosses the next three decks using X 185, 45 and 177. On the upper deck, clear the right fastener, descend at X 134, and jump left across the previously opened X 77–86 gap. Climb at X 56 and remove the upper-left fastener. The live and hazards-off tests replay this route with the production provider and check gaps, collapse, completion and retry. [Level factory](../src/levels/RivetBoard.cpp) · [Production test](../tests/RivetBoardTests.cpp)

## Girder Climb

The six surfaces and their slopes, object placements and main alternating ladder route are retained. The network expands from five to ten ladders, all registered in barrel routing. The first five indices continue to identify the main route. Added complete ladders are also authorized for fireballs. The original stage inspired the mix of complete and incomplete routes. [Arcade 25m reference](https://www.mariowiki.com/25m)

| Index | X | Faces | Type |
| --- | ---: | --- | --- |
| 5 | 76 | Bottom and second decks | Climbable lower stub, barrel descent |
| 6 | 145 | Second and third decks | Complete, player/fireball/barrel route |
| 7 | 89 | Third and fourth decks | Broken upper section, barrels only |
| 8 | 152 | Fourth and fifth decks | Climbable lower stub, barrel descent |
| 9 | 122 | Fifth and top decks | Complete, player/fireball/barrel route |

All endpoints follow their sloped supports. The lower stubs expose 13 px of climbable ladder from below. The blue opener now has a configured oil-to-fireball link at X 27 of the starting deck. Oil capacity checks and the existing hammer and collectible events continue through the shared gameplay systems. For measured arrival and population comparisons, see [Arcade accuracy](ARCADE_ACCURACY.md#phase-7d-b-timing-and-barrel-pressure).

## Coordinator handoff

`BoardType` identifies which production definition to load independently of campaign level, board ordinal, displayed height, or hazard difficulty. At this phase the existing coordinator advances Girder Climb → Hoist Yard → Boltworks through Level Clear. The production conveyor provider and US repetition policy remain coordinator responsibilities. `HazardInput::remainingBonusFraction` accepts a normalized live bonus from that same coordinator. Boltworks emits rivet removal, Firefox clearance and Kong proximity facts for a future score policy through the existing event stream.

## Implementation and verification

The new provider lives in `src/levels/RivetBoard.cpp` and `include/levels/RivetBoard.hpp`. `GirderStage.cpp`, `NewGameLevels.cpp` and `LevelDefinition.hpp` supply the revised routing and board identities. The shared player, barrel, conveyor, combat, spring, oil and pickup modules own the timing and object rules. `Application.cpp` and `DeveloperDemo.cpp` wire both launch modes through the existing registry and stage loader. The sprite and platform renderers draw the new presentation. CMake registers the provider, the developer UI and the focused Boltworks and developer-tools tests.

All 17 Windows UCRT64 CTest suites passed. The production route test finishes Boltworks with and without automatic hazards. The ordinary Windows executable verified both keyboard and mouse board selection, wood-barrel and fireball spawning, difficulty and automatic-spawn switches, one paused Hoist Yard movement tick, a manual spring, four consecutive Demo deaths and retries, and a fresh New Game. A temporary fixed-tick replay of the production level generated the final victory screenshot through the Allegro window. Human play across all three boards and native macOS testing remain pending.
