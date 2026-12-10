# Level integration

The level author owns placements, counts, routing, and stage-specific settings. The gameplay modules consume those records and implement movement, collisions, interactions, animation, and events. Put production stage definitions in the level module. `src/gameplay/MovementLabLayout.cpp` contains disposable lab data. `MovementLab.cpp` draws the lab geometry.

| To author | Supply |
| --- | --- |
| Platforms and ladders | `LevelGeometry`. Platform endpoints run left to right. A slope uses the same geometry as a flat platform with different endpoint heights. Keep vector indices stable during a run. |
| Mario starts, rescue actors, and goals | Choose a Mario start from `StageMarkers::playerStarts`. `paulineAnchors` places the original rescue actors. Each `StageGoal` supplies a feet region and optional support surface and top-of-ladder exit requirement. |
| Throwers and barrel routes | `BarrelCourse::throwers` and `routing` in `include/gameplay/BarrelHazards.hpp`. Each thrower has a feet anchor, release contact, initial direction, and optional target oil drum for its blue opener. Use `spawnAt` for placed barrels that need no thrower. |
| Oil drums | `BarrelCourse::oilDrums` supplies fixture rectangles even on stages without barrels. `CombatCourse::oilRules` optionally gives each indexed drum an initial state and a lethal flame region. |
| Fireball starts and hammer pickups | `CombatCourse::fireballSpawns` and `hammerCenters` in `include/gameplay/StageCombat.hpp`. Fireball starts use supported feet positions and initial directions. Hammer pickups use center coordinates. |
| Collectibles and future hazards | `StageMarkers::collectibles` accepts typed purse, parasol, and hat placements with optional pickup boxes. Future hazard markers carry a kind and anchor for their eventual controllers. |

Empty vectors are valid. Counts come from the vectors. The coordinator chooses when to spawn from any configured fireball start and tells the barrel scheduler whether automatic releases are active. Set `HazardConfig` and `CombatConfig` when constructing the systems for a stage. They set such values as cadence, maximum active barrels, fireball speed and population, hammer duration, and safe fall distance.

## Ladders

An ordinary ladder uses `{centerX, width, topY, bottomY}`. Compute the ends from the corresponding platform surfaces with `heightAt(centerX)`. For a broken ladder that Mario cannot use, set `playerClimbable = false` and `complete = false`. A climbable permanent break uses `complete = false` and `playerClimbable = true`. Mario can enter its lower stub from below, wait or turn back. Set `visibleTopY` between the two platform endpoints to choose the stub's tip. The midpoint is the default. For example, `Ladder{60, 10, 96, 160, true, false, false, 137}` draws and climbs the lower section from Y = 160 to Y = 137. Add its index to `routing.eligibleLadders` and set `barrelPathOnIncomplete = true` only when barrels have an intended supported exit. List the indices fireballs may use in `fireballLadders`. The fireball controller requires complete connections.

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

## Conveyor configuration

Author platform footprints and the two full ladder endpoints in `LevelGeometry`. Pass an optional `ConveyorCourse` to the same `StageGameplay::reset` call used by the ramp stage. The following small example assumes platforms 0 and 1 are joined horizontal surfaces, platform 2 is an upper belt that contains X = 70–140, and ladder 0 connects the lower and upper surfaces. Supply the indicated coordinates at the heights of your actual platforms.

```cpp
ConveyorCourse factory;
factory.belts = {{0, 18, 1, 3.0}, {1, 24, 1, 3.0}, {2, 14, -1, 3.0}};
factory.ladders = {{0, 18, 28, 3.0, 1.0, 0.0, true}};
factory.tubRoutes = {{{0, 1}, {{{172, 173, 12, 7}, 0}}}};
factory.tubSpawns = {{0, 0, 40, 1.0, 3.5, 1}};
factory.maxTubs = 4;
factory.kong = ConveyorKongPlacement{2, 100, 70, 140, 3.0, 0.5, 0.0};

BarrelCourse objects;
objects.oilDrums = {{171, 165, 14, 15}};
CombatCourse combat;
combat.oilRules = {{true, Rect{174, 158, 8, 9}}};
combat.hammerCenters = {{95, 170}};
combat.fireballSpawns = {{{152, 180}, -1}};
combat.fireballLadders = {0};
combat.timedFireballs = {{0, 5.0, 9.0, 0}};

game.reset(level, objects, combat, markers, events, factory);
const auto& liveLevel = game.conveyors().geometry(level);
```

