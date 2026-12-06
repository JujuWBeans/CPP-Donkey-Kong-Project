# Level integration

The level author owns placements, counts, routing, and stage-specific settings. The gameplay modules consume those records and implement movement, collisions, interactions, animation, and events. Put production stage definitions in the level module. `src/gameplay/MovementLabLayout.cpp` contains disposable lab data. `MovementLab.cpp` draws the lab geometry.

| To author | Supply |
| --- | --- |
| Platforms and ladders | `LevelGeometry`. Platform endpoints run left to right. A slope uses the same geometry as a flat platform with different endpoint heights. Keep vector indices stable during a run. |
| Mario starts and Pauline | `StageMarkers::playerStarts` and `paulineAnchors` in `include/levels/StageMarkers.hpp`. Select one active Mario start before `Player::reset`. With no selected start, the coordinator omits the playable actor. Pauline anchors are placement data for a future presenter or goal system. |
| Throwers and barrel routes | `BarrelCourse::throwers` and `routing` in `include/gameplay/BarrelHazards.hpp`. Each thrower has a feet anchor, release contact, initial direction, and optional target oil drum for its blue opener. Use `spawnAt` for placed barrels that need no thrower. |
| Oil drums | `BarrelCourse::oilDrums`. Each rectangle is a barrel destination and has independent ignition state. |
| Fireball starts and hammer pickups | `CombatCourse::fireballSpawns` and `hammerCenters` in `include/gameplay/StageCombat.hpp`. Fireball starts use supported feet positions and initial directions. Hammer pickups use center coordinates. |
| Future collectibles and hazards | Stage-owned `StageMarkers::collectibles` and `hazards` records carry a kind and an anchor. Future controllers decide what each kind does. These records are placement data. |

Empty vectors are valid. Counts come from the vectors. The coordinator chooses when to spawn from any configured fireball start and tells the barrel scheduler whether automatic releases are active. Set `HazardConfig` and `CombatConfig` when constructing the systems for a stage. They set such values as cadence, maximum active barrels, fireball speed and population, hammer duration, and safe fall distance.

## Ladders

An ordinary ladder uses `{centerX, width, topY, bottomY}`. Compute the ends from the corresponding platform surfaces with `heightAt(centerX)`. For a broken ladder that Mario cannot use, set `playerClimbable = false` and `complete = false`. Add its index to `routing.eligibleLadders` and set `barrelPathOnIncomplete = true` only when barrels have an intended supported exit. List the indices fireballs may use in `fireballLadders`. The current fireball controller requires complete ladders.

The upper-right lab ladder is index 2 at X = 160. Phase 2B added it to exercise the independent barrel path on broken ladders. It is deliberately drawn halfway down. Its collision endpoints meet the two slopes, Mario is blocked from either end, and an eligible barrel can descend and resume the authored lower route. The integration test uses the actual lab fixture.

## Example configuration

This small configuration shows two emitters, two drums, multiple starts, and an oil policy chosen by the stage. The second drum lights and consumes barrels without producing an enemy.

```cpp
#include "gameplay/StageCombat.hpp"
#include "levels/StageMarkers.hpp"

void configureExample() {
    LevelGeometry level{{0, 0, 224, 256}, {},
                        {{{12, 224}, {212, 224}}, {{12, 140}, {212, 140}}},
                        {{50, 10, 140, 224}, {160, 10, 140, 224, false, false, true}}};

    const StageMarkers markers{{{30, 224}, {75, 224}}, {{195, 140}}, {}, {}};
    Player player;
    if (markers.selectPlayerStart(level, 0)) {
        player.reset(level);
    }

    const BarrelCourse barrelCourse{
        {{{30, 140}, {45, 140}, 1, 0}, {{180, 140}, {170, 140}, -1}},
        {{0, 1}, {1, -1}},
        {{40, 208, 12, 16}, {165, 208, 12, 16}}
    };
    const CombatCourse combatCourse{
        {{{65, 224}, 1}, {{155, 224}, -1}},
        {0},
        {{95, 216}, {130, 132}},
        {0, std::nullopt}
    };

    HazardConfig barrelConfig;
    barrelConfig.maxActive = 6;
    CombatConfig combatConfig;
    combatConfig.maxFireballs = 3;
    BarrelHazards barrels(barrelConfig);
    StageCombat combat(combatConfig);
    barrels.reset(barrelCourse);
    combat.reset(combatCourse, barrelCourse);

    std::vector<GameplayEvent> events;
    combat.spawnFireball(level, events, 1); // Coordinator-selected spawn, independent of oil.
    // Tick loop: clear events, then update once and consume the resulting facts.
    events.clear();
    combat.update(player, barrels, level, barrelCourse, {}, {}, 1.0 / 60.0, events);
}
```

For a different stage, leave `oilFireballSpawns` empty or put `std::nullopt` at a drum's index. Blue barrels still ignite that drum. A stage with no drums uses ordinary contextual barrel steering. For a custom oil/steering policy, set `steerUsingOilState = false` and supply `HazardInput::oilLit` each tick. With the default policy, any lit drum ends the stage-wide unlit steering override. If a barrel's sweep intersects multiple drum rectangles in one tick, declaration order resolves the destination. Keep drum hitboxes separate for ordinary play.

## Events and reset

Call `barrels.reset(barrelCourse)` and `combat.reset(combatCourse, barrelCourse)` on stage load or when replacing placement data. Reset the player separately with the selected start. Emitters and drums use placement indices scoped to that stage. `GameplayEvent::placementIndex` identifies the emitter in `BarrelSpawned`, drum in `BlueBarrelReachedOil` or `OilDrumIgnited`, and configured start in `FireballSpawned`. `barrelId` and `entityId` identify runtime instances. Consume scoring facts and choose respawn or game over in the coordinator. [Event table](DESIGN.md#gameplay-events-and-coordination)
