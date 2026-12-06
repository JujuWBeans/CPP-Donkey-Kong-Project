# Design and integration contracts

## Application

`main` is the entry point and converts initialization failures into a terminal error and a nonzero exit. `Application` owns input and coordinates the hazard lab on the existing movement geometry. It starts in `MovementLab` and transitions to `Exiting` on Escape or a window close event.

Allegro places keyboard, display, and timer events into one queue. Key down sets a held bit and latches Space only on a new press. Key up clears the held bit. The next timer tick consumes the Space edge even if the key was released between ticks. Focus loss clears the held bits and pending jump. Arrow keys and WASD map to the same axes, with opposite directions canceling. Each timer event advances the player by a fixed 1/60 second. Once queued events are processed, a pending redraw presents the current state. Rendering only reads the simulation state.

Rendering draws on a 224 × 256 canvas and then presents it with nearest-neighbor sampling. The default client area is 672 × 768. The viewport uses the largest whole-number scale that fits and centers the canvas on a black backbuffer. If the client area is smaller than the canvas, the viewport uses a uniform fractional scale.

The header declares the `Application` interface and private state. Its implementation uses a scoped owner for the Allegro system and `std::unique_ptr` with Allegro destroy functions for display, bitmap, timer, and queue handles. Local destruction runs in reverse declaration order during normal exit and initialization failures. The scoped Allegro system owns the installed keyboard and global addon cleanup. An enum represents application state, a standard array represents key state, and the `const` render member keeps drawing separate from mutation.

## World geometry

Phase 1 implements the movement portion of this contract in `include/levels/LevelGeometry.hpp`. Both developers should review shared geometry changes together.

| Concept | Convention |
| --- | --- |
| Coordinates | Logical pixels. Origin is at the upper-left of the canvas, with +X right and +Y down. |
| Positions and velocities | Store world positions and sizes as floating-point logical pixels and velocities in pixels per second. Use seconds for time and a 1/60-second simulation step. Round interpolated or fractional positions for pixel-aligned drawing only. |
| Hitboxes | Use axis-aligned rectangles with top-left position, positive width and height, and exclusive right and bottom edges. Edge-only contact is a collision-surface test, separate from area overlap. |
| Character dimensions | Start the Phase 1 player prototype at a 12 × 16 logical-pixel collision box. The player owns the collision dimensions and sprite offsets. Align standing feet to the level's top surface. Agree other dimensions when their objects are implemented. |
| Platform surface | A walkable top surface uses endpoints ordered left to right with distinct X coordinates. For a slope, interpolate the top Y between endpoints at the horizontal contact point. Flat platforms use equal endpoint Ys. |
| Ladders | Define center X, climbable width, and top and bottom Y. Optional flags distinguish player access, completeness, and an approved barrel path on an incomplete ladder. Existing four-field ladders default to complete and player-climbable. |
| Spawns | The level publishes logical spawn anchors. Player spawn uses the bottom-center of the hitbox so the feet can align to a surface. Each other spawned object documents its anchor. |
| Goals | The level owns goal areas and their completion prerequisites. The coordinator supplies the player's bounds and relevant stage progress to the level when evaluating completion. |

The level provides read-only views of its current platforms, ladders, and spawn through a const reference to `LevelGeometry`. The level can publish goals separately to the coordinator when progression is introduced. Keep surface geometry independent of sprite art. Moving platforms and conveyors will need a future extension for current endpoints and per-surface displacement or velocity.

## Player controller

`Player` is ordinary C++ with no Allegro dependency. It owns the configuration, feet position, velocity, facing, movement state, ladder index and animation time. `Application` translates Allegro keys into a plain `PlayerInput` struct. `PlayerSprite.cpp` reads the player through const accessors.

### Tuning

The defaults approximate compact arcade movement. They were chosen for this project and are not measured 1981 arcade values. Construct a `Player` with a `PlayerConfig` to try new values.

