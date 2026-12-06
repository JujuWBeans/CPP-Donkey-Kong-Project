# Design and integration contracts

## Phase 0 application

`main` is the entry point and converts initialization failures into a terminal error and a nonzero exit. `Application` owns the current state and input. It starts in `Diagnostics` and transitions to `Exiting` on Escape or a window close event.

Allegro places keyboard, display, and timer events into one queue. The application waits for events, records held keys, and clears them when the window loses focus. Each timer event advances the marker by a fixed 1/60 second. Once queued events are processed, a pending redraw presents the current state. Rendering only reads the state, so redrawing does not advance the simulation.

Rendering draws on a 224 × 256 canvas and then presents it with nearest-neighbor sampling. The default client area is 672 × 768. The viewport uses the largest whole-number scale that fits and centers the canvas on a black backbuffer. If the client area is smaller than the canvas, the viewport uses a uniform fractional scale.

The header declares the `Application` interface and private state. Its implementation uses a scoped owner for the Allegro system and `std::unique_ptr` with Allegro destroy functions for display, bitmap, timer, and queue handles. Local destruction runs in reverse declaration order during normal exit and initialization failures. The scoped Allegro system owns the installed keyboard and global addon cleanup. An enum represents application state, a standard array represents key state, and the `const` render member keeps drawing separate from mutation.

## World geometry

The following are Phase 1 contract defaults. Introduce C++ types when the first systems consume them and review any changes together.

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

The level provides read-only views of its current platforms, ladders, spawns, and goals to the player and other gameplay systems, initially through const references to ordinary collections. Keep surface geometry independent of sprite art. For moving platforms and conveyors, the level can publish current endpoints and a per-surface displacement or surface velocity before characters step. A stationary surface contributes zero movement. Phase 1 can use static geometry and add the moving-surface data when a stage needs it.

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

When assets are introduced, place character art under `assets/sprites/characters/`, environment art under `assets/sprites/levels/`, gameplay audio under `assets/sounds/gameplay/`, fonts under `assets/fonts/`, and stage data under `assets/levels/`. Use lowercase, case-matching names and relative paths beneath one asset root. At first use, have CMake stage the required files beside the executable and resolve the root via Allegro's resources path. Record the author, source, and license for each imported asset. The Phase 0 diagnostic draws all its graphics in code.
