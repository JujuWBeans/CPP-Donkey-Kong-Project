# Phase 6B arcade audio

## Initial audit

`feature/arcade-audio` started at `09242ec`, the Visual Polish merge. Allegro core and primitives were linked. Audio and acodec 5.2.11 were installed with Windows UCRT64. The project had no audio code or runtime assets. The gameplay lab already exposed the player, hammer, Kong poses, spawn and collision events, and character sequences. The existing level contracts and teammate platform renderer remain the production handoff. All seven baseline test suites passed.

## Arcade evidence and project choices

| Area | 1981 US arcade evidence | Phase 6B choice |
| --- | --- | --- |
| Walking, climbing, jumping | The arcade listing shows a short walk latch tied to the walk cycle and reused on alternating ladder steps. Board audio references identify a dedicated jump circuit. | Use one dry step effect for both motions and a separate rising jump sound. Use the project's animation clock for cadence. |
| Stage music, hammer and low bonus | The listing shows separate background commands for 25m, 50m, 75m and 100m, a temporary hammer tune with saved background selection, and a low-bonus background command. | Four sparse original loops, an energetic hammer loop and a reusable low-bonus loop. The production coordinator supplies the warning flag. |
| Kong and opening | The opening has a climb sequence with timed Kong impacts and an electronic flourish. The subsequent height screen starts a level tune. | Provide original opening and introduction cues. Use a short low thud for chest poses and moving departure frames. The production opener may trigger that effect on its own impact frames. |
| Hammer, items and clearance | The arcade recordings catalog includes hammer smash, item pickup and a barrel-clearance sound. The listing shows hammer touch activating the tune after the landing hold, and a hit-effect branch that plays a priority sound and gates ordinary updates. | Pickups and destruction use confirmed facts with an immediate original cue. The game retains its existing visual flash and 512-step hammer lifetime. Phase 6B adds no hit-stop. |
| Springs, barrels and oil | The arcade listing shows spring bounce/wrap and drop triggers. The references used here do not establish a continuous barrel, fire or machinery loop or dedicated effects for every modern lab event. | Use a quiet, rate-limited spring impact and brief cues for release, oil feed, ignition and confirmed emergence. Ordinary rolling, barrel landings, conveyor movement, ladder retraction and burning oil stay silent. |
| Death, victory and game over | The arcade listing shows death silencing prior channels, a departure and a distinct rivet ending. Its game-over handler silences audio as the last life ends. The recordings catalog lists death and two win cues. | A death one-shot, a stage-clear one-shot, and a collapse, fall, impact and reunion sequence. Game over is a silent screen state. Exact rivet, chest beat, fireball and fall cue timbres are project choices. |

