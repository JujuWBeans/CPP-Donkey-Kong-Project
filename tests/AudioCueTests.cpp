#include "audio/AudioDirector.hpp"
#include "gameplay/StageGameplay.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
using Event = GameplayEventType;
using Effect = SoundEffect;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct RecordingOutput : AudioOutput {
    std::vector<Effect> effects;
    std::vector<Music> tracks;
    std::vector<bool> pauses;
    int clears = 0;

    void play(Effect effect) override { effects.push_back(effect); }
    void selectMusic(Music music) override { tracks.push_back(music); }
    void clearEffects() override { ++clears; }
    void setPaused(bool paused) override { pauses.push_back(paused); }
};

struct Lab {
    LevelGeometry level{{0, 0, 224, 256}, {60, 200}, {{{0, 200}, {224, 200}}}, {}};
    BarrelCourse barrels;
    CombatCourse combat;
    StageGameplay gameplay;
    RecordingOutput output;
    AudioDirector director{output};
    std::vector<GameplayEvent> events;
    std::uint64_t id = 0;

    void reset() {
        events.clear();
        gameplay.reset(level, barrels, combat, {}, events);
        director.beginStage(Music::Girders, AudioFrame::observe(gameplay));
    }

    void step(PlayerInput input = {}) {
        events.clear();
        gameplay.update(level, barrels, input, {}, tick, events);
        director.consume(++id, tick, AudioFrame::observe(gameplay), events);
    }
};

void movement() {
    Lab lab;
    lab.reset();
    for (int i = 0; i < 10; ++i) lab.step({1});
    check(lab.output.effects == std::vector{Effect::Step, Effect::Step}, "step on alternating walk frames");
    for (int i = 0; i < 30; ++i) lab.step();
    check(lab.output.effects.size() == 2, "standing still is silent");

    lab.step({0, 0, true});
    for (int i = 0; i < 8; ++i) lab.step({1, 0, true});
    check(lab.output.effects == std::vector{Effect::Step, Effect::Step, Effect::Jump},
          "one jump cue, no repeat attempts or air steps");

    Lab belt;
    belt.level.platforms.front().surfaceVelocity = 30;
    belt.reset();
    for (int i = 0; i < 22; ++i) belt.step();
    check(belt.gameplay.player().feet().x > 60 && belt.output.effects.empty(), "passive belt carry is silent");
}

void climbing() {
    RecordingOutput output;
    AudioDirector audio(output);
    AudioFrame frame;
    frame.grounded = true;
    audio.beginStage(Music::Silent, frame);
    audio.consume(1, tick, frame, {});
    frame.grounded = false;
    frame.climbing = true;
    audio.consume(2, tick, frame, {});
    frame.motionTime = tick;
    audio.consume(3, tick, frame, {});
    frame.motionTime = 0.15;
    audio.consume(4, tick, frame, {});
    audio.consume(5, tick, frame, {});
    frame.hammer = true;
    frame.motionTime = 0.30;
    audio.consume(6, tick, frame, {});
    check(output.effects == std::vector{Effect::Step, Effect::Step},
          "actual climbing start and frame change, with stationary and hammer-blocked inputs silent");
}

void hammerGameplay() {
    Lab lab;
    lab.combat.hammerCenters.push_back({60, 192});
    lab.reset();
    lab.step();
    check(lab.gameplay.combat().hammer().active() && lab.output.tracks.back() == Music::Hammer,
          "a real hammer pickup starts the loop");
    lab.step({0, 0, true});
    check(lab.gameplay.player().grounded() && lab.output.effects == std::vector{Effect::HammerPickup},
          "a hammer-blocked jump is silent");
    for (int i = 0; i < 509; ++i) lab.step();
    check(lab.output.tracks.back() == Music::Hammer, "loop remains active just before simulation expiry");
    for (int i = 0; i < 3; ++i) lab.step();
    check(!lab.gameplay.combat().hammer().active() && lab.output.tracks.back() == Music::Girders,
          "simulation expiration restores stage audio");
}

