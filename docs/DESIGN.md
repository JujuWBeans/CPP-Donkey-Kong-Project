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

The level provides read-only views of its platforms, ladders, and spawn through a const reference to `LevelGeometry`. The live geometry can include signed belt velocity, retractable ladder endpoints, and appended elevator surfaces. Keep authored coordinates and collision geometry independent of sprite art.

## Player controller

`Player` is ordinary C++ with no Allegro dependency. It owns the configuration, feet position, velocity, facing, movement state, ladder index and animation time. `Application` translates Allegro keys into a plain `PlayerInput` struct. `PlayerSprite.cpp` reads the player through const accessors.

### Tuning

The defaults approximate compact arcade movement. They were chosen for this project and are not measured 1981 arcade values. Construct a `Player` with a `PlayerConfig` to try new values.

| `PlayerConfig` field | Default | Effect |
| --- | ---: | --- |
| `walkSpeed` | 40 px/s sustained | Two one-pixel displacement ticks and one pose tick at 60 Hz |
| `jumpHorizontalSpeed` | 56 px/s | Committed horizontal speed of a directional jump |
| `jumpSpeed` | 116 px/s | Magnitude of the upward velocity at launch |
| `gravity` | 480 px/s² | Downward velocity added per second |
| `maxFallSpeed` | 160 px/s | Cap on downward speed |
| `climbSpeed` | 42 px/s | Vertical movement on ladders |
| `ladderAlignSpeed` | 48 px/s | Horizontal centering speed on ladder entry |

### Walking, jumping, and collision

1. Start in `Player::move`. Supported feet allow a jump, ladder entry, or walking in that priority order. Walking requests `direction × walkSpeed × 1.5 × seconds` on two displacement ticks, then holds walking displacement on the pose tick. Conveyor carry continues on each tick. `followSurface` interpolates height and continues across an adjoining segment at the same height. The remaining part of the tick becomes airborne time when Mario walks past an unsupported edge.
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

`BarrelThrower` is a stationary, fixed-step state machine with idle, idle variation, preparation, hold, release, and recovery poses. It reports a release only on the transition from hold to release. Each stage-authored emitter has independent timing and an original sprite drawn around the supplied feet anchor. Its barrel starts at the supplied release contact. `BarrelHazards` owns seeded RNG, emitter state, active barrels, and contact and clearance tracking. Active capacity is shared by the emitters.

### Tuning

| Setting | Default |
| --- | --- |
| Initial release delay and interval range | 3.1 s first release, then 2.85–3.20 s between releases with capacity available, plus fixed-tick rounding |
| Preparation, hold, release, recovery | 0.40, 0.30, 0.18, 0.34 s |
| Maximum occupied barrel slots | 10, counting each preparing or holding emitter alongside active barrels |
| Rolling pace and bounds | 60 px/s on flat ground, clamped to 30–62 px/s |
| Slope speed adjustment | Zero by default. The slope still sets contact height. |
| Falling parameters | Horizontal drift 10 px/s, gravity 330 px/s², maximum fall speed 142 px/s |
| Ladder parameters | 54 px/s descent, ±2 px lateral alignment, 1 px effective-height tolerance |
| Landing | 0.05 s settling pause. A route's per-platform direction takes precedence over the edge-reversal default. |
| Throws | 150 px/s down. Wooden wild drops choose −22, 0, or +22 px/s horizontal drift at release. |
| Clearance limit and random seed | At most 10 px between the player's feet and barrel top at the crossing, seed 3150 |

