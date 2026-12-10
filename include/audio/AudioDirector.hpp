#pragma once

#include "gameplay/GameplayEvent.hpp"
#include "gameplay/StageObjectives.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

class StageGameplay;

enum class SoundEffect {
    Step, Jump, KongThud, BarrelRelease, SpecialRelease, OilFeed, Ignition, Fireball,
    HammerPickup, Smash, Collectible, Rivet, SpringImpact, Clearance,
    Collapse, KongFall, KongImpact, Count
};

enum class Music {
    Silent, Girders, Conveyor, Elevator, Rivets, Bonus, Hammer,
    Opening, Introduction, Death, StageClear, Reunion, Count
};

enum class AudioScreen { Silent, Opening, Introduction, GameOver };

class AudioOutput {
public:
    virtual ~AudioOutput() = default;
    virtual void play(SoundEffect effect) = 0;
    virtual void selectMusic(Music music) = 0;
    virtual void clearEffects() = 0;
    virtual void setPaused(bool paused) = 0;
};

int soundPriority(SoundEffect effect);
bool loops(Music music);

// Presentation observations from the completed simulation tick.
struct AudioFrame {
    bool grounded = false;
    bool jumping = false;
    bool walking = false;
    bool climbing = false;
    bool hammer = false;
    bool dead = false;
    double motionTime = 0.0;
    std::optional<bool> kongFist;
    std::optional<CharacterSequenceKind> sequence;
    std::optional<KongDefeatPhase> defeatPhase;
    std::optional<int> departurePose;
    std::optional<RescueSignal> rescueSignal;

    static AudioFrame observe(const StageGameplay& stage);
};

class AudioDirector {
public:
    explicit AudioDirector(AudioOutput& output) : output_(output) {}

    void beginStage(Music stageMusic, AudioFrame initial);
    void showScreen(AudioScreen screen);
    void playOpeningEffect(SoundEffect effect);
    void setBonusWarning(bool active);
    void setPaused(bool paused);
    void consume(std::uint64_t tick, double seconds, AudioFrame frame,
                 const std::vector<GameplayEvent>& events);

private:
    void play(SoundEffect effect, double cooldown = 0.0);
    void setMusic(Music music);
    void clear();

    AudioOutput& output_;
    Music stageMusic_ = Music::Silent;
    Music music_ = Music::Silent;
    AudioFrame previous_;
    std::optional<std::uint64_t> lastTick_;
    std::array<double, static_cast<std::size_t>(SoundEffect::Count)> nextCue_{};
    double elapsed_ = 0.0;
    bool active_ = false;
    bool paused_ = false;
    bool bonusWarning_ = false;
};
