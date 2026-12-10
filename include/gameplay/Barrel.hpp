#pragma once

#include "gameplay/BarrelSteering.hpp"

#include <cstddef>
#include <optional>
#include <random>

struct BarrelConfig {
    double rollingSpeed = 60.0;
    double slopeSpeedFactor = 0.0; // Surface slope sets Y independently of the rolling X step.
    double minRollingSpeed = 30.0;
    double maxRollingSpeed = 62.0;
    double edgeDriftSpeed = 10.0;
    double gravity = 330.0;
    double maxFallSpeed = 142.0;
    double ladderSpeed = 54.0;
    double landingPause = 0.05;
    double throwSpeed = 150.0;
    double wildDrift = 22.0;
    double alignmentTolerance = 2.0;
    double heightTolerance = 1.0;
    double contactTolerance = 0.000001;
    bool reverseAfterEdgeFall = true;
};

enum class BarrelState { Rolling, Falling, Landing, DescendingLadder, Thrown, Inactive };
enum class BarrelColor { Wood, Blue };
enum class BarrelTrajectory { Rolling, Downward };

struct BarrelRelease {
    BarrelColor color = BarrelColor::Wood;
    BarrelTrajectory trajectory = BarrelTrajectory::Rolling;
};

struct BarrelRouting {
    std::vector<std::size_t> eligibleLadders;
    std::vector<int> landingDirections;  // By platform index. Zero uses the default.
};

class Barrel {
public:
    static constexpr double width = 8.0;
    static constexpr double height = 7.0;

    Barrel(std::size_t id, Point contact, int direction, const LevelGeometry& level,
           const BarrelConfig& config, BarrelRelease release = {}, double throwDrift = 0.0);
    std::optional<LadderDecision> update(const LevelGeometry& level, const BarrelRouting& routing,
                const BarrelConfig& config, std::mt19937& random, double seconds,
                const SteeringInput& steering = {});

    std::size_t id() const { return id_; }
    Point contact() const { return contact_; }
    BarrelState state() const { return state_; }
    BarrelColor color() const { return release_.color; }
    BarrelTrajectory trajectory() const { return release_.trajectory; }
    void consume() { state_ = BarrelState::Inactive; }
    int direction() const { return direction_; }
    double rotation() const { return rotation_; }
    Rect hitbox() const;

private:
    std::optional<LadderDecision> roll(const LevelGeometry& level, const BarrelRouting& routing,
              const BarrelConfig& config, std::mt19937& random, double seconds,
              const SteeringInput& steering);
    void fall(const LevelGeometry& level, const BarrelRouting& routing,
              const BarrelConfig& config, double seconds);
    void land(const LevelGeometry& level, const BarrelRouting& routing,
              const BarrelConfig& config, Point contact, bool reverse);

    std::size_t id_;
    Point contact_;
    int direction_;
    BarrelRelease release_;
    BarrelState state_ = BarrelState::Falling;
    Point velocity_{};
    double rotation_ = 0.0;  // signed logical pixels traveled along the surface
    double ladderBottomY_ = 0.0;
    double landingTime_ = 0.0;
    bool fellFromEdge_ = false;
};
