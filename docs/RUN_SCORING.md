# Phase 7D-C.2 jump, bonus and score

## Repository and ownership

The working branch is `feature/arcade-progression-scoring` at `0577c5f`, with local cinematic and Mixing Yard changes already present. A fresh fetch showed that `origin/main` advanced to `b8833f5` through PR #21. The corresponding local files, including the untracked additions, matched the fetched versions apart from the older `Application.hpp`. Restoring its matching declarations resolved the initial compile failure. The repaired baseline passed 20 Windows UCRT64 suites. The phase extends the existing `GameSession`, `Application` and arcade HUD. Both teammates should review the changes to shared run rules.

## Jump measurements

Measurements use a fixed 60 Hz simulation on a flat deck. The clearance sweep uses ordinary rolling barrels at each integer separation from 12 through 42 pixels, separately from the left and the right.

| Measurement | Baseline | Phase 7D-C.2 |
| --- | ---: | ---: |
| Maximum rise | 13.0667 px | 14.3733 px |
| Horizontal travel | 26.1333 px | 26.1333 px |
| Airborne time | 28 ticks / 0.4667 s | 28 ticks / 0.4667 s |
| Upward launch speed | 116 px/s | 127.6 px/s |
| Upward speed after one tick | 108 px/s | 118.8 px/s |
| Horizontal jump speed | 56 px/s | 56 px/s |
| Arc acceleration above takeoff | 480 px/s² | 528 px/s² |
| Ordinary fall gravity | 480 px/s² | 480 px/s² |
| Safe rolling-barrel timings per direction | 17/31 | 19/31 |
| Smallest successful gap within 1 px of center crossing | 1.80 px | 2.68 px |

`PlayerConfig::jumpHeightScale` defaults to 1.10. It scales the vertical launch and acceleration together through the jump arc above the launch surface. Ordinary falling, walking speed (40 px/s), takeoff direction, collision geometry, hammer restrictions and fall damage retain their existing parameters. A value of 1.0 selects the old arc. The 10% increase is an intentional accommodation for this game. Preserve it during Phase 7D-D.

## Board order, difficulty and bonus

| Cycle | Production sequence | Starting bonus | Timed-board period at 60 Hz |
| --- | --- | ---: | ---: |
| L=01 | Girder Climb → Boltworks | 5000 | 119 ticks |
| L=02 | Girder Climb → Hoist Yard → Boltworks | 6000 | 99 ticks |
| L=03 | Girder Climb → Mixing Yard → Hoist Yard → Boltworks | 7000 | 79 ticks |
| L=04 | Girder Climb → Mixing Yard → Girder Climb → Hoist Yard → Boltworks | 8000 | 59 ticks |
| L=05 onward | Girder Climb → Mixing Yard → Girder Climb → Hoist Yard → Girder Climb → Boltworks | 8000 | 59 ticks |

The starting bonus is `4000 + 1000 × clamp(cycle, 1, 4)`; every board and retry starts fresh. A successful emitter release charges 100 on Girder Climb. The other boards charge 100 per period. The arcade formula is `max(220 − 2 × startingBonus/100, 40)` hardware frames, converted to the nearest 60 Hz project tick. The released barrel event represents the original claim-time debit. It preserves the separate timer and release rules while keeping the project's existing hazard scheduling. The expiry grace is 253 project ticks, from 256 hardware frames, then waits for grounded Mario. A valid clear on that update takes precedence over time-out. A genuine hazard death takes precedence over scoring and completion. [Board initialization](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#initBoardState) · [Release charge](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#releaseBarrelIntoFreeSlot) · [Timed countdown](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#tickTimedBoardBonus) · [Expiry delay](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#dispatchBonusExpiredStep)

