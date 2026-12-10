#pragma once

#include "gameplay/Barrel.hpp"
#include "gameplay/BarrelThrower.hpp"
#include "gameplay/GameplayEvent.hpp"
#include "gameplay/HitboxCollision.hpp"

#include <cstdint>
#include <optional>

class Player;

struct BarrelCourse {
    std::vector<ThrowerPlacement> throwers;
    BarrelRouting routing{};
    std::vector<Rect> oilDrums{};
};

struct BarrelEmitter {
    BarrelThrower thrower;
    std::size_t releases = 0;
};

struct HazardInput {
    int horizontal = 0;
    int difficulty = 1;
    bool oilLit = false;
    bool automaticSpawn = true;
    bool allowBlue = true;
    std::optional<HitboxSweep> hammer = std::nullopt;
    std::optional<double> remainingBonusFraction = std::nullopt;
    bool automaticStageSpawns = true;
};

struct BarrelDecisionTrace {
    std::size_t barrelId;
    LadderDecision decision;
};

struct HazardConfig {
    BarrelConfig barrel;
    ThrowerConfig thrower;
    std::size_t maxActive = 10; // Active barrels plus claimed release slots.
    double maxJumpClearance = 10.0;
    std::uint32_t seed = 3150;
    std::size_t blueEvery = 8;
    std::size_t wildEveryLow = 7;
    std::size_t wildEveryMid = 6;
    std::size_t wildEveryHigh = 5;
};

class BarrelHazards {
public:
    explicit BarrelHazards(HazardConfig config = {});
    void setEnabled(bool enabled);
    void allowReleases(bool allowed) { releasesAllowed_ = allowed; }
    void reset();
    void reset(const BarrelCourse& course);
    void update(const LevelGeometry& level, const BarrelCourse& course,
                const Player& before, const Player& after, double seconds,
                std::vector<GameplayEvent>& events, const HazardInput& input = {});
    bool spawn(const LevelGeometry& level, const BarrelCourse& course, BarrelRelease release,
               std::vector<GameplayEvent>& events, std::size_t throwerIndex = 0);
    bool spawnAt(const LevelGeometry& level, Point contact, int direction, BarrelRelease release,
                 std::vector<GameplayEvent>& events);

    bool enabled() const { return enabled_; }
    std::uint32_t seed() const { return config_.seed; }
    BarrelRelease nextRelease(const BarrelCourse& course, int difficulty, bool allowBlue = true,
                              std::size_t throwerIndex = 0) const;
    const std::optional<BarrelDecisionTrace>& lastDecision() const { return lastDecision_; }
    const std::vector<BarrelDecisionTrace>& tickDecisions() const { return tickDecisions_; }
    const std::vector<BarrelEmitter>& emitters() const { return emitters_; }
    const std::vector<Barrel>& barrels() const { return barrels_; }
    std::size_t occupiedSlots() const;
    std::optional<double> releaseEstimate() const;

private:
    bool releaseAt(const LevelGeometry& level, Point contact, int direction, BarrelRelease release,
                   const Rect* oilTarget, std::optional<std::size_t> emitter,
                   std::vector<GameplayEvent>& events);
    HazardConfig config_;
    std::mt19937 random_;
    std::mt19937 timingRandom_;
    std::mt19937 throwRandom_;
    std::vector<BarrelEmitter> emitters_;
    std::vector<Barrel> barrels_;
    std::vector<std::size_t> clearedBarrels_;
    std::optional<Point> jumpStart_;
    std::size_t nextId_ = 1;
    std::optional<BarrelDecisionTrace> lastDecision_;
    std::vector<BarrelDecisionTrace> tickDecisions_;
    bool touching_ = false;
    bool enabled_ = true;
    bool releasesAllowed_ = true;
};
