# Level integration

The level author owns placements, counts, routing, and stage-specific settings. The gameplay modules consume those records and implement movement, collisions, interactions, animation, and events. Put production stage definitions in the level module. `src/gameplay/MovementLabLayout.cpp` contains disposable lab data. `MovementLab.cpp` draws the lab geometry.

| To author | Supply |
| --- | --- |
| Platforms and ladders | `LevelGeometry`. Platform endpoints run left to right. A slope uses the same geometry as a flat platform with different endpoint heights. Keep vector indices stable during a run. |
| Mario starts, rescue actors, and goals | Choose a Mario start from `StageMarkers::playerStarts`. `paulineAnchors` places the original rescue actors. Each `StageGoal` supplies a feet region and optional support surface and top-of-ladder exit requirement. |
| Throwers and barrel routes | `BarrelCourse::throwers` and `routing` in `include/gameplay/BarrelHazards.hpp`. Each thrower has a feet anchor, release contact, initial direction, and optional target oil drum for its blue opener. Use `spawnAt` for placed barrels that need no thrower. |
| Oil drums | `BarrelCourse::oilDrums`. Each rectangle is a barrel destination and has independent ignition state. |
| Fireball starts and hammer pickups | `CombatCourse::fireballSpawns` and `hammerCenters` in `include/gameplay/StageCombat.hpp`. Fireball starts use supported feet positions and initial directions. Hammer pickups use center coordinates. |
| Collectibles and future hazards | `StageMarkers::collectibles` accepts typed purse, parasol, and hat placements with optional pickup boxes. Future hazard markers carry a kind and anchor for their eventual controllers. |

Empty vectors are valid. Counts come from the vectors. The coordinator chooses when to spawn from any configured fireball start and tells the barrel scheduler whether automatic releases are active. Set `HazardConfig` and `CombatConfig` when constructing the systems for a stage. They set such values as cadence, maximum active barrels, fireball speed and population, hammer duration, and safe fall distance.

## Ladders

An ordinary ladder uses `{centerX, width, topY, bottomY}`. Compute the ends from the corresponding platform surfaces with `heightAt(centerX)`. For a broken ladder that Mario cannot use, set `playerClimbable = false` and `complete = false`. Add its index to `routing.eligibleLadders` and set `barrelPathOnIncomplete = true` only when barrels have an intended supported exit. List the indices fireballs may use in `fireballLadders`. The current fireball controller requires complete ladders.

The upper-right lab ladder is index 2 at X = 160. Phase 2B added it to exercise the independent barrel path on broken ladders. It is deliberately drawn halfway down. Its collision endpoints meet the two slopes, Mario is blocked from either end, and an eligible barrel can descend and resume the authored lower route. The integration test uses the actual lab fixture.

## Example configuration

This small configuration shows two emitters, two drums, multiple starts, and an oil policy chosen by the stage. The second drum lights and consumes barrels without producing an enemy.

```cpp
#include "gameplay/StageGameplay.hpp"
#include "levels/StageMarkers.hpp"

void configureExample() {
    LevelGeometry level{{0, 0, 224, 256}, {},
                        {{{12, 224}, {212, 224}}, {{12, 140}, {212, 140}}},
                        {{50, 10, 140, 224}, {160, 10, 140, 224, false, false, true}}};

    const StageMarkers markers{
        {{30, 224}, {75, 224}}, {{195, 140}}, {}, {}, {{{44, 139, 14, 3}, 1, 0}}
    };
    if (!markers.selectPlayerStart(level, 0)) {
        return;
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
    StageGameplay game({}, barrelConfig, combatConfig);
    std::vector<GameplayEvent> events;
    game.reset(level, barrelCourse, combatCourse, markers, events);
    // Deliver the reset event to the coordinator before clearing the next batch.
    events.clear();
    game.update(level, barrelCourse, {0, -1}, {}, 1.0 / 60.0, events);
    for (const auto& event : events) {
        if (event.type == GameplayEventType::StageGoalReached) {
            game.startSequence({CharacterSequenceKind::KongDeparture, 1.5, 0,
                                SequenceTravel{1, {185, 90}}}, barrelCourse);
        }
    }
}
```

For a different stage, leave `oilFireballSpawns` empty or put `std::nullopt` at a drum's index. Blue barrels still ignite that drum. A stage with no drums uses ordinary contextual barrel steering. For a custom oil/steering policy, set `steerUsingOilState = false` and supply `HazardInput::oilLit` each tick. With the default policy, any lit drum ends the stage-wide unlit steering override. If a barrel's sweep intersects multiple drum rectangles in one tick, declaration order resolves the destination. Keep drum hitboxes separate for ordinary play.

## Events and reset

Call `StageGameplay::reset` after the coordinator selects a start and whenever it reloads or replaces a stage. It restores placement-driven state and replaces the current event batch with `PlayerReset`. Emitters and drums use placement indices scoped to that stage. `GameplayEvent::placementIndex` identifies the emitter in `BarrelSpawned`, drum in `BlueBarrelReachedOil` or `OilDrumIgnited`, configured start in `FireballSpawned`, and placement in `ItemCollected` or `StageGoalReached`. `barrelId` and `entityId` identify runtime instances. [Event table](DESIGN.md#gameplay-events-and-coordination)

## Production coordinator handoff

1. Supply the production geometry, routes, markers, combat placements, internal difficulty, and environment art. For the Ramp Stage, leave ordinary collectibles empty. Use a grounded region and supporting surface or an explicit upward ladder exit for its goal.
2. Feed the same `StageGameplay` object one fixed tick at a time. Use `Active` for play and death animation, `Paused` to freeze all timers, and `Presentation` for character-only updates. Rendering can read the state in any mode.
3. Consume clearance, hammer destruction, and typed pickup events in scoring. Consume `PlayerDeathAnimationCompleted` once for the lives or respawn decision. Preserve score, remaining lives, and the selected stage in the coordinator while resetting attempt-local gameplay.
4. Consume `StageGoalReached` as a gameplay fact. Select a departure or final-rescue cue according to stage rules. Other completion rules can initiate the same sequences directly. Advance the stage after `CharacterSequenceCompleted` when the stage policy calls for it.
5. Route the normal application launch to the teammate stage provider and keep the lab as a developer entry point once production content is available. The current application exercises the same gameplay API with lab-authored metadata.
