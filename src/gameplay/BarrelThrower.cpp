#include "gameplay/BarrelThrower.hpp"

#include <algorithm>
#include <cmath>

void BarrelThrower::reset(const ThrowerConfig& config) {
    state_ = ThrowerPose::Idle;
    idleTime_ = 0.0;
    remaining_ = std::max(0.0, config.initialDelay - config.prepareDuration - config.holdDuration);
    nextIdle_ = 0.0;
}

ThrowerPose BarrelThrower::pose() const {
    if (state_ == ThrowerPose::Idle && std::fmod(idleTime_, 1.6) >= 1.25) {
        return ThrowerPose::IdleVariation;
    }
    return state_;
}

double BarrelThrower::timeToRelease(const ThrowerConfig& config) const {
    if (state_ == ThrowerPose::Holding) return remaining_;
    if (state_ == ThrowerPose::Preparing) return remaining_ + config.holdDuration;
    const double recovery = state_ == ThrowerPose::Releasing ? config.recoveryDuration : 0.0;
    const double idle = state_ == ThrowerPose::Idle ? 0.0 : nextIdle_;
    return remaining_ + recovery + idle + config.prepareDuration + config.holdDuration;
}

bool BarrelThrower::update(bool hasCapacity, const ThrowerConfig& config, std::mt19937& random,
                           double seconds, double intervalScale) {
    remaining_ = std::max(0.0, remaining_ - seconds);
    if (state_ == ThrowerPose::Idle) {
        idleTime_ += seconds;
        if (remaining_ == 0.0 && hasCapacity) {
            state_ = ThrowerPose::Preparing;
            remaining_ = config.prepareDuration;
        }
        return false;
    }
    if (remaining_ > 0.0) {
        return false;
    }
    switch (state_) {
    case ThrowerPose::Preparing:
        state_ = ThrowerPose::Holding;
        remaining_ = config.holdDuration;
        break;
    case ThrowerPose::Holding: {
        if (!hasCapacity) {
            return false;
        }
        state_ = ThrowerPose::Releasing;
        remaining_ = config.releaseDuration;
        const double interval = intervalScale * std::uniform_real_distribution<double>(
            config.minReleaseInterval, config.maxReleaseInterval)(random);
        nextIdle_ = std::max(0.0, interval - config.prepareDuration - config.holdDuration -
                                   config.releaseDuration - config.recoveryDuration);
        return true;
    }
    case ThrowerPose::Releasing:
        state_ = ThrowerPose::Recovering;
        remaining_ = config.recoveryDuration;
        break;
    case ThrowerPose::Recovering:
        state_ = ThrowerPose::Idle;
        remaining_ = nextIdle_;
        idleTime_ = 0.0;
        break;
    case ThrowerPose::Idle:
    case ThrowerPose::IdleVariation:
        break;
    }
    return false;
}
