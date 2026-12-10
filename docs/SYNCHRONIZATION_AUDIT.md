# Synchronization and integration audit

## Repository state

On December 10, 2026, the checkout started clean on `main`, tracking `origin/main` at `e1f3227`. There was no merge in progress and there were no unmerged index entries. GitHub compared the full local SHA with live `main` and returned identical. PR #20 merged both lines of work. Direct Git fetch could not write the protected local `FETCH_HEAD`, and a separate shell remote-read attempt could not resolve GitHub. The GitHub connector confirmed the live refs without changing the local checkout. [PR #20](https://github.com/JujuWBeans/CPP-Donkey-Kong-Project/pull/20) · [Live comparison](https://github.com/JujuWBeans/CPP-Donkey-Kong-Project/compare/e1f3227...main)

The two lines diverged at `3bbb14c`. The production-rivet line added `523f495`. The teammate line added `7f43f9f` and the merge `03f1c86`. The integration commit `f22d889` combined them before PR #20. Local `main` and its cached upstream were 0 ahead and 0 behind. The local feature ref and its cached upstream still pointed to `523f495`, four commits behind `main`. The live feature ref was at `f22d889`, one commit behind live `main`. Live `feature/conveyor-mechanics`, `feature/pause-menu`, `feature/ui-red-platforms`, and `feature/mac-compatibility` had zero commits unique to them. GitHub returned no open pull requests. [Combined feature history](https://github.com/JujuWBeans/CPP-Donkey-Kong-Project/commit/f22d889657fad7418cb8e4f943fc82ceb2640bb3)

## Overlap and resolutions

Both lines edited CMake, `Application.hpp` and `Application.cpp`, `Player.hpp`, the elevator renderer and provider, the shared level definition and registry, the Girder Climb configuration, ArcadeUI, the girder and elevator tests, and project documentation. The historical combined diff at `f22d889` lists CMake, `Application.hpp`, `Player.hpp`, `ArcadeUI.hpp`, `Application.cpp`, `GirderStage.cpp`, `ArcadeUI.cpp`, and `GirderStageTests.cpp`. The current corrections address the combined behavior.

| Area | What the merge left behind | Combined behavior |
| --- | --- | --- |
| Stage loading and rendering | The application called undeclared lab factories. The duplicate reset dispatch could load a fixture under a production title. The world rendered the campaign HUD over Demo and skipped its panels. | A shared active definition drives initialization, geometry, art, music and completion. Only the Elevator Lab varies its seed per retry. Demo retains its panel rendering and stage controls. |
| Score ownership | A successful score award created the teammate's popup, but Demo fed the same campaign consumer. | New Game uses `GameSession` and presents only accepted awards through `ScorePopups`. Demo runs the gameplay and audio events independently of campaign scores and lives. Both award and popup test suites remain. |
| Physics | The merged defaults changed walking to 48 px/s and gravity to 400 px/s², invalidating the measured cadence and established jump routes. | Restored 40 px/s sustained at 60 Hz and 480 px/s² gravity. The 60 px/s ordinary roll, ten occupied barrel slots, conditional releases and steering remain authoritative. |
| Ladder network | Both sets of additions were appended, including one same-column pair and several overlapping entries. The static steering list stopped at index 9. | Preserved all six girders, five original climbs and the teammate's ten alternatives. The near-identical second-to-third-deck climbs share X 148. The other conflicting additions have separate columns. All 19 ladder records feed eligible barrel routes. Fireballs use the 11 connected ladders. |
| Oil and barrel tests | The teammate's chance-routing test expected an already-burning drum. The merge also removed the live opener and seeded pressure regressions. | The blue opener ignites the configured drum and schedules its linked fireball. Ordinary throws then encounter the lit-oil steering gate. Production tests check ignition and reachability. Direct trials independently verify that broken ladders can admit or reject a barrel. The pressure regression is restored. |
| Registration and tests | Three production providers and the score-popup target survived. Registration tests validated each provider without checking identity collisions. | Stable and unique production identities are asserted. A test uses the same barrel provider in a later slot and confirms fresh stage state with persistent totals. |