Set `HazardConfig` when constructing the system. An emitter opens with a blue drop when it names a valid target drum and blue releases are allowed. The project chooses a blue roller on automatic release 8 and its multiples, and a wooden wild drop on every 7th, 6th or 5th release by difficulty, with blue precedence. The counts are per emitter. Difficulty changes cadence and selection while movement speeds stay fixed. `HazardInput::remainingBonusFraction` can slow late releases and prevent new claims at zero. Independent seeded streams drive timing, steering and wild drift. [Phase 7D-B measurements](ARCADE_ACCURACY.md#phase-7d-b-timing-and-barrel-pressure)

### Rolling, falling, and ladders

1. Both player and barrel use `SurfaceCollision` to follow connected segments and find the earliest landing. The barrel's contact is the bottom center of its 8 × 7 hitbox, inset from the 10 × 8 art on the sides and top. Rolling takes a signed horizontal step and snaps the contact to the slope. Connected slopes share a contact height at their seam.
2. At an unsupported edge, the barrel spends the rest of that tick falling with limited horizontal drift. The sweep compares contact against the platform line and lands at the earliest downward crossing. The barrel settles briefly. It then follows the authored direction for that surface when supplied, or the configured edge-reversal rule. The lab's short left drop needs the small drift to reach the lower floor.
3. Ladders are eligible by index. A rolling barrel evaluates each center crossing once in travel order. The top must be on the connected route, and the bottom must support further rolling. An incomplete ladder also needs explicit `barrelPathOnIncomplete` permission. A selected barrel stays committed to the descent. It resumes rolling on the landing route.
4. Barrel color and trajectory are independent. Ordinary rolling and falling preserve the surface rules. A thrown barrel follows a release-time downward path through girders. The opening blue trajectory is aimed at the supplied drum. The drum consumes arriving barrels and reports an event for blue arrivals. The coordinator decides what the event does.
5. Rolling frames follow signed distance, free fall holds the last rolling pose, and ladders use an upright sprite. Thrown barrels cycle while dropping. All frames share the collision anchor.

### Steering order and arcade research

Hodges’ published routine analysis shows the unlit-oil override, the height exclusion, a four-bucket difficulty gate, a live joystick direction check, and a secondary random check. The published transcript's mask confirms four buckets despite an inconsistent pseudocode annotation. The later U.S. revision is the reference for this phase. The level geometry, sprites, and C++ here are original. [Hodges analysis as reproduced by the Arcade Museum forum](https://forums.arcade-museum.com/threads/are-the-barrels-in-donkey-kong-programmed-to-try-and-kill-you.521894/page-2) · [Atari Compendium revision notes](https://www.ataricompendium.com/game_library/easter_eggs/arcade/arcadedonkeykong.html)

Phase 2B applies the following rules at each reachable ladder entrance:

1. Reject invalid entrances. An eligible barrel takes the ladder while oil is unlit.
2. With oil lit, skip the ladder when the player's feet are above or within 1 logical pixel below the barrel's contact height.
3. Draw one byte from the seeded engine. Its lowest two bits pass with probability 25%, 50%, 50%, 75%, or 75% at difficulty 1 through 5.
4. If the gate passed, descend for alignment within 2 logical pixels or input toward the entrance. Otherwise bits 3 and 4 of that byte give a conditional 25% fallback. This yields overall unaligned neutral/away odds of 6.25%, 12.5%, 12.5%, 18.75%, and 18.75%.

The current input axis applies while walking, jumping, or climbing. Holding both directions cancels to neutral. Our coordinate tolerances, seeded generator, limited cadence variation, wood wild frequency, direct downward paths, route overrides, and settling time are project approximations. Reports describe the blue opening throw and periodic blue barrels. The exact throw cadence and wild trajectories remain unverified for the later U.S. revision. The lab does not simulate hardware RNG, wild bounces, or difficulty increases over time. [Arcade-History ramp-stage notes](https://www.arcade-history.com/game/666/donkey-kong) · [StrategyWiki walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough)

### Hits and jump clearances

Hits test each barrel state with one swept rectangle calculation. The algorithm subtracts the barrel's movement from the player's, finds the time interval of overlap on each axis, and requires those intervals to intersect during the tick. Collision uses the hitbox and positive-area overlap. A continuous contact across ticks reports one hit, including overlap with more than one barrel. The sweep approximates each actor's path during a tick as a straight segment.

A clearance starts with a grounded takeoff. During that jump, the two centers must pass one another while the barrel is rolling on the continuous takeoff surface and the player's feet clear its top. The system records candidate barrel IDs, then emits each ID once on a safe landing on that same route. A hit cancels pending clearance credit. Walking, other floors, unsupported edge falls by the player, and barrels transitioning through a fall or ladder at the crossing are outside this rule. A single jump can clear multiple barrels.

The physics, ladder chances, and clearance rules are project approximations. This implementation uses static platforms and a fixed release point for each placed emitter.

### Level and scoring integration

1. Supply `LevelGeometry` and the `BarrelCourse` placement vectors. Put each rolling release contact on its launch surface. Fill `routing.eligibleLadders` with ladder indices and optionally fill `routing.landingDirections` by platform index with −1, +1, or 0. Use the same authored direction for segments of a girder. Keep indices stable.
2. When using standalone barrel simulation, capture the player before and after movement and pass both to `BarrelHazards::update` with the live input, difficulty, oil state, and automatic-release flag. When using Phase 3 combat, call `StageCombat::update` instead. It updates the player and barrels and consumes `BlueBarrelReachedOil` for the same stage.
3. Reset or disable hazards on stage changes as appropriate. Reset clears barrels, recent contacts, unfinished jump candidates, and the latest ladder decision, and restarts the seeded schedule. IDs stay unique within the hazard instance. The lab resets oil to unlit and retains selected difficulty and automatic-spawn settings. Production owns its own life-loss and oil persistence rules.

For the demo, trace `Barrel::roll`, `BarrelHazards::update`, and the two-barrel clearance test. Try a different ladder chance and explain why one random decision per center crossing matters.

## Stage combat

`StageCombat` owns the `OilDrum`, pickups and active `Hammer`, seeded fireballs, and short-lived destruction flashes. It uses the existing `BarrelHazards` instance and the shared swept rectangle test. Gameplay logic is independent of Allegro. `CombatSprites.cpp` draws from its read-only state, including original blue oil art, animated fireballs, blue hammer vulnerability, and a pixel flash after a hit.

### Oil and enemy population

The barrel system consumes a barrel at the drum and emits `BlueBarrelReachedOil` once for a blue arrival. The oil system deduplicates IDs within the current fixed-step batch, ignites on the first arrival, and reserves a spawn slot when capacity permits. The default barrel stage uses five total live or pending fireballs. At capacity, the scheduler substitutes wood for automatic blue releases. Blue barrels already in flight can still reach the drum, and their requests are discarded if capacity is full. When oil is lit, later accepted arrivals use the shorter spawn delay. Manual fireball spawning shares the same capacity budget.

### Fireball decisions

- **Fixed rules** use the player/barrel surface relay to walk connected segments. Fireballs turn at unsupported edges. A ladder needs a reachable entrance and a supported exit, with explicit course eligibility. Enemies finish a committed climb and resume walking at the endpoint. Emergence is briefly noninteractive.
- **Seeded choices** apply at fixed decision intervals for horizontal turns and at ladder center crossings for floor changes. A turn opportunity requires the player to be behind the enemy beyond a horizontal dead zone. A ladder opportunity requires a vertical difference that favors its exit. Enemies can pass these opportunities and continue their current path. Difficulty increases decision odds while travel speeds stay fixed. There is no route search.

### Hammer, fall damage, and collision order

Grounded pickup contact starts the timer immediately. Airborne contact reserves the pickup, then safe landing starts the full timer and emits `HammerCollected`. Death and stage reset clear pending pickups. Climbing blocks collection, and an active hammer suppresses new jump and climb input. The hammer alternates raised and forward poses. The head drawn on screen matches the attacking rectangle, so rolling hazards can pass under the raised swing and hazards can approach from behind. Barrels, fireballs, Firefoxes, and cement tubs support hammer destruction.

Each fixed tick advances timers and moves the player. Out-of-bounds or long landing checks can start death immediately. Pickup contact then determines the live swing. Barrels check their oil arrival before hit resolution. Tubs and fireballs resolve a hammer sweep before checking their body sweep. A destroyed hazard is removed before it can damage the player and reports one event. Simultaneous lethal contacts resolve in barrel, fireball, tub, and oil-flame order. A safe jump clearance is reported on landing. An eligible fireball must be walking on the same continuous surface when crossed. Pending jump credit is cleared on death.

Fall distance is measured from takeoff or the last supported walking edge. An ordinary jump returning to its starting height has zero drop. A ladder dismount establishes new support. Landing beyond the safe threshold or passing the bottom boundary starts `Dying`, freezes ordinary motion and combat, and clears the hammer. The sprite rotates through quarter-turns, then holds the fallen pose. `Dead` persists after the completion event until the coordinator resets or changes state. The lab holds this state for 0.20 s and then resets everything.

### Phase 3 tuning

| Parameter | Lab default |
| --- | --- |
| Ignition, first spawn, later spawns | 0.30 s ignition, 0.85 s first request, 0.40 s subsequent requests |
| Fireball capacity and seed | 5, seed 3153 |
| Fireball walking and climbing | 35 and 32 logical px/s |
| Emergence, turn pause, pursuit check | 0.35 s, 0.11 s, every 0.90 s |
| Pursuit and ladder odds | 36% and 44% at difficulty 1, each +6 percentage points per level |
| Horizontal and vertical dead zones | 12 and 9 logical px |
| Hammer duration and time per pose | 512 ticks at 60 Hz (about 8.53 s), with 8 ticks per pose |
| Safe drop, death animation, destruction flash | 20 logical px, 1.15 s, and 0.26 s |

`CombatConfig` and `PlayerConfig` own these values. Use positive time and speed inputs. Fireball decision reproducibility assumes the same seed, tick inputs, and standard-library implementation.

### International arcade reference and lab approximations

The arcade references document the blue opener, fireballs from blue arrivals, the five-enemy Ramp Stage limit, and fireballs that use girders and ladders. They also describe the temporary automatic hammer, restrictions on starting jumps and climbs, vulnerability outside the swing, and fatal long drops. The annotated arcade listing shows a rotating sequence, a held final pose, and a separate life-loss step. [Ramp Stage walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough) · [Arcade gameplay guide](https://strategywiki.org/wiki/Donkey_Kong/Gameplay) · [Fireball reference](https://www.mariowiki.com/Fireball_(Donkey_Kong)) · [Annotated arcade listing](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#runDeathAnimationSubstate)

The lab uses original artwork and independently written C++. The annotated arcade updater documents the 512-frame hammer lifetime. Fireball pursuit odds, seed, ascent and descent choices, emergence delay, 20 px drop rule, swing boxes and timing, safe-landing scoring, and death timings are project choices. Some arcade fireballs can use incomplete ladders. The project requires valid connections for fireballs. [Arcade hammer timer](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#updateActiveHammer) · [Fireball reference](https://www.mariowiki.com/Fireball_(Donkey_Kong))

### Production coordinator handoff

1. Supply `LevelGeometry`, `BarrelCourse`, and `CombatCourse` from the stage definition. Each drum's optional `oilFireballSpawns` entry determines whether blue arrivals reserve enemies and which spawn index they use. Stages can also spawn fireballs directly at configured points without any barrel emitters.
2. Call `BarrelHazards::reset(barrelCourse)` and `StageCombat::reset(combatCourse, barrelCourse)` when setting up a stage. Per tick, pass the live input, difficulty, time step, models, and event vector to `StageCombat::update`. [Level placement guide and C++ example](LEVEL_INTEGRATION.md)
3. Consume destruction and clearance events for scoring. Use `PlayerDeathStarted` for presentation and `PlayerDeathAnimationCompleted` to decide lives, respawn, or game over. The lab's policy restores all pickups, enemies, and oil. A production coordinator should apply its own policy. `StageCombat::kill` also accepts future contextual death causes.

For the course demo, trace the slot reservation in `OilDrum::acceptBlue`, the two fireball decision locations in `Fireball::update`, and the swing-before-body tests in `CombatTests.cpp`.

## Stage goals and presentation

`StageGameplay` owns the player, barrel, combat, and objective state for a single attempt. The caller owns the level and the tick mode. Active ticks resolve movement and combat, then report pickups, then a goal. A lethal hit takes priority over both a pickup and a goal on that tick. A goal can require grounded feet in an authored rectangle, support from a particular platform, and an upward dismount from a specific ladder. Multiple regions are allowed, and the first valid goal latches for the attempt.

`StageObjectives` owns rescue actors and collectible instances. Rescue actors alternate idle and help poses on fixed-step time. Their art and anchors have no goal collision. A purse, parasol, or hat has a typed placement, a default 8 × 8 pickup region or an authored override, a one-shot pickup event, and a short pixel flash. The event carries the item kind and placement index for scoring.

`CharacterSequence` is a presentation timer started by the coordinator. The departure cue holds a reaction, interpolates the thrower to the selected rescue actor, then carries the actor toward the authored destination. The final-rescue cue shows the player's and rescue actor's reactions and can optionally move the thrower along a supplied path. Neither cue evaluates a stage objective or requests stage advancement by itself. While a cue is active, gameplay is held and the presentation advances. The final pose is held after the one completion event until reset or transition. Pausing also freezes the sequence, the death animation, and the hammer timer.

### Arcade fidelity and attempt reset

The arcade references distinguish the climb to a rescue row on non-rivet boards from the last-rivet condition and final reunion. The simplified character paths, reaction poses, help timing, and pause control are project choices. Project movement uses a 60 Hz update, 40 px/s sustained walking, and a roughly 13 px jump. The production regressions cover the rescue and defeat routes. [Annotated arcade board completion](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#enterBoardAdvanceAndUnwind) · [Arcade gameplay guide](https://strategywiki.org/wiki/Donkey_Kong/Gameplay) · [Arcade ramp and rivet walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough)

The arcade restart path rebuilds the board and may skip the opening intro on a retry. The lab reloads all attempt-local state, including player motion and ladder attachment, actors, pickups, goals, oil, enemies, emitters, effects, and seeded timers. Reviewed evidence supports separating the board retry from the run-level score and life state; exact item and RNG persistence across arcade revisions was not established. The coordinator retains production score, lives, and stage selection and owns any variation in retry policy. [Annotated arcade restart path](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#clearScreenAndSelectIntro)

## Conveyor stage gameplay

Production Mixing Yard loads its geometry, belt routes, moving ladders, mixer and rescue cue from `src/levels/ConveyorBoard.cpp`. The lab keeps its own definition. Both use `ConveyorStage`. The production renderer adds a drum mount and end caps from the shared geometry and reads the same belt offsets as the lab. [Mixing Yard configuration](CONVEYOR_BOARD.md)

The run's phase-local hazard band adjusts the interval between successful production tub spawns. The timers still apply the authored route, direction and population gates, and use the same belt velocity in every band. [Run timing](RUN_SCORING.md)

`StageGameplay` owns an attempt's `ConveyorStage`. On reset it copies the authored geometry if apparatus is present and preserves the index order. Each active tick advances the apparatus before the existing combat and objective updates consume the live geometry. Presentation, pause, and death hold the apparatus. Reset restores the original phase, clears active tubs and credit, and loads fresh stage settings. A renderer holds the same fixed-step logical positions at any display refresh rate.

`Player::walk` computes requested walking speed and adds the signed speed of the supporting surface. At a connected seam it spends the rest of the tick at the new speed. Opposing belts can hold a neutral player at the join. Stepping over an unsupported edge triggers the existing fall path, including the case where belt carry alone supplied the last ground motion. Airborne horizontal speed comes from directional takeoff or an edge step, and a ladder uses its own centering and climbing speeds. A neutral rider keeps the standing pose while the ground moves.

An authored reversal interval flips the sign of its belt on the shared attempt clock. Matches in phase offset and interval synchronize pieces without per-frame random choices. A retractable ladder keeps its authored endpoints and publishes its visible top from its dwell and travel phases. A player attached when a rung retracts keeps their height and can descend. Up can reach the visible tip and wait. A top entry or exit needs a valid connection. Fireballs can enter only authored, connected ladders. They can finish descending from an existing attachment and wait for reconnection when ascending. They add the belt to their walking velocity while retaining at least a quarter of their own pace in the travel direction so a strong opposed belt cannot pin them at an edge.

Tubs have attempt-local IDs and move along contiguous, authored horizontal route sections using their belt speeds. A successful spawn restarts its timer. The spawner waits for an unobstructed footprint, valid direction, and capacity. Tub lifetime ends at an open route end, a destination rectangle, or a confirmed hammer strike. A marked oil destination produces a brief drum effect. Tub consumption leaves enemy spawning to the independent stage policy. A tub clearance requires a swept crossing above the hazard, a matching takeoff route, and a survived landing on that route.

The optional upper-belt character rides within authored center bounds, faces belt travel, and alternates original fist poses during the chest beat. His animation runs on the shared clock. Stage goals and departure still use authored regions and character presentation. Oil flame rectangles use the same swept lethal-contact handling and have no hammer-destruction response.

### Reference behavior and project tuning

- The annotated arcade update shows row-specific drift, signed one-pixel steps every other frame and distinct reversal drivers with timers and gates. Mixing Yard uses the nominal 30 pixels per second at 60 Hz, as does the current lab preset. The authored intervals and carry policy are project choices. [Arcade 50m object update](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#update50mConveyorObjects) · [Arcade row carry](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#carryMarioOnConveyorRow)
- The references describe belt-driven lethal tubs, hammer destruction, trays sent toward the flaming drum, periodically reconnecting upper ladders, and hanging when rungs retract. They also describe Kong riding and beating his chest, harmless contact with him on this board, and reaching his platform to complete it. Authored spawn cadence, jump-clearance windows, and the exact ladder lengths, motion, and synchronization are project choices. [50m reference](https://www.mariowiki.com/50m) · [Cement tub reference](https://www.mariowiki.com/Cement_tub) · [NinDB arcade guide](https://nindb.net/guides/old/donkey-kong/index.html) · [Arcade-History guide](https://www.arcade-history.com/game/666)
- The references describe fireballs from the flaming drum. Exact conveyor-stage fireball timing, traction, difficulty thresholds, and whether an individual tub arrival triggers a spawn remain unverified. The lab starts its oil lit, uses a separate capacity-limited timer, and keeps the seeded pursuit and ladder decisions from the existing fireball controller. Its flame hitbox, spawn delay, and belt traction are explicit design choices. The StrategyWiki walkthrough could not be opened in this pass. [50m reference](https://www.mariowiki.com/50m) · [Arcade-History guide](https://www.arcade-history.com/game/666)

The most useful review path is to trace `Player::walk` through a seam, `ConveyorStage::moveTub` through a reversal, and `StageCombat::update` from pickup through hazard arbitration. In `ConveyorTests.cpp`, change an authored speed or ladder dwell time and predict which assertion moves. Production placement, presentation timing, and difficulty presets are decisions for the level author. [Level integration guide](LEVEL_INTEGRATION.md#conveyor-configuration)

## Elevator stage gameplay

`ElevatorStage` initializes one slot per authored platform and appends each collision top to the shared geometry. At a fixed tick it advances a slot by `speed × seconds` along its shaft, wraps a circulating slot to its entry while keeping the overshoot, or marks a one-way slot inactive. Equal cyclic spacing covers the full shaft length. Rendering reads current endpoints and preserves the game's integer-scaled logical canvas. Pause, character presentation, and death hold the apparatus and hazard timers. Reset drops the old live geometry, clears supporting IDs, and starts a new attempt from the authored phase.

`Player::update` looks up a grounded rider's stable support ID and applies the platform displacement once, before the usual walk, jump, or ladder logic. A continuous join allows the player to walk between an elevator and a fixed platform at the same contact height. A jump releases the support and starts with the usual player velocity from the carried foot position. A retirement frame either starts the existing death sequence or releases the rider into ordinary falling, according to the shaft policy. The old position is retained for the rider. Circulation never attaches the rider to the recycled location.

`surface_collision::firstPlayerLanding` compares the vertical gap at both ends of the step using the elevator's previous and current height. A landing occurs when the feet cross the moving top from above in relative motion and the crossing X is within the deck. This catches a rising lift even when Mario is still rising more slowly. A falling player must close the gap faster than a descending lift. The earliest valid contact determines support. The solver records the impact height for fall damage and carries the feet to the elevator's end-of-tick height. Supported vertical travel contributes no fall distance. Fixed-only collision queries continue to constrain fireballs and barrels to the established ledges and ladders.

`SpringHazards` uses a seeded offset along a configured direction for each release. Each active spring advances at its configured horizontal speed and computes `y = origin.y − 4 × height × phase × (1 − phase)`. Phase repeats every `bouncePeriod` while the spring is bouncing. The offset shifts the landing positions along the route, creating shorter or longer apparent patterns from the same cycle. Once the spring has crossed its route threshold and completed its bounce, its horizontal motion stops and it drops to the removal height. The difficulty selects a release interval while leaving the path geometry and speed fixed. The lab advances the seed on reset. A supplied seed and tick sequence remain replayable.

The spring hitbox follows its visible core and uses swept relative collision for standing, airborne, climbing, and riding players. The spring keeps its identity until removal. A qualifying clearance needs a swept crossing, the same fixed takeoff route, and a safe landing there. The coordinator consumes the event and determines its score. A configured lethal stage region uses the same player sweep and shared death flow. Stationary Kong uses the common presentation poses and remains independent of the spring schedule. Pickups use the existing before-and-after player bounds, including elevator carry.

### Reference behavior and project tuning

- The annotated arcade code shows a pixel of lift carry per frame while grounded, opposed lift columns, and lethal upper and lower ride limits. The examined arcade carry corresponds to 60 logical pixels per second at 60 Hz. The lab uses 48 and 42 pixels per second, independent circulating shafts, and a one-way option. The project models carry by support ID and releases a jump with ordinary player velocity. Exact arcade lift spacing and momentum at takeoff were not established for these lab coordinates. [Arcade lift carry and end-of-travel checks](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#dispatchElevatorRideByColumn)
- The arcade advances a spring horizontally by two pixels per frame, initializes X with bounded random variation, and starts a vertical retirement when the horizontal threshold and bounce-cycle end coincide. Retirement advances three pixels per frame in the annotated path. The project defaults to 120 px/s horizontal and 180 px/s retirement at 60 Hz, and the lab uses 110 px/s horizontal. The analytic parabola, authored offset range, count, and five cadence presets are project choices. Arcade spawn requests follow the bonus cadence and a separate cooldown. [Arcade spring update](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#advanceSpring) · [Arcade state and cooldown](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html)
- The arcade jump check samples below Mario and counts overlapping objects on the current board, including spring records on 75m. The project instead emits one event per safely cleared spring on the takeoff route. The references describe fireballs, no hammer pickup, and completion on reaching the top platform. Exact fireball lift use and idle-pose cadence were not established. The project uses authored fixed fireball routes and a configurable stationary Kong pose cycle. [Arcade overlap search](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#searchPlayerObjectOverlap) · [75m stage reference](https://www.mariowiki.com/75m)

For the course presentation, trace `firstPlayerLanding` with two line segments for the foot and platform, follow one slot through `ElevatorStage::advance`, and calculate consecutive spring landing X values from the period and speed in `SpringHazards.cpp`. The tests show which position changes are supported travel, a jump, and an unsupported fall. [Elevator configuration](LEVEL_INTEGRATION.md#elevator-configuration)

## Rivet stage gameplay

Production `RivetBoard.cpp` authors eight discrete platform segments, five blue decks, a lookout and a central collapse structure. Its shared loader is used by New Game and the developer selector. `BoardType` identifies the board independently of the linear registry index. [Boltworks configuration](RIVET_BOARD.md) · [Developer Demo](DEVELOPER_DEMO.md)

The production coordinator advances the route after its presentation emits `CharacterSequenceCompleted`. `GameSession` selects stable board identities, while opening and height presentation use a fixed-tick timeline. Demo runs those timelines and stage cues against a saved-and-restored developer attempt. [Presentation design](CINEMATICS.md)

`RivetStage` tracks each placement by index and owns a live geometry copy when a stage has removable segments. A bridge stays present while Mario is standing over it. Same-route departure clears its `PlatformSurface::active` flag, leaves the vector slot intact, and posts `RivetRemoved`. An ordinary jump can finish an armed encounter or cross an intact bridge and remove it after landing on the same connected route. A vertical jump back onto the bridge keeps it armed. The latch accepts at most one removal per tick. It remains available while holding a hammer, subject to the existing prohibition on jumping and climbing with the hammer. Mario uses the same movement, sweep, and fall rules on the resulting opening. Platform rendering and support checks both read the active flag.

Firefoxes use the shared fireball movement state machine and combat sweep. Their separately configurable pace, decision intervals, pursuit odds, ladder choices, and difficulty adjustment govern turns and commits. They turn at the edge of an opening. A Firefox physically over a removed segment starts a vertical fall. It can land on an eligible lower ledge or retire offscreen and reserve a replacement. Hammer attacks resolve before body contact, and the existing flash and typed destruction event record a hit. A jump clearance requires a matching takeoff route and safe landing. The authored Kong body region uses the same swept lethal collision. An optional proximity zone reports one safe jump on the same route.

The Firefox scheduler uses Mario's side when attempting each release. Each candidate must have fixed, active support and a clear spawn hitbox. A separate seeded generator chooses among the valid opposing positions, so movement decisions do not change the spawn generator. Slots reserved for replacements remain unavailable to ordinary releases until their cooldown expires. `initialCount` can populate a stage at reset. The release interval and the difficulty supplied in `HazardInput` set subsequent pacing. The cap applies to Firefoxes independently of ordinary fireballs.

Combat takes priority when death and removal would occur on the same tick. The final required rivet produces one event and holds normal simulation while the coordinator decides whether to start the defeat cue. The cue holds briefly, hides its authored collapse surfaces as Kong falls, then places him at the authored impact point. Presentation-only positions move Mario and Pauline together. The sequence emits a single completion event and leaves them in the reunion until the coordinator resets or changes stage. Pause freezes the animation. Arcade-style reset restores all rivets and other attempt-local state. An explicit same-stage retry can preserve removed rivets while restoring enemies, pickups, and character state. The main game owns lives and the next difficulty cycle.

### Reference behavior and project tuning

- The annotated arcade routine arms the rivet on contact with its column, then clears the flag and tile span on departure. The guides describe walking or jumping across, and the arcade completion path checks the final rivet without a separate rescue contact. The project uses continuous bridge geometry and verifies a same-route landing for a jumped crossing, so its contact bands and timing are geometric approximations. [Arcade rivet pickup](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#collectEdgeRivet) · [Arcade board completion](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#completeRivetBoardWhenCleared) · [GameFAQs rivet-stage guide](https://gamefaqs.gamespot.com/arcade/584001-donkey-kong/faqs/74551/rivet-stage)
- Arcade references describe opposite-side Firefox spawning, up to five active enemies, gaps stopping their passage, hammer destruction, and safe tactical jumps near Kong alongside lethal contact. The RAM notes describe a spawn request and cooldown. The project uses configurable decisions, a bounded population, replacement timers, safe-landing credit, and vertical falling when support disappears under a Firefox. That fall resolves the reported arcade case where a Firefox can become trapped over an opening. [StrategyWiki walkthrough](https://strategywiki.org/wiki/Donkey_Kong/Walkthrough) · [100m stage reference](https://www.mariowiki.com/100m) · [Arcade-History guide](https://www.arcade-history.com/game/666) · [Arcade RAM notes](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html)
- Arcade board setup restores the eight rivet flags at a rebuild. The project resets the attempt using authored placement counts and a stage seed. The final structure collapse, fallen Kong, reunion, and heart follow the arcade order. The project uses original pose art, authored anchors, a short pixel effect, and configurable phase durations. The arcade continues into later cycles. [Arcade restart routine](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#clearScreenAndSelectIntro) · [Arcade interlude](https://computerarcheology.com/Arcade/DonkeyKong/Code.html#runRivetBoardInterludeFrame) · [Arcade RAM notes](https://computerarcheology.com/Arcade/DonkeyKong/RAMUse.html) · [100m stage reference](https://www.mariowiki.com/100m)

For the course demonstration, trace `RivetStage::update` through a stand-and-leave case, show the same platform index before and after removal, then inspect the pending replacement timers in `StageCombat` and the phase transitions in `CharacterSequence`. [Rivet configuration](LEVEL_INTEGRATION.md#rivet-configuration)

## Gameplay events and coordination

`GameplayEvent` carries its type and optional source data. `barrelId` identifies a barrel, `entityId` identifies a fireball, hammer pickup, or cement tub, and `hazard` and `deathCause` disambiguate combat events. Some events also supply a logical location. Tub IDs identify instances within one attempt. Pickup IDs are assigned from the stage's placement order. Clear the event vector before each tick. The lab emits a reset fact after it resets the stage.

| Implemented event | When to consume it |
| --- | --- |
| `BarrelSpawned` | A barrel enters the active vector as the thrower releases it. The barrel starts moving on the next tick. |
| `PlayerHitByBarrel` | Existing low-level hit fact. `StageCombat` translates this into a death start. Use the death event for lives rather than counting both. |
| `PlayerJumpedOverBarrel` | The player lands safely after an eligible crossing. Use the ID for each separate scoring fact. |
| `PlayerReset` | The lab records a completed reset. Its barrel ID is zero. A production coordinator can emit this event after its own reset. |
| `BlueBarrelReachedOil` | The arriving blue barrel was consumed. `StageCombat` uses this fact to ignite or request an enemy. |
| `OilDrumIgnited` / `FireballSpawned` | First ignition and eventual spawn, respectively. A spawn event identifies the new enemy. |
| `HammerCollected` / `HammerExpired` | Temporary attack begins and ends. Airborne contact emits collection on safe landing. Death clears active and reserved hammers. |
| `HazardDestroyedByHammer` | A barrel, fireball, or cement tub was removed once. Read its hazard kind and source ID together. |
| `CementTubSpawned` / `CementTubConsumed` | A tub appeared at an authored spawn or disappeared into an authored drum destination. The placement index is local to the corresponding list. |
| `PlayerJumpedOverCementTub` | Mario crossed above a tub on the takeoff route and then landed safely on that route. |
| `SpringSpawned` / `SpringRemoved` | A spring entered the active pool or left it after its retirement drop. The placement index identifies the spawner. |
| `PlayerJumpedOverSpring` | Mario crossed above a spring and landed safely on the same fixed route. |
| `RivetRemoved` / `RequiredRivetsCleared` | One bridge disappeared or the final required bridge was removed. The coordinator can start the defeat cue after the final fact. |
| `FirefoxSpawned` / `PlayerJumpedOverFirefox` | A Firefox appeared or Mario landed after a valid clearance. Entity IDs distinguish individual enemies. |
| `PlayerJumpedNearKong` | Mario landed safely after a jump through the authored proximity zone. |
| `PlayerJumpedOverFireball` | A valid fireball clearance was confirmed on landing. |
| `PlayerDeathStarted` / `PlayerDeathAnimationCompleted` | One of each per death, with cause and source ID. The coordinator owns progress after completion. |
| `ItemCollected` | One event per collected placement. Carries `collectibleKind` and `placementIndex`. |
| `StageGoalReached` | A valid authored region was reached. Carries its placement index. The coordinator selects any presentation and progression policy. |
| `CharacterSequenceCompleted` | A departure or final rescue finished. Carries `sequenceKind`. |
| `BarrelConsumedByOil` / `SpringBounced` | A wooden barrel reached a drum, or a spring reached the bottom of its route. These facts support audio cues. `BarrelSpawned` also carries `specialRelease` for blue or downward releases. |

| Future event | Reporting and consumption |
| --- | --- |
| `PlayerDefeatedEnemy` | A future non-hammer defeat can carry the enemy ID for the scoring system. |
| `PlayerRemovedRivet` | The level updates its rivet objective after the qualifying interaction. The coordinator can pass the event to scoring. |
| `LevelCompleted` | The level emits once when conditions are satisfied. The coordinator advances the stage and tells scoring to settle any bonus. |

`Player` owns motion, including the configurable jump arc. `BarrelThrower` owns throw timing, and `Barrel` owns motion against the level's geometry. `GameSession` consumes gameplay event batches and owns score, lives, board bonus and campaign state. `HighScore` loads and saves the personal best on request from `Application`. The HUD displays those values, and Demo uses an independent temporary run. [Scoring and lifecycle](RUN_SCORING.md)

## Stage and asset plan

Start with an original barrel-and-ladder stage. Later original stages can exercise conveyors, elevators, and removable fasteners. Keep stage layouts and artwork original and reuse the shared geometry and event contracts.

Place standalone character art under `assets/sprites/characters/`, environment art under `assets/sprites/levels/`, audio under `assets/audio/`, fonts under `assets/fonts/`, and stage data under `assets/levels/`. Use lowercase, case-matching names and relative paths beneath one asset root. CMake stages runtime audio beside the executable and the manager resolves it through Allegro's resources path. Record the author, source, and license for each imported asset.

The application coordinator supplies confirmed tick events and the final presentation state to `AudioDirector`. It maps an accepted jump, walk and climb frames, character poses, and sequence changes to cues. `AudioManager` owns Allegro's mixer and resources. The gameplay library remains usable without Allegro audio or WAV files, and screen transitions remain coordinator decisions. [Audio architecture and routing](AUDIO.md)

Phase 7A adds a development preflight over the existing stage contracts. Run it outside the fixed-step loop before handing new authored data to `StageGameplay::reset`. The lab is launched explicitly with `--lab` while the production entry remains unavailable. [Startup, event ordering and readiness](INTEGRATION.md)

Phase 7B validates the fixed platform count before copying live lift and rivet geometry. Switch providers with `StageGameplay::reset` before ticking the new geometry. The app processes input events in queue order and drops timer events older than the most recent eight ticks after a stall. Each accepted update still uses 1/60 second. [Reliability audit](RELIABILITY.md)