Board identity, visit slot, circuit, display height and hazard difficulty are independent. The internal band is the current cycle plus one for each 2028 active project ticks, capped at five. The run supplies that band and the bonus fraction through `HazardInput`. Barrel steering and releases, fire sprites, and springs use existing band controls. Mixing Yard applies a project-specific 0.45 s interval reduction per band to successful tub spawns. Speeds and route bounds remain as authored. Timer updates stop during pause, death and presentation. The game continues past cycle 22. [US order](https://www.ataricompendium.com/game_library/easter_eggs/arcade/arcadedonkeykong.html) · [Arcade difficulty state](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html)

## Award policy

| Action | Score |
| --- | ---: |
| One, two, or three or more barriers cleared in one safe jump | 100 / 300 / 500 |
| Hammer smash of a wood barrel | 300 |
| Hammer smash of a blue barrel, fireball, Firefox or tub | 300 / 500 / 800 |
| Purse, hat or parasol | 300 at L=01, 500 at L=02, 800 at L=03 onward |
| Rivet removed or safe Kong proximity jump on Boltworks | 100 |
| Legitimate board clear | Remaining bonus once |

The annotated arcade award routine caps a clearance of three or more at 500. The HUD and popups display the awarded total. Special hammer awards use two bits from a run-local seeded generator with probabilities 25%, 50% and 25% for 300, 500 and 800. This preserves the observed tier weighting. The project's collision system requires a survived landing and emits distinct contact facts. The scorer groups all unique clearance facts from that landing, and an attempt-local jump ID distinguishes a later legitimate jump over the same hazard. Pickup, rivet and destruction facts use their placement or hazard IDs to block repeats. Hammer pickups and oil consumption carry no score. [Jump tiers](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#pickAwardTierByObjectCount) · [Special award weighting](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#pickRandomAwardTier) · [Scoring reference](https://www.arcade-history.com/game/666/donkey-kong)

The run starts with three lives and grants one extra life on first reaching or passing 7000. A new `GameSession` can choose a different threshold. Death, retry, ordinary advancement and later cycles preserve the run score and the extra-life latch. A fresh run resets both. Game Over shows the final score and a new-record indicator where applicable. Demo has its own temporary score and unlimited retries. Cinematic previews bypass scoring.

## Personal best

The HUD keeps the current run and personal best separate. The best starts at zero when no file exists, updates immediately in memory and saves at board completion, Game Over, return to menu, fresh run or normal shutdown. The versioned file begins with `CPP-KONG-HIGHSCORE 1` and stores one unsigned decimal value on line two.

The measured Windows location is `%APPDATA%\CSE3150\CPP-Kong\high-score.txt`. The implementation asks Allegro for the application-specific user data directory on each platform. The macOS path uses that same Allegro contract and remains unverified in native execution. [Allegro user data paths](https://liballeg.org/a5docs/trunk/system.html#al_get_standard_path)

Writes hold an exclusive process lock, re-read the existing maximum, and atomically replace the record with a same-directory temporary file. The lock releases when the process exits. Malformed records fall back to zero and can be replaced by the next legitimate record. An unsupported version remains intact. Access and write failures produce a diagnostic and preserve the in-memory record. Tests inject a temporary path. Save files are ignored by Git.

## Validation and changed files

All 22 Windows UCRT64 suites passed. They cover trajectory measurements, both barrel colors and directions, slope and multiple-clearance fixtures, hammer and fall checks, all four production routes, schedule and award tiers, bonus expiry and save/reload failure handling. The graphical Windows test used an isolated score directory. A positioned Girder Climb fixture earned 2400 in pickups and a 5000 board bonus, earned a fourth life, entered Boltworks at L=01, retried and reached Game Over with 7400. A clean process loaded 7400 with a zero run score. The stock boards opened from Demo, and a manually placed Demo purse added 300 only to the testing total. Production routes and later-cycle ordering were exercised separately by deterministic tests. A continuous graphical campaign, native macOS and subjective audio remain unverified.

| Area | Files |
| --- | --- |
| Movement and event identity | `Player.hpp/.cpp`, `GameplayEvent.hpp`, `StageGameplay.hpp/.cpp`, `BarrelHazards.cpp` |
| Tub bands | `ConveyorStage.hpp/.cpp`, `StageCombat.cpp`, `ConveyorBoard.cpp` |
| Run and persistence | `GameSession.hpp/.cpp`, new `HighScore.hpp/.cpp`, `Application.hpp/.cpp`, `DeveloperDemo.cpp` |
| HUD | `ArcadeUI.hpp/.cpp`, `ScorePopups.hpp` |
| Tests and build | New `RunScoringTests.cpp` and `HighScoreTests.cpp`. Updated the player, barrel, combat, conveyor board, elevator, Girder Climb, registry, session and popup tests, CMake and Git ignores |