| `PlayerConfig` field | Default | Effect |
| --- | ---: | --- |
| `walkSpeed` | 56 px/s | Ground pace and horizontal carry when walking off an edge |
| `jumpHorizontalSpeed` | 56 px/s | Committed horizontal speed of a directional jump |
| `jumpSpeed` | 116 px/s | Magnitude of the upward velocity at launch |
| `gravity` | 480 px/s² | Downward velocity added per second |
| `maxFallSpeed` | 160 px/s | Cap on downward speed |
| `climbSpeed` | 42 px/s | Vertical movement on ladders |
| `ladderAlignSpeed` | 48 px/s | Horizontal centering speed on ladder entry |

### Walking, jumping, and collision

1. Start in `Player::move`. Supported feet allow a jump, ladder entry, or walking in that priority order. Walking requests `direction × walkSpeed × seconds` horizontally. `followSurface` interpolates height as `left.y + (x - left.x) / (right.x - left.x) × (right.y - left.y)`. At an endpoint it continues only onto a surface that extends in the travel direction at the same height. The remaining part of a tick becomes airborne time if the player walks past an unsupported edge.
2. Read `moveInAir`. A jump sets `vy = -jumpSpeed`. Each tick applies `vy = min(vy + gravity × seconds, maxFallSpeed)`, then moves by velocity times the tick. Ground input at takeoff sets horizontal jump speed, with zero speed for a vertical jump. An edge fall carries the walking speed. Both keep their initial horizontal motion in flight until landing or a side boundary. The default jump reaches about 13 logical pixels above its start.
3. Trace `firstLanding`. For each platform, subtract surface Y from foot Y at the start and end of the tick. The difference is linear, so the crossing fraction is `-startGap / (endGap - startGap)`. A hit must occur over the segment and be crossed from above while descending. When several segments qualify, use the earliest hit and place the feet at its exact height. Platforms are one-way. Passing through from below or touching a side has no platform collision response. Side playfield limits account for half the hitbox width, and the ceiling accounts for hitbox height.

Idle and Walking are grounded states. Takeoff enters Jumping, and the apex or stepping off an edge enters Falling. Landing clears velocity and returns to Idle, with walking available on the next tick. The lab coordinator resets the player after the hitbox drops entirely below the playfield.

### Ladders and animation

Grounded feet must be within half the ladder width of center and able to follow a continuous surface to the source endpoint. Up enters at the bottom and Down at the top. The player centers at a limited speed along that surface, then climbs vertically with gravity suspended. Releasing the key holds position. Horizontal input and jump have no effect in Climbing. At an endpoint with supporting surface, the player returns to Idle. At an unsupported endpoint, the player stays on the ladder and can reverse.

The original character uses a 14 × 16 pixel palette grid with transparent dots. The side views share a red lamp cap and mustached profile. Walking cycles through three poses, jumping tucks the legs, and falling extends the boots. The rear-facing climb alternates reaches during vertical movement and holds its frame during lateral centering and pauses. Side views mirror with facing. Every frame draws at the same rounded foot anchor and leaves the 12 × 16 physics hitbox independent. F3 draws from the actual hitbox and unrounded feet. The guides distinguish grounded from unsupported states, and the title identifies the specific state.

### Connecting a production level

1. Build a persistent `LevelGeometry` with a logical `playfield` rectangle, one bottom-center `playerSpawn`, a vector of ordered platform segments, and a vector of ladders. The playfield must fit the 12 × 16 player. Keep spawn and dismount points within the playable bounds. Put `playerSpawn.y` on a platform to start grounded.
2. Store each walkable surface's endpoints from left to right with distinct X values. Segments meant to join need a common endpoint. For a ladder into a slope, compute `topY` or `bottomY` with `heightAt(ladder.centerX)` on the adjoining surface. Use `topY < bottomY` and a positive width. Keep the ladder vector's order and contents stable during traversal and call `reset` when changing levels.
3. Replace the `movementLab()` geometry provider and `drawMovementLab()` call in the coordinator with the production level's geometry and art. Call `player.reset(level)` on spawn. On each tick call `player.update(input, level, seconds)`. Read `hitbox()`, `feet()`, `velocity()`, `grounded()`, and `state()` for game rules and debugging.

