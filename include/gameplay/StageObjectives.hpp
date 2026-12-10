#pragma once

#include "gameplay/GameplayEvent.hpp"

#include <vector>

class Player;
struct BarrelCourse;

enum class RescuePose { Idle, Help, Rescued, Carried };

class RescueActor {
public:
    explicit RescueActor(Point feet) : feet_(feet) {}
    void advance(double seconds) { age_ += seconds; }
    Point feet() const { return feet_; }
    RescuePose pose() const;
    bool alternateHelp() const;

private:
    Point feet_;
    double age_ = 0.0;
};

struct Collectible {
    CollectiblePlacement placement;
    bool available = true;
    double flashRemaining = 0.0;
    Rect hitbox() const;
};

struct SequenceTravel {
    std::size_t throwerIndex;
    Point destination;
    Point carryOffset{10.0, -10.0};
    std::optional<Point> pickupFeet = std::nullopt;
    std::optional<Point> exitVia = std::nullopt;
};

struct CharacterCue {
    CharacterSequenceKind kind;
    double duration = 1.25;
    std::optional<std::size_t> rescueActorIndex = std::nullopt;
    std::optional<SequenceTravel> travel = std::nullopt;
};

struct KongDefeatCue {
    std::size_t rescueActorIndex = 0;
    Point kongLanding;
    Point reunionMario;
    Point reunionPauline;
    double hold = 0.30;
    double fall = 0.85;
    double impactHold = 0.40;
    double reunion = 1.10;
};

enum class KongDefeatPhase { Hold, Falling, Defeated, Reunion };
enum class RescueSignal { Joined, Parted };

class CharacterSequence {
public:
    bool start(CharacterCue cue, const BarrelCourse& course, const std::vector<RescueActor>& actors,
               Point player = {});
    bool startDefeat(KongDefeatCue cue, Point kong, Point player, const std::vector<RescueActor>& actors);
    void advance(double seconds, std::vector<GameplayEvent>& events);
    bool started() const { return cue_.has_value(); }
    bool completed() const { return completed_; }
    double elapsed() const { return elapsed_; }
    const std::optional<CharacterCue>& cue() const { return cue_; }
    std::optional<Point> throwerFeet(std::size_t index) const;
    std::optional<Point> carriedFeet(std::size_t index) const;
    std::optional<KongDefeatPhase> defeatPhase() const;
    std::optional<Point> reunionPlayerFeet() const;
    std::optional<Point> reunionActorFeet(std::size_t index) const;
    bool reunionHeartVisible() const;
    std::optional<RescueSignal> rescueSignal() const;
    Point rescueSignalPosition() const;

private:
    std::optional<CharacterCue> cue_;
    Point origin_{};
    std::optional<Point> pickup_;
    std::optional<KongDefeatCue> defeat_;
    Point playerOrigin_;
    Point actorOrigin_;
    double reunionProgress() const;
    double elapsed_ = 0.0;
    bool completed_ = false;
};

class StageObjectives {
public:
    void reset(const StageMarkers& markers);
    void addCollectible(CollectiblePlacement placement) { collectibles_.push_back({placement}); }
    void update(const LevelGeometry& level, const Player& before, const Player& after,
                double seconds, std::vector<GameplayEvent>& events, bool checkGoals = true);
    const std::vector<RescueActor>& actors() const { return actors_; }
    const std::vector<Collectible>& collectibles() const { return collectibles_; }
    const std::vector<StageGoal>& goals() const { return goals_; }
    const CharacterSequence& sequence() const { return sequence_; }
    CharacterSequence& sequence() { return sequence_; }

private:
    std::vector<RescueActor> actors_;
    std::vector<Collectible> collectibles_;
    std::vector<StageGoal> goals_;
    CharacterSequence sequence_;
    bool goalReported_ = false;
};
