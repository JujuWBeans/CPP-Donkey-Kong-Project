#pragma once

#include "gameplay/Barrel.hpp"
#include "gameplay/BarrelThrower.hpp"
#include "gameplay/GameplayEvent.hpp"

#include <cstdint>
#include <optional>

class Player;

struct BarrelCourse {
    ThrowerPlacement thrower;
    BarrelRouting routing;
    std::optional<Rect> oilDrum;
};

struct HazardInput {
    int horizontal = 0;
    int difficulty = 1;
    bool oilLit = false;
    bool automaticSpawn = true;
};

struct BarrelDecisionTrace {
    std::size_t barrelId;
    LadderDecision decision;
};

struct HazardConfig {
    BarrelConfig barrel;
    ThrowerConfig thrower;
    std::size_t maxActive = 4;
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
    void reset();
    void update(const LevelGeometry& level, const BarrelCourse& course,
                const Player& before, const Player& after, double seconds,
                std::vector<GameplayEvent>& events, const HazardInput& input = {});
    bool spawn(const LevelGeometry& level, const BarrelCourse& course, BarrelRelease release,
               std::vector<GameplayEvent>& events);

    bool enabled() const { return enabled_; }
    std::uint32_t seed() const { return config_.seed; }
    BarrelRelease nextRelease(const BarrelCourse& course, int difficulty) const;
    const std::optional<BarrelDecisionTrace>& lastDecision() const { return lastDecision_; }
    const BarrelThrower& thrower() const { return thrower_; }
    const std::vector<Barrel>& barrels() const { return barrels_; }

private:
    HazardConfig config_;
    std::mt19937 random_;
    std::mt19937 timingRandom_;
    std::mt19937 throwRandom_;
    BarrelThrower thrower_;
    std::vector<Barrel> barrels_;
    std::vector<std::size_t> clearedBarrels_;
    std::optional<Point> jumpStart_;
    std::size_t nextId_ = 1;
    std::size_t automaticReleases_ = 0;
    std::optional<BarrelDecisionTrace> lastDecision_;
    bool touching_ = false;
    bool enabled_ = true;
};
