#pragma once

#include "levels/LevelGeometry.hpp"

#include <random>
#include <optional>

struct ThrowerPlacement {
    Point feet;
    Point releaseContact;  // Bottom center of the released barrel.
    int direction = 1;
    std::optional<std::size_t> openingOilDrum = std::nullopt;
};

struct ThrowerConfig {
    double initialDelay = 3.1;
    double minReleaseInterval = 2.85;
    double maxReleaseInterval = 3.20;
    double prepareDuration = 0.40;
    double holdDuration = 0.30;
    double releaseDuration = 0.18;
    double recoveryDuration = 0.34;
};

enum class ThrowerPose { Idle, IdleVariation, Preparing, Holding, Releasing, Recovering };

class BarrelThrower {
public:
    void reset(const ThrowerConfig& config);
    bool update(bool hasCapacity, const ThrowerConfig& config, std::mt19937& random,
                double seconds, double intervalScale = 1.0);

    ThrowerPose pose() const;
    double timeRemaining() const { return remaining_; }
    double timeToRelease(const ThrowerConfig& config) const;
    bool hasReservation() const { return state_ == ThrowerPose::Preparing || state_ == ThrowerPose::Holding; }

private:
    ThrowerPose state_ = ThrowerPose::Idle;
    double remaining_ = 0.0;
    double idleTime_ = 0.0;
    double nextIdle_ = 0.0;
};
