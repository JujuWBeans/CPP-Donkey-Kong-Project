# New Game levels and the extra life

## Presentation explanation

“We separated the level's layout from the code that runs the game. A `LevelDefinition` stores platforms, ladders, spawn positions, collectibles, hazards, music and the completion objective. The first level is built in `GirderStage.cpp`. The application loads that data into our existing `StageGameplay` object, so movement, collisions and scoring are shared across levels.

“`NewGameLevels.cpp` contains a vector of level definitions in the order we want to play them. The session keeps the current level's index. When a level is cleared, Enter advances that index and loads the next definition. Score, remaining lives and the extra-life flag stay with the session. Death reloads the current level; starting a new game resets the whole run.

“Scoring uses gameplay events. Collectibles, barrel clearances and hammer kills send events to `GameSession`. Its private `addScore` method checks whether the total has reached 2,000. A Boolean records that the extra life has already been given, so the bonus happens only once per run.”

This uses **composition**: a level contains geometry, hazard courses and markers. Levels share the same runtime behavior. `std::vector` supplies the ordered level list; a zero-based index selects the current entry. No new subclass is needed just to change a layout.

## Where each part lives

| File | Responsibility |
| --- | --- |
| `include/ui/GameSession.hpp` | Score, lives, the one-time bonus flag and current level index |
| `include/levels/LevelDefinition.hpp` | Common data format and `load` method for every New Game level |
| `src/levels/GirderStage.cpp` | The authored platforms, ladder endpoints, pickups, hazards and rescue goal for level one |
| `src/levels/NewGameLevels.cpp` | Ordered list of levels played by New Game |
| `src/core/Application.cpp` | Menu routing, loading, retry, level completion and advancement |
| `src/ui/ArcadeUI.cpp` | Up to four life icons and the Next Level / Play Again prompt |

## How the bonus works

All supported point awards call `addScore`. The threshold check uses `>=`, so a total of 1,500 followed by an 800-point kill still earns the bonus:

```cpp
if (!extraLifeAwarded_ && score_ >= 2000) {
    ++lives_;
    extraLifeAwarded_ = true;
}
```

Only `reset()` clears `extraLifeAwarded_`. `beginLife()` clears the death guard without clearing the bonus flag. Advancing a level also preserves that flag. Mario can earn one extra life in each fresh run, for a maximum of four remaining lives. If he has two lives when he earns it, he goes to three. There are no additional bonuses at 4,000 or 6,000 points. Picking up a hammer still awards zero points.

## Adding another level

1. Copy `src/levels/GirderStage.cpp` to a new source file, such as `src/levels/WarehouseStage.cpp`. Give its factory a new name, such as `warehouseStage()`, and declare it in `include/levels/WarehouseStage.hpp`, returning `const LevelDefinition&`. The existing girder source and header are complete starting examples.
2. Edit the new definition's name and layout data. Keep coordinates within the 224 × 256 logical playfield and leave room above the stage for the HUD. Set ladder endpoints using each adjoining platform's `heightAt(x)`. Update platform indices in barrel routing and goals when you change the platform list. Set a supported player spawn, collectible locations, and a reachable completion goal. Keep rescue-actor indices consistent with `markers.paulineAnchors`.
3. Include the new header in `src/levels/NewGameLevels.cpp` and append its factory to the vector:

```cpp
#include "levels/GirderStage.hpp"
#include "levels/WarehouseStage.hpp"

const std::vector<LevelDefinition>& newGameLevels() {
    static const std::vector<LevelDefinition> levels{
        girderStage(),
        warehouseStage(),
    };
    return levels;
}
```

4. Add `src/levels/WarehouseStage.cpp` to the existing `add_library(arcade_gameplay STATIC ...)` source list in `CMakeLists.txt`. No menu option or new condition in the game loop is needed. Build normally with `cmake --build build`.
5. Run `ctest --test-dir build --output-on-failure`, then play through the entire new route. The `new_game_levels` suite automatically checks every registered definition's configuration and completion cue. Add a traversal test for each new layout, following `tests/GirderStageTests.cpp`; configuration validation alone cannot prove a route is playable with hazards.

The list currently contains the girder level only. Adding another entry enables Next Level on the first completion screen. The final entry offers Play Again, which starts a fresh run at level one. Restarting with R or after Game Over also starts a fresh run. Escape returns to the menu. Demo remains separate and keeps its F6/F7/F8 controls.

Optional conveyor, elevator and rivet course fields use their existing gameplay systems. Their renderers draw the configured objects automatically. Set `music` for the level's soundtrack. A rivet level also supplies `defeat` and the matching Kong/rescue placements so `RequiredRivetsCleared` can start its completion sequence. These fields provide the wiring; each new layout still needs its own authored data and playtesting.

## Validation

`UISessionTests.cpp` checks the exact 2,000-point threshold, overshooting it, only one award at higher scores, persistence after death and level changes, and eligibility after New Game. `NewGameLevelsTests.cpp` loads a second test definition, checks cleanup of old objects, preserves score/lives across advancement and retry, and prevents advancing beyond the final entry. The second test definition is a test fixture; it is not an additional playable level in the shipped list.