Research references are the [annotated 1981 arcade listing](https://www.computerarcheology.com/Arcade/DonkeyKong/Code.html), [MAME's arcade board audio notes](https://github.com/mamedev/mame/blob/master/src/mame/nintendo/dkong_a.cpp), [Braze hardware notes for DK and DK Jr.](https://www.brasington.org/arcade/tech/dkj/) and [Classic Gaming's arcade recording catalog](https://www.classicgaming.cc/classics/donkey-kong/sounds). The linked [soundtrack video](https://www.youtube.com/watch?v=GKYUNtGrShc) was inaccessible during research. The implementation uses newly written phrases and waveforms. [Audio provenance and license](../assets/audio/LICENSES.md)

## Effect inventory

Paths are relative to `assets/audio/sfx/`. Event-only cues use successful gameplay events. The same tick cannot be replayed, and repeated copies of an event within a tick are coalesced by event type and identity.

| WAV | Trigger |
| --- | --- |
| `mario/step.wav` | Alternate walk poses during self-propelled walking, and actual vertical climbing when the shared climb frame changes. Conveyor and elevator carry stay silent. |
| `mario/jump.wav` | Grounded-to-jumping transition after a permitted takeoff. |
| `kong/thud.wav` | Chest beat pose edge, alternating carrying pose during departure, or production opening frame hook. |
| `hazards/barrel_release.wav` | Confirmed regular wooden barrel release. |
| `hazards/special_release.wav` | Confirmed blue or downward release. |
| `hazards/oil_feed.wav` | Confirmed wood/blue barrel or cement tub consumption. |
| `hazards/ignition.wav` | A previously unlit oil drum begins ignition. Stages configured to start lit skip this cue. |
| `hazards/fireball.wav` | Confirmed fireball or Firefox spawn, including replacement and stage entry. Population-limit rejections publish no spawn event. |
| `items/hammer_pickup.wav` | Hammer activation. Grounded contact starts immediately and airborne contact waits for a safe landing. |
| `hazards/smash.wav` | Confirmed hammer destruction of an eligible barrel, fireball, Firefox or cement tub. |
| `items/collectible.wav` | Confirmed purse, hat or parasol collection. |
| `items/rivet.wav` | Confirmed bridge removal, including the final rivet. |
| `hazards/spring_impact.wav` | Confirmed return to the bounce route's bottom, rate-limited across all springs. |
| `items/clearance.wav` | An existing safe-landing clearance or Kong proximity event. Scoring uses its own event listener. |
| `kong/collapse.wav` | The defeat sequence enters its falling phase and girder collapse begins. |
| `kong/fall.wav` | The same phase starts the falling glide. |
| `kong/impact.wav` | The defeated pose begins. |

## Music inventory and priority

Paths are relative to `assets/audio/music/`.

| WAV | Playback |
| --- | --- |
| `stages/girders.wav` | 25m loop |
| `stages/conveyor.wav` | 50m loop |
| `stages/elevator.wav` | 75m loop |
| `stages/rivets.wav` | 100m loop |
| `stages/bonus.wav` | Low-bonus warning loop |
| `hammer/hammer.wav` | Hammer loop for the simulation's active interval, about 8.53 seconds at 60 Hz |
| `sequences/opening.wav` | Opening one-shot, selected on screen entry |
| `sequences/introduction.wav` | Height-screen one-shot, selected on screen entry |
| `sequences/death.wav` | Death animation one-shot |
| `sequences/stage_clear.wav` | Ordinary stage victory and Kong departure one-shot |
| `sequences/reunion.wav` | Final reunion one-shot, selected at the start of the reunion animation |

The priority during play is death, character sequence, hammer, low bonus, then stage track. Death and victory clear earlier effects. The final rivet cue carries into a short quiet hold followed by collapse, fall and impact. The mixer clears lingering effects when reunion begins. Ordinary completion uses the departure cue and related pose sounds. Opening, introduction, silent screens and game over are explicitly selected by the coordinator. Music remains in one playback instance, so changing tracks replaces the old one. Stage music starts from its beginning after a temporary override. The mixer pauses in place while the lab is paused, out of focus, or showing the sprite preview. Reset and lab switching clear voices before choosing the next track.

## Backend and build

`AudioDirector` routes typed gameplay facts and detects frame edges at the end of the simulation tick. It can run against any `AudioOutput`, including the recording test double. `AudioManager` implements this interface using Allegro. It installs the audio driver and sample codecs once per app and owns a voice, mixer, sample cache, a music instance and a bounded pool of effects instances. The default pool is six voices and a caller may request one to sixteen. Quiet repetitive sounds lose slots to important cues. When every slot is busy, a higher-priority effect can replace the oldest lowest-priority effect. Important effects may also replace their own priority. A short cooldown limits repeated releases, oil feeds, spawns, spring impacts and clearances.

CMake copies `assets/audio` beside `arcade_foundation`; the manager locates it through Allegro's resources directory. Use the existing Allegro package and the audio/acodec pkg-config modules in the [README](../README.md). Once cached, WAVs require no disk access during a fixed tick. The backend logs missing files once at startup. A setup failure leaves a silent backend. Device playback and disconnect behavior depend on Allegro and the OS; playback faults the addon reports are logged once. There is no live-device reinitialization. On Windows, when no explicit Allegro driver is configured, startup prefers Allegro's OpenAL backend and falls back to Allegro's default driver if installation fails. The Windows default driver opened a device during testing but did not advance the mixer in this environment. OpenAL advanced it and produced signal. macOS uses Allegro's default driver. [Allegro audio reference](https://liballeg.org/a5docs/trunk/audio.html)

The three volume buses accept `0.0f` to `1.0f`. Invalid finite values clamp to the nearest bound and nonfinite values become zero. Each bus has its own mute. The controls change mixer or instance gain and leave playback position and gameplay state alone. RAII releases instances before samples and releases the mixer and voice before the addon and Allegro system.

## Production handoff

Create a single manager and director after Allegro initialization. Keep them alongside the screen coordinator and destroy them before Allegro. On each stage reset or respawn, choose the stage's track and submit reset events if the stage primes enemies. On each active tick, clear the reusable event vector, update gameplay, start any character sequence chosen by the screen coordinator, then send the entire batch to the director once. Use an increasing tick ID within a stage.

```cpp
// After al_init(), before entering the application's loop:
AudioManager audio;
AudioDirector cues(audio);
std::uint64_t audioTick = 0;

// On screen entry and selected opening animation frames:
cues.showScreen(AudioScreen::Opening);
audio.play(SoundEffect::KongThud); // Optional, exactly on a stomp frame.
cues.showScreen(AudioScreen::Introduction);

// After the coordinator resets StageGameplay. Keep the reset event batch.
auto initial = AudioFrame::observe(stage);
cues.beginStage(Music::Conveyor, initial);
cues.consume(++audioTick, 0.0, initial, events);

// At the end of each active simulation tick. The bonus timer belongs to the coordinator.
cues.setBonusWarning(bonusWarningActive);
cues.consume(++audioTick, secondsPerTick, AudioFrame::observe(stage), events);

// When pause/focus changes, alongside the simulation pause policy:
cues.setPaused(paused || !focused);

// When settings or the production screen change:
audio.setVolume(VolumeBus::Music, 0.65f);
audio.setMuted(VolumeBus::Effects, effectsMuted);
cues.showScreen(AudioScreen::GameOver);
```

The coordinator still owns lives, scoring, the bonus timer, and stage changes. Switch statements may ignore the two added facts `BarrelConsumedByOil` and `SpringBounced`. The `specialRelease` field of a `BarrelSpawned` event is true for blue or downward releases. These report presentation facts. Existing score event timing remains tied to confirmed gameplay, including safe landings. [Level integration](LEVEL_INTEGRATION.md)

## Validation and course review

Run `ctest --test-dir build --output-on-failure` for the gameplay regression suites, the recording-backend tests and the silent backend test. Run `./build/audio_manager_tests.exe --device` on Windows or `./build/audio_manager_tests --device` on macOS for the optional device and asset smoke test. On Windows the two audio suites and seven gameplay suites pass. Native playback validation checks the mixer signal, pause cursor, gain, replacement priority, and non-looping death. The missing-asset smoke used a temporary copy with one effect and one track removed. A subjective listening pass and a native macOS run are still needed.

In the lab, use F10 to toggle master mute and F11/F12 to adjust master volume. Use F3 to see gameplay state while listening. Walk, jump, and start and stop on the first ladder. Disable automatic throws with T and use C to hear a blue release, ignition and subsequent fireball spawn. Collect the floor hammer and listen through expiry, then try a successful smash. Use R to reset during the loop. Use F6 and F7 to hear stage changes and spring impacts, and F8 to listen through the final rivet and reunion. Check P, focus loss, mute, and Escape during a music loop. Use the V preview for a separate rescue check.

For the course demo, review the enum-to-file mappings and ownership in `AudioManager.cpp`, then trace one jump and one hammer strike through `AudioDirector.cpp`. The useful C++ examples are enum-based dispatch, virtual interfaces and a recording test double, RAII with custom deleters, standard array and vector storage, and bounded resource reuse. In the generator, compare one sweep with the layered hammer loop to see how waveform choice, envelope, rests and peak limits affect the result. Personally listen to the transition mix and adjust one authored cue or document a reproducible issue before the demonstration.
