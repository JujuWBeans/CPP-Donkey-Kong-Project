#include "gameplay/Hammer.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr double timerTolerance = 1e-9;
}

Hammer::Hammer(HammerConfig config) : config_(config) {}

void Hammer::reset(const std::vector<Point>& positions) {
    clearAttack();
    pickups_.clear();
    for (const auto p : positions) {
        pickups_.push_back({p});
    }
}

void Hammer::clearAttack() {
    remaining_ = 0.0;
    elapsed_ = 0.0;
    pendingPickup_.reset();
}

void Hammer::advance(double seconds, std::vector<GameplayEvent>& events) {
    if (active()) {
        elapsed_ += seconds;
        remaining_ = remaining_ - seconds <= timerTolerance ? 0.0 : remaining_ - seconds;
        if (!active()) {
            events.push_back({GameplayEventType::HammerExpired});
        }
    }
}

bool Hammer::collect(const Player& before, const Player& after, std::vector<GameplayEvent>& events) {
    if (active() || after.state() == PlayerState::Climbing || after.deathCause() != DeathCause::None) {
        return false;
    }
    if (!pendingPickup_) {
        for (std::size_t i = 0; i < pickups_.size(); ++i) {
            auto& pickup = pickups_[i];
            if (pickup.available && sweptOverlap(before.hitbox(), after.hitbox(), pickup.hitbox(),
                                                 pickup.hitbox())) {
                pickup.available = false;
                pendingPickup_ = i;
                break;
            }
        }
    }
    if (!pendingPickup_ || !after.grounded()) {
        return false;
    }
    remaining_ = config_.duration;
    elapsed_ = 0.0;
    events.push_back({GameplayEventType::HammerCollected, 0, *pendingPickup_ + 1});
    pendingPickup_.reset();
    return true;
}

HammerPose Hammer::pose() const {
    if (config_.poseDuration <= 0.0) return HammerPose::Raised;
    return std::fmod(elapsed_ + std::min(timerTolerance, config_.poseDuration * 0.01), config_.poseDuration * 2.0) < config_.poseDuration ?
        HammerPose::Raised : HammerPose::Forward;
}

Rect Hammer::attackBox(Point feet, Facing facing) const {
    return attackBox(feet, facing, pose());
}

Rect Hammer::attackBox(Point feet, Facing facing, HammerPose pose) {
    const bool right = facing == Facing::Right;
    if (pose == HammerPose::Raised) {
        return {feet.x + (right ? -1.0 : -8.0), feet.y - 25.0, 9.0, 7.0};
    }
    return {feet.x + (right ? 5.0 : -15.0), feet.y - 12.0, 10.0, 8.0};
}