Teammate review should cover the new header, the feet anchor, endpoint matching, and the coordinator calls. The current lab files are isolated under gameplay. Read `tests/PlayerTests.cpp` alongside `Player.cpp`. Try changing one tuning value and explaining its effect on the corresponding test. A good student follow-up is to add a landing case for a new production slope or a ladder at a shared endpoint.

## Barrel hazards

`BarrelThrower` is a stationary, fixed-step state machine with idle, idle variation, preparation, hold, release, and recovery poses. It reports a release only on the transition from hold to release. Its original palette sprites are drawn around a fixed feet anchor. The held sprite sits near the supplied release contact, and the new barrel starts at that contact. `BarrelHazards` owns the seeded RNG, thrower, active barrel vector, and contact and clearance tracking. It waits for available capacity before starting the next preparation, erases barrels after they fully leave the side or bottom of the playfield, and pauses hazard simulation when disabled. The coordinator may pause or skip updates for an inactive gameplay state.

### Tuning

| Setting | Default |
| --- | --- |
| Initial release delay and interval range | 3.1 s first release, then 2.85–3.20 s between releases with capacity available, plus fixed-tick rounding |
| Preparation, hold, release, recovery | 0.40, 0.30, 0.18, 0.34 s |
| Maximum active barrels | 4 |
| Rolling pace and bounds | 43 px/s on flat ground, clamped to 30–62 px/s |
| Slope speed adjustment | Add 28 px/s × the slope grade measured in the rolling direction |
| Falling parameters | Horizontal drift 10 px/s, gravity 330 px/s², maximum fall speed 142 px/s |
| Ladder parameters | 54 px/s descent, ±2 px lateral alignment, 1 px effective-height tolerance |
| Landing | 0.05 s settling pause. A route's per-platform direction takes precedence over the edge-reversal default. |
| Throws | 150 px/s down. Wooden wild drops choose −22, 0, or +22 px/s horizontal drift at release. |
| Clearance limit and random seed | At most 10 px between the player's feet and barrel top at the crossing, seed 3150 |

Set `HazardConfig` when constructing the system. Supply positive movement speeds and phase durations, ordered speed and interval bounds, and nonnegative tolerances. The default opening release is a blue drop when the course supplies an oil drum. Later automatic release 8 and its multiples are blue rollers; every 7th, 6th, or 5th release is a wooden wild drop at low, middle, or high difficulty, with blue taking precedence if both are due. Zero disables the corresponding periodic release. Difficulty leaves speeds and cadence unchanged. Separate seeded streams drive timing, steering, and wild drift, so individual ladder decisions cannot change the release cadence or wild paths. The same seed and tick inputs replay on the same standard library. The timing distribution can vary between libraries.

### Rolling, falling, and ladders

1. Both player and barrel use `SurfaceCollision` to follow connected segments and find the earliest landing. The barrel's contact is the bottom center of its 8 × 7 hitbox, inset from the 10 × 8 art on the sides and top. Rolling uses the current slope grade and a signed horizontal step. Connected slopes share a contact height at their seam.
2. At an unsupported edge, the barrel spends the rest of that tick falling with limited horizontal drift. The sweep compares contact against the platform line and lands at the earliest downward crossing. The barrel settles briefly. It then follows the authored direction for that surface when supplied, or the configured edge-reversal rule. The lab's short left drop needs the small drift to reach the lower floor.
3. Ladders are eligible by index. A rolling barrel evaluates each center crossing once in travel order. The top must be on the connected route, and the bottom must support further rolling. An incomplete ladder also needs explicit `barrelPathOnIncomplete` permission. A selected barrel stays committed to the descent. It resumes rolling on the landing route.
4. Barrel color and trajectory are independent. Ordinary rolling and falling preserve the surface rules. A thrown barrel follows a release-time downward path through girders. The opening blue trajectory is aimed at the supplied drum. The drum consumes arriving barrels and reports an event for blue arrivals. The coordinator decides what the event does.
5. Rolling frames follow signed distance, free fall holds the last rolling pose, and ladders use an upright sprite. Thrown barrels cycle while dropping. All frames share the collision anchor.