void confirmedEffects() {
    RecordingOutput output;
    AudioDirector audio(output);
    AudioFrame frame;
    audio.beginStage(Music::Girders, frame);
    GameplayEvent ordinary{Event::BarrelSpawned, 1};
    GameplayEvent special{Event::BarrelSpawned, 2};
    special.specialRelease = true;
    const GameplayEvent smash{Event::HazardDestroyedByHammer, 3, 0, HazardKind::Barrel};
    const GameplayEvent tub{Event::HazardDestroyedByHammer, 0, 3, HazardKind::CementTub};
    const std::vector<GameplayEvent> events{
        ordinary, special, smash, smash, tub, {Event::BarrelConsumedByOil, 4},
        {Event::OilDrumIgnited, 2}, {Event::FireballSpawned, 0, 1}, {Event::FireballSpawned, 0, 2},
        {Event::ItemCollected, 0, 3}, {Event::RivetRemoved, 0, 1},
        {Event::SpringBounced, 0, 1}, {Event::SpringBounced, 0, 2}
    };
    audio.consume(1, tick, frame, events);
    audio.consume(1, tick, frame, events);
    check(output.effects == std::vector{Effect::BarrelRelease, Effect::SpecialRelease, Effect::Smash,
                                        Effect::Smash, Effect::OilFeed, Effect::Ignition, Effect::Fireball,
                                        Effect::Collectible, Effect::Rivet, Effect::SpringImpact},
          "confirmed effects, duplicate protection, throttling and separate oil feed");
    audio.consume(2, tick, frame, {{Event::SpringBounced, 0, 1}});
    check(output.effects.size() == 10, "spring cooldown survives the next update");
    frame.kongFist = false;
    audio.consume(3, tick, frame, {});
    audio.consume(4, tick, frame, {});
    frame.kongFist = true;
    audio.consume(5, tick, frame, {});
    check(std::count(output.effects.begin(), output.effects.end(), Effect::KongThud) == 2, "Kong pose edges");
}

void musicAndSequences() {
    RecordingOutput output;
    AudioDirector audio(output);
    AudioFrame frame;
    frame.grounded = true;
    audio.beginStage(Music::Conveyor, frame);
    frame.hammer = true;
    audio.consume(1, tick, frame, {{Event::HammerCollected}});
    audio.setBonusWarning(true);
    audio.setPaused(true);
    AudioFrame paused = frame;
    paused.hammer = false;
    audio.consume(2, tick, paused, {{Event::HammerExpired}});
    check(output.tracks == std::vector{Music::Conveyor, Music::Hammer}, "pause prevents a state advance");
    audio.setPaused(false);
    audio.consume(2, tick, frame, {});
    frame.hammer = false;
    audio.consume(3, tick, frame, {{Event::HammerExpired}});
    check(output.tracks.back() == Music::Bonus && output.pauses == std::vector{true, false},
          "expiry restores the applicable bonus loop after pause");
    audio.setBonusWarning(false);
    audio.consume(4, tick, frame, {});
    check(output.tracks.back() == Music::Conveyor, "restore configured stage loop");
    frame.hammer = true;
    audio.consume(5, tick, frame, {});
    frame.dead = true;
    audio.consume(6, tick, frame, {{Event::PlayerDeathStarted}, {Event::BarrelSpawned, 1}});
    audio.consume(7, tick, frame, {{Event::PlayerDeathStarted}});
    check(output.tracks.back() == Music::Death && std::count(output.tracks.begin(), output.tracks.end(), Music::Death) == 1,
          "death interrupts hammer once");
    check(output.effects == std::vector{Effect::HammerPickup} && output.clears == 2, "death clears ordinary effects");

    frame = {};
    audio.beginStage(Music::Rivets, frame);
    frame.hammer = true;
    frame.sequence = CharacterSequenceKind::KongDefeat;
    frame.defeatPhase = KongDefeatPhase::Hold;
    audio.consume(1, tick, frame, {{Event::RequiredRivetsCleared}, {Event::RivetRemoved}, {Event::RivetRemoved}});
    check(output.tracks.back() == Music::Silent, "final rivet interrupts stage audio");
    frame.defeatPhase = KongDefeatPhase::Falling;
    audio.consume(2, tick, frame, {{Event::FirefoxSpawned}});
    frame.defeatPhase = KongDefeatPhase::Defeated;
    audio.consume(3, tick, frame, {});
    frame.defeatPhase = KongDefeatPhase::Reunion;
    audio.consume(4, tick, frame, {});
    audio.consume(5, tick, frame, {});
    check(output.tracks.back() == Music::Reunion && output.effects == std::vector{
              Effect::HammerPickup, Effect::Rivet, Effect::Collapse, Effect::KongFall, Effect::KongImpact},
          "final removal, collapse, falling, impact and reunion follow the timeline");
    audio.beginStage(Music::Elevator, {});
    frame.sequence = CharacterSequenceKind::KongDeparture;
    frame.defeatPhase.reset();
    frame.departurePose = 1;
    audio.consume(1, tick, frame, {});
    check(output.tracks.back() == Music::StageClear && output.effects.back() == Effect::KongThud,
          "ordinary clear uses departure music and a carrying pose cue");
    audio.showScreen(AudioScreen::GameOver);
    audio.consume(2, tick, {}, {});
    check(output.tracks.back() == Music::Silent && !loops(Music::Death) && !loops(Music::Reunion) &&
          loops(Music::Hammer), "screen control, reset and one-shot playback modes");
    check(soundPriority(Effect::Smash) > soundPriority(Effect::Step), "hammer smashes outrank steps");
}
}

int main() {
    try {
        movement();
        climbing();
        hammerGameplay();
        confirmedEffects();
        musicAndSequences();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
