# Design and integration contracts

## Application

`main` is the entry point and converts initialization failures into a terminal error and a nonzero exit. `Application` owns input and coordinates the movement lab. It starts in `MovementLab` and transitions to `Exiting` on Escape or a window close event.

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
| Ladders | Define center X, climbable width, and top and bottom Y. The level provides bounds. Player movement decides whether to attach and when to leave a ladder. |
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

## Gameplay events and coordination

Use an enum for event kinds and a small event struct once the first producer and consumer exist. A gameplay update receives an output `std::vector<GameplayEvent>&` for the current tick and appends facts as they occur. Add payload fields when the receiving system needs them, such as an item kind or an object ID. The coordinator updates the level geometry, steps the gameplay systems, evaluates the level goal, processes reported events in order, and clears the vector before the next tick.

| Future event | Reporting and consumption |
| --- | --- |
| `PlayerJumpedOverBarrel` | Gameplay reports a qualifying clearance once per crossing. The score system applies its rule. |
| `PlayerCollectedHammer` | Gameplay handles the pickup and attack mechanic. The coordinator can forward the event to feedback or scoring as needed. |
| `PlayerDefeatedEnemy` / `PlayerCollectedItem` | Gameplay reports what was defeated or collected. The score system determines the points. |
| `PlayerDied` | Gameplay reports the transition once. The coordinator routes it to the lives and respawn systems. |
| `PlayerReachedGoal` | The level reports that the player entered the goal area. The level evaluates any additional objective prerequisites. |
| `PlayerRemovedRivet` | The level updates its rivet objective after the qualifying interaction. The coordinator can pass the event to scoring. |
| `LevelCompleted` | The level emits once when conditions are satisfied. The coordinator advances the stage and tells scoring to settle any bonus. |

`Player` owns motion, collision response, and player state. `DonkeyKong` is the planned character-behavior and animation module, and `Barrel` owns rolling and falling against level-provided surfaces. `Level` owns world geometry, spawns, goals, and stage-specific progress. `ScoreManager` owns score policy, totals, and high scores. `UI` reads a view of score, lives, bonus, and current screen state, then returns actions such as start or pause to the coordinator. Gameplay publishes facts without writing HUD elements or decrementing the total lives.

## Stage and asset plan

Start with an original barrel-and-ladder stage. Later original stages can exercise conveyors, elevators, and removable fasteners. Keep stage layouts and artwork original and reuse the shared geometry and event contracts.

When assets are introduced, place character art under `assets/sprites/characters/`, environment art under `assets/sprites/levels/`, gameplay audio under `assets/sounds/gameplay/`, fonts under `assets/fonts/`, and stage data under `assets/levels/`. Use lowercase, case-matching names and relative paths beneath one asset root. At first use, have CMake stage the required files beside the executable and resolve the root via Allegro's resources path. Record the author, source, and license for each imported asset. The Phase 1 lab and temporary character are drawn in code.