### Steering order and arcade research

Hodges’ published routine analysis shows the unlit-oil override, the height exclusion, a four-bucket difficulty gate, a live joystick direction check, and a secondary random check. The published transcript's mask confirms four buckets despite an inconsistent pseudocode annotation. The later U.S. revision is the reference for this phase. The level geometry, sprites, and C++ here are original. [Hodges analysis as reproduced by the Arcade Museum forum](https://forums.arcade-museum.com/threads/are-the-barrels-in-donkey-kong-programmed-to-try-and-kill-you.521894/page-2) · [Atari Compendium revision notes](https://www.ataricompendium.com/game_library/easter_eggs/arcade/arcadedonkeykong.html)

Phase 2B applies the following rules at each reachable ladder entrance:

1. Reject invalid entrances. An eligible barrel takes the ladder while oil is unlit.
2. With oil lit, skip the ladder when the player's feet are above or within 1 logical pixel below the barrel's contact height.
3. Draw one byte from the seeded engine. A two-bit bucket passes with probability 25%, 50%, 50%, 75%, or 75% at difficulty 1 through 5.
4. If the gate passed, descend for alignment within 2 logical pixels or input toward the entrance. Otherwise another pair of bits from that byte gives a conditional 25% fallback. This yields overall unaligned neutral/away odds of 6.25%, 12.5%, 12.5%, 18.75%, and 18.75%.