## Production and responsibilities

| Board | Current status |
| --- | --- |
| Barrel | Girder Climb is registered. Automated checks cover the six girders, full and broken ladders, timing and seed comparisons, blue ignition, the linked fireball, pickups, rescue and reset. |
| Conveyor | The shared belt, tub, retractable ladder and combat runtime is present and tested. The Conveyor Lab runs at 30 logical px/s. No production definition or unique teammate branch supplies a board. |
| Elevator | Hoist Yard is registered. The full production-route test uses both lift directions, live hazards, pickups, death and retry, and a one-shot departure. |
| Rivets | Boltworks is registered. Its eight segments lose collision when removed. The production tests reach victory with automatic Firefoxes both enabled and disabled, including collapse, reunion, retry and cross-board cleanup. |

Developer 1 owns gameplay, the elevator and rivet production boards, character presentation and Demo. Developer 2 owns barrel and conveyor production design and the scoring, HUD, lives, bonus, difficulty and progression systems. The added barrel routes are within the previously agreed shared scope. The active New Game list remains Girder Climb → Hoist Yard → Boltworks with Enter to advance. Repeated providers are supported by the loader, and the US campaign schedule, displayed height and difficulty coordination remain to be connected. The absent 50m provider, opening, height interlude, bonus expiration, high scores and final scoring policies for rivets, Kong proximity and completion remain separate handoff items. Existing payouts, extra-life and ordinary death policies come from `GameSession`. [Ownership](COLLABORATION.md) · [Campaign acceptance table](INTEGRATION.md#stage-progression-acceptance)

## Validation

- The initial fresh Debug configuration reached compilation and failed in `Application::resetStage` on undeclared `elevatorLab` and `conveyorLab`. After the fix, separate Windows MSYS2 UCRT64 Debug and Release builds discovered and passed **18 of 18 CTest suites each**, using GCC 16.2.0 and Allegro 5.2.11. Explicit field initialization for the lab providers resolved the Debug initializer warnings and the optimized build's vector initialization warnings.
- The normal executable opened the production Girder Climb, awarded 500 for a real pickup, and displayed the teammate's +500 popup. It rejected Demo shortcuts in New Game. After returning from Demo, a new run showed zero score and three lives. Three controlled pit deaths led to Game Over, and Enter started a fresh run.
- Native Demo checks exercised the selector, both laboratory-to-production quick switches, production geometry and reported lift speed, the eight-rivet count, pause and single-step, the spawn panel and sprite viewer, difficulty selection, automatic spawning, a manual barrel and fireball, and return to New Game. The conveyor selection opened the laboratory.
- Separate fixed-tick replays through the native window used the production Hoist Yard and Boltworks providers. Hoist Yard reached Level Clear with 1,000 points and three lives. Boltworks reached Level Clear with 500 points, three lives, all eight rivets removed and the final reunion rendered. Each replay supplied its own board to the existing loader.
- The device smoke check passed and SHA-256 hashes of all 28 copied WAVs matched the tracked sources. The audio and lifecycle suites verified cue and stage transitions. The current platform build uses the existing Allegro dependencies and executable-relative asset path.

Native macOS validation, subjective audio review, and a human playthrough of the entire production sequence remain open. The repository is synchronized at its committed base. The combined game is **partially integrated** while the production conveyor and the remaining campaign and cinematic features are pending.

Test windows and replay helpers were closed after validation. The audit's separate build and temporary replay directory was removed. The regular development build and the captured screenshots were retained.

## Safe Git handoff

The corrections are uncommitted. To prepare them for review, preserve the working tree and use a dedicated branch.

```powershell
git status --short --branch
git fetch origin
git switch -c codex/synchronization-audit
git -c core.whitespace=cr-at-eol diff --check
```

Review the diff and run the documented build before staging and opening a pull request.