- A belt references one horizontal platform. `speed` is a nonnegative magnitude in logical pixels per second, `direction` is `-1` or `1`, and `reverseEvery` is the time between flips in seconds. Use zero for fixed direction and `active = false` for a stationary walkable belt. Use matching periods and `phaseOffset` values to synchronize belts on the shared stage clock. Initial directions may differ. Leave the live `surfaceVelocity` field at its default in authored surfaces.
- A dynamic ladder references a complete ladder. Set the shortened length, travel speed, extended and retracted dwell times, clock offset, and initial end of the cycle. Use matching cycle lengths and offsets to synchronize multiple ladders. To line up a chest beat with a reversal or retraction, use compatible periods and offsets. Leave `visibleTopY` empty on authored dynamic ladders. The conveyor runtime writes the live extension.
- A tub spawn names the route, starting platform index, X, initial delay, time between successful spawns, and allowed belt direction. Direction zero accepts either sign. A blocked point waits for a clear hitbox, valid running direction, and available population slot. A route lists its belt sections left to right with matching endpoints. Tubs wait at a seam if the next belt cannot carry them in the same direction. They leave open ends or a destination rectangle. Give the rectangle an optional drum index to trigger a consumption effect. Place spawns and destinations on the playable footprint.
- The optional `ConveyorKongPlacement` selects conveyor behavior and disables barrel release for the stage. Author his upper platform, center bounds, starting X, beat interval, beat duration, and offset. Set `beatEvery` to zero for ride-only behavior. In the existing departure cue use `SequenceTravel{0, destination, carryOffset}` for conveyor Kong. Supply the exit rule through `StageMarkers::goals` and decide the next stage in the coordinator.
- `TimedFireballSpawn` supplies the spawn index, first delay, repeat interval, and an optional drum that must be burning for the timer to run. Use a zero interval for a one-shot, leave the vector empty for manual or blue-barrel-only spawning, and set `CombatConfig::maxFireballs` for the stage population cap. Tub consumption is independent of these timers. Omit `lethalFlame` for decor-only drums. Supply one `oilRules` entry per drum that needs custom behavior, in the same order as the placements.
- During rendering read `liveLevel` each frame, as a fresh reference after reset. Use its `accessibleTopY()` and `connected()` for custom ladders or call `drawRetractableLadders`. `ConveyorSprites.hpp` also exposes the conveyor visuals and moving character. During a character cue pass `game.objectives().sequence().throwerFeet(0)` to `drawConveyorKong`. `F6` in the existing application opens the independent developer fixture in `ConveyorLabLayout.cpp`.

## Elevator configuration

For New Game, return an immutable `LevelDefinition` with `geometry`, `elevators`, `combat`, `markers`, `music`, and `completion`, then register it in `src/levels/NewGameLevels.cpp`. `LevelDefinition::load` forwards the data to `StageGameplay::reset`. Its optional `environment` defaults to the girder artwork. Hoist Yard selects its own backdrop and construction art using `StageEnvironment::HoistYard`. [Working production provider](../src/levels/ElevatorBoard.cpp)

Define stationary ledges and ladder endpoints in `LevelGeometry`. The elevator course appends moving platforms to the live geometry while keeping authored platform indices stable. This example shows a single shaft and a left-to-right spring path for callers that directly load a stage.

```cpp
ElevatorCourse liftCourse;
liftCourse.shafts.push_back({64, 24, 5, 80, 224, 48, -1, 3, 48, 12, true, true});
liftCourse.lethalRegions = {{0, 238, 224, 18}};
liftCourse.kong = ElevatorKongPlacement{{174, 100}, -1};
liftCourse.seed = 3155;
liftCourse.maxSprings = 4;

SpringPlacement spring;
spring.origin = {104, 100};
spring.direction = 1;
spring.minOffset = 0;
spring.maxOffset = 18;
spring.retireX = 191;
spring.removalY = 246;
spring.intervals = {2.1, 1.95, 1.8, 1.65, 1.5};
liftCourse.springs = {spring};

BarrelCourse barrels;
CombatCourse combat;
combat.fireballSpawns = {{{108, 158}, -1}}; // Feet on an authored stationary ledge.
combat.fireballLadders = {0};
combat.timedFireballs = {{0, 3.0, 0.0}};

game.reset(level, barrels, combat, markers, events, {}, liftCourse);
const auto& live = game.geometry(level);
```