The current input axis applies while walking, jumping, or climbing. Holding both directions cancels to neutral. Our coordinate tolerances, seeded generator, limited cadence variation, wood wild frequency, direct downward paths, route overrides, and settling time are project approximations. Reports describe the blue opening throw and periodic blue barrels. The exact throw cadence and wild trajectories remain unverified for the later U.S. revision. The lab does not simulate hardware RNG, wild bounces, or difficulty increases over time. [Arcade-History ramp-stage notes](https://www.arcade-history.com/game/666/donkey-kong) · [StrategyWiki walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough)

### Hits and jump clearances

Hits test each barrel state with one swept rectangle calculation. The algorithm subtracts the barrel's movement from the player's, finds the time interval of overlap on each axis, and requires those intervals to intersect during the tick. Collision uses the hitbox and positive-area overlap. A continuous contact across ticks reports one hit, including overlap with more than one barrel. The sweep approximates each actor's path during a tick as a straight segment.

A clearance starts with a grounded takeoff. During that jump, the two centers must pass one another while the barrel is rolling on the continuous takeoff surface and the player's feet clear its top. The system records candidate barrel IDs, then emits each ID once on a safe landing on that same route. A hit cancels pending clearance credit. Walking, other floors, unsupported edge falls by the player, and barrels transitioning through a fall or ladder at the crossing are outside this rule. A single jump can clear multiple barrels.

The physics, ladder chances, and clearance rules are project approximations designed for this lab. They are not measured arcade algorithms. Phase 2 uses static platforms and a single thrower with a single fixed release point.

### Level and scoring integration

1. Supply `LevelGeometry` and the `BarrelCourse` with thrower feet, release contact, initial direction, routing, and an optional oil rectangle. Put the release contact on the launch surface. Fill `routing.eligibleLadders` with ladder indices and optionally fill `routing.landingDirections` by platform index with −1, +1, or 0. Use the same authored direction for segments of a girder. Keep indices stable.
2. Per tick, capture the player before movement, update the player, then call `BarrelHazards::update(level, course, before, after, seconds, events, input)`. Provide the live horizontal axis, difficulty, oil state, and automatic release flag through `HazardInput`. Consume `BlueBarrelReachedOil` to set or maintain oil state and later request a fireball. The lab reports blue arrivals even when oil is already lit.
3. Reset or disable hazards on stage changes as appropriate. Reset clears barrels, recent contacts, unfinished jump candidates, and the latest ladder decision, and restarts the seeded schedule. IDs stay unique within the hazard instance. The lab resets oil to unlit and retains selected difficulty and automatic-spawn settings. Production owns its own life-loss and oil persistence rules.

For the demo, trace `Barrel::roll`, `BarrelHazards::update`, and the two-barrel clearance test. Try a different ladder chance and explain why one random decision per center crossing matters.

## Gameplay events and coordination

`GameplayEvent` contains a `GameplayEventType` and a barrel ID. The coordinator processes the current tick's events in order and clears the vector before the next tick. Gameplay emits three barrel facts. The lab coordinator emits reset after it resets the player and hazards.

| Implemented event | When to consume it |
| --- | --- |
| `BarrelSpawned` | A barrel enters the active vector as the thrower releases it. The barrel starts moving on the next tick. |
| `PlayerHitByBarrel` | The first hit in a continuous contact. The coordinator can apply its lives or recovery policy. |
| `PlayerJumpedOverBarrel` | The player lands safely after an eligible crossing. Use the ID for each separate scoring fact. |
| `PlayerReset` | The lab records a completed reset. Its barrel ID is zero. A production coordinator can emit this event after its own reset. |
| `BlueBarrelReachedOil` | The arriving blue barrel was consumed at the oil destination. The coordinator owns ignition and future fireball creation. |

| Future event | Reporting and consumption |
| --- | --- |
| `PlayerCollectedHammer` | Gameplay handles the pickup and attack mechanic. The coordinator can forward the event to feedback or scoring as needed. |
| `PlayerDefeatedEnemy` / `PlayerCollectedItem` | Gameplay reports what was defeated or collected. The score system determines the points. |
| `PlayerDied` | Gameplay reports the transition once. The coordinator routes it to the lives and respawn systems. |
| `PlayerReachedGoal` | The level reports that the player entered the goal area. The level evaluates any additional objective prerequisites. |
| `PlayerRemovedRivet` | The level updates its rivet objective after the qualifying interaction. The coordinator can pass the event to scoring. |
| `LevelCompleted` | The level emits once when conditions are satisfied. The coordinator advances the stage and tells scoring to settle any bonus. |

`Player` owns motion, collision response, and player state. `BarrelThrower` owns the original gorilla's behavior and pose timing, and `Barrel` owns rolling, falling, and ladder descents against level-provided surfaces. `Level` owns world geometry, spawns, goals, and stage-specific progress. `ScoreManager` owns score policy, totals, and high scores. `UI` reads a view of score, lives, bonus, and current screen state, then returns actions such as start or pause to the coordinator. Gameplay publishes facts without writing HUD elements or decrementing the total lives.

## Stage and asset plan

Start with an original barrel-and-ladder stage. Later original stages can exercise conveyors, elevators, and removable fasteners. Keep stage layouts and artwork original and reuse the shared geometry and event contracts.

When assets are introduced, place character art under `assets/sprites/characters/`, environment art under `assets/sprites/levels/`, gameplay audio under `assets/sounds/gameplay/`, fonts under `assets/fonts/`, and stage data under `assets/levels/`. Use lowercase, case-matching names and relative paths beneath one asset root. At first use, have CMake stage the required files beside the executable and resolve the root via Allegro's resources path. Record the author, source, and license for each imported asset. The Phase 1 lab and temporary character are drawn in code.