- Each `ElevatorShaft` defines left X, width, rendered platform thickness, top and bottom heights, speed, direction, simultaneous platform count, spacing, phase distance from the entry, circulation, and whether riding to retirement is immediately lethal. Negative direction rises. Use `spacing = 0` to evenly divide the shaft. For a circulating shaft, `count × spacing` must match the travel distance. Each platform must fit within a spacing slot. For a noncirculating shaft with explicit spacing, every starting deck must fit within the travel range.
- `ElevatorStage::platforms()` supplies each runtime slot's shaft and surface index. The indexed surface publishes `elevator->id`, `previousY`, `active`, and `recycled` along with its current endpoints. `Player::supportingElevator()` identifies the rider's support. An ID identifies a slot within the attempt. A recycled slot cannot carry or catch a player on the tick it wraps, and a retired slot is inactive. Read `game.geometry(level)` again after each reset. `drawElevatorStage` provides optional device and hazard artwork for the level renderer.
- Spring origins and extents are level data. Positive offsets follow the spring's travel direction. `speed`, `bounceHeight`, `bouncePeriod`, `retireSpeed`, `firstDelay`, and five `intervals` tune each spawner. A nonpositive interval disables release at the corresponding difficulty. The active cap applies across all spawners. Use the same `seed` to replay identical inputs or supply a different seed per attempt. At the route boundary a spring finishes its bounce and then drops to `removalY`.
- Keep `hammerCenters` and ordinary barrel placements empty for an arcade-style elevator stage. The elevator Kong option uses a stationary pose cycle and disables barrel release. Springs run on independent timers. The existing timed fireball policy works without oil, and fireball spawns and ladders use fixed ledges. Keep collectible and rescue anchors in `StageMarkers`. Route a goal into the existing cue using `SequenceTravel{0, destination, carryOffset}` for elevator Kong.

## Rivet configuration

Author each removable bridge as a separate flat platform segment between the adjacent ledges. A continuous strip behind the removable segment would fill the gap and is rejected. Keep surface indices stable, use distinct rivet platform indices, and use `StageGameplay::geometry(level)` for both physics consumers and rendering. The example assumes platform 1 is a flat removable bridge at Y = 170, platform 4 is the upper support marked for collapse, and the two Firefox feet have fixed support.

```cpp
RivetCourse rivetCourse;
rivetCourse.rivets = {{1, Rect{88, 168, 10, 4}, true}};
rivetCourse.firefoxes.spawns = {{{36, 170}, SpawnSide::Left, 1},
                               {{181, 126}, SpawnSide::Right, -1}};
rivetCourse.firefoxes.ladders = {0};
rivetCourse.firefoxes.firstDelay = 1.5;
rivetCourse.firefoxes.maxActive = 5;
rivetCourse.firefoxes.respawnDelay = 2.4;
rivetCourse.kong = RivetKongPlacement{{172, 88}, -1, Rect{163, 65, 18, 23}, Rect{145, 56, 18, 16}};
rivetCourse.collapseSurfaces = {4};
const KongDefeatCue defeat{0, {172, 231}, {142, 88}, {130, 88}};

BarrelCourse barrels;
CombatCourse combat;
combat.hammerCenters = {{55, 158}};
game.reset(level, barrels, combat, markers, events, {}, {}, rivetCourse);

// In the coordinator, consume the events from each update once.
for (const auto& event : events) {
    if (event.type == GameplayEventType::RequiredRivetsCleared) {
        game.startRivetDefeat(defeat);
    }
}
```

- Omit `interaction` to use the bridge width and a small band around its top. Counts and placement order come from the rivet list. Set `required = false` for a removable bridge that does not count toward completion. The runtime reports `rivets().size()`, `removed()`, `requiredRemaining()`, and `completed()`.
- Configure the starting Firefox count, cap, first delay, interval, respawn delay, difficulty reduction, and seed in `FirefoxCourse`. Spawns must be supported, fit inside the playfield, and lie clear of the player and other enemies. The authored side distinguishes spawn pools. The exact midpoint selects Left, and an unavailable pool waits. Set a zero interval for initial enemies and replacements only. `motion` and `ladders` configure contextual walking and climbing separately from ordinary fireballs.
- Kong's feet and optional lethal and jump-proximity rectangles are authored. Place Pauline with `StageMarkers::paulineAnchors` and use her placement index in the defeat cue. Omit ordinary region goals when completing by rivets. Pass `collapseSurfaces` so the live geometry drops the selected girders at the cue's fall phase. Use the cue's phase and character anchors to draw the presentation. The coordinator chooses the stage and difficulty after completion.
- A standard reset restores platform geometry, rivets, Foxes and respawns, hammer and pickups, collectibles, character state, and event batch. Use `RivetReset::PreserveRemoved` only for an explicitly chosen retry of the same authored stage before victory. This preserves removed rivets and their gaps while resetting other attempt-local state. A new stage, restart, new cycle, or full reset uses `RestoreAll`, with the coordinator supplying the chosen layout and difficulty.

## Events and reset

Call `StageGameplay::reset` after the coordinator selects a start and whenever it reloads or replaces a stage. It restores placement-driven state and replaces the current event batch with `PlayerReset`. Emitters and drums use placement indices scoped to that stage. `GameplayEvent::placementIndex` identifies the emitter in `BarrelSpawned`, drum in `BlueBarrelReachedOil` or `OilDrumIgnited`, configured start in `FireballSpawned`, and placement in `ItemCollected` or `StageGoalReached`. `barrelId` and `entityId` identify runtime instances. [Event table](DESIGN.md#gameplay-events-and-coordination)

For cement tubs, `entityId` identifies the tub for the current attempt. `CementTubSpawned` carries its spawn placement index, and `CementTubConsumed` carries its destination drum index. Award any clearance through `PlayerJumpedOverCementTub` after safe landing. Destruction uses `HazardDestroyedByHammer` with `HazardKind::CementTub`. For `PlayerDeathStarted` and `PlayerDeathAnimationCompleted`, cement-tub deaths carry the entity ID and oil-flame deaths carry the drum placement index. Reset discards old tub IDs, pending credits, and timer state. Consume each tick's event batch once.

`SpringSpawned`, `SpringRemoved`, and `PlayerJumpedOverSpring` carry the spring's attempt-local ID, location, and spawner placement index. The clearance event arrives after a safe landing. `PlayerDeathStarted` and `PlayerDeathAnimationCompleted` identify a spring or elevator slot via `entityId`, or a lethal region via `placementIndex`. An animated platform's normal wrap needs no event. Read its live state for effects or diagnostics. Pause, death, and presentation freeze lift and spring motion.

`RivetRemoved` identifies the rivet by placement index, and `RequiredRivetsCleared` identifies the final required placement. Combat resolves first, so a lethal contact on the same tick prevents both removal and victory. `FirefoxSpawned` carries its entity ID and spawn placement. `HazardDestroyedByHammer` and `PlayerJumpedOverFirefox` use the Firefox kind and entity ID. `PlayerJumpedNearKong` reports one safe proximity jump. `CharacterSequenceCompleted` uses `CharacterSequenceKind::KongDefeat` when the reunion timeline finishes.

## Production coordinator handoff

1. Supply the production geometry, routes, markers, combat placements, internal difficulty, and environment art. For the Ramp Stage, leave ordinary collectibles empty. Use a grounded region and supporting surface or an explicit upward ladder exit for its goal.
2. Feed the same `StageGameplay` object one fixed tick at a time. Use `Active` for play and death animation, `Paused` to freeze all timers, and `Presentation` for character-only updates. Rendering can read the state in any mode.
3. Consume clearance, hammer destruction, and typed pickup events in scoring. Consume `PlayerDeathAnimationCompleted` once for the lives or respawn decision. Preserve score, remaining lives, and the selected stage in the coordinator while resetting attempt-local gameplay.
4. Consume `StageGoalReached` as a gameplay fact. Select a departure or final-rescue cue according to stage rules. Other completion rules can initiate the same sequences directly. Advance the stage after `CharacterSequenceCompleted` when the stage policy calls for it.
5. Route the normal application launch to the teammate stage provider and keep the lab as a developer entry point once production content is available. The current application exercises the same gameplay API with lab-authored metadata.
