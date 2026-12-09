#include "gameplay/Barrel.hpp"

#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace {
using surface_collision::firstLanding;
using surface_collision::followSurface;
using surface_collision::supportAt;

const Ladder* nextLadder(const LevelGeometry& level, const std::vector<std::size_t>& eligible,
                         Point start, Point end, int direction, double tolerance) {
    const Ladder* nearest = nullptr;
    for (const auto index : eligible) {
        if (index >= level.ladders.size()) {
            continue;
        }
        const auto& ladder = level.ladders[index];
        const double distance = (ladder.centerX - start.x) * direction;
        if (distance <= 0 || (end.x - ladder.centerX) * direction < 0 ||
            (nearest && (nearest->centerX - start.x) * direction <= distance) ||
            ladder.width <= 0 || ladder.bottomY <= ladder.topY) {
            continue;
        }
        const auto top = followSurface(level, start, ladder.centerX, tolerance);
        if (top.x == ladder.centerX && surface_collision::near(top.y, ladder.topY, tolerance)) {
            nearest = &ladder;
        }
    }
    return nearest;
}
}  // namespace

Barrel::Barrel(std::size_t id, Point contact, int direction, const LevelGeometry& level,
               const BarrelConfig& config, BarrelRelease release, double throwDrift)
    : id_(id), contact_(contact), direction_(direction < 0 ? -1 : 1), release_(release) {
    if (release_.trajectory == BarrelTrajectory::Downward) {
        state_ = BarrelState::Thrown;
        velocity_ = {throwDrift, config.throwSpeed};
    } else if (const auto* surface = supportAt(level, contact_, 0, config.contactTolerance)) {
        contact_.y = surface->heightAt(contact_.x);
        state_ = BarrelState::Rolling;
    }
}

Rect Barrel::hitbox() const {
    // Inset the 10 x 8 sprite's sides and top without moving its platform contact.
    return {contact_.x - width / 2.0, contact_.y - height, width, height};
}

std::optional<LadderDecision> Barrel::update(const LevelGeometry& level, const BarrelRouting& routing,
                    const BarrelConfig& config, std::mt19937& random, double seconds,
                    const SteeringInput& steering) {
    std::optional<LadderDecision> decision;
    switch (state_) {
    case BarrelState::Rolling:
        decision = roll(level, routing, config, random, seconds, steering);
        break;
    case BarrelState::Falling:
        fall(level, routing, config, seconds);
        break;
    case BarrelState::Thrown:
        contact_.x += velocity_.x * seconds;
        contact_.y += velocity_.y * seconds;
        rotation_ += seconds * 24.0;
        break;
    case BarrelState::Landing:
        landingTime_ -= seconds;
        if (landingTime_ <= 0.0) {
            state_ = BarrelState::Rolling;
        }
        break;
    case BarrelState::DescendingLadder:
        contact_.y = std::min(ladderBottomY_, contact_.y + config.ladderSpeed * seconds);
        if (contact_.y == ladderBottomY_) {
            if (supportAt(level, contact_, 0, config.contactTolerance)) {
                land(level, routing, config, contact_, false);
            } else {
                state_ = BarrelState::Falling;
            }
        }
        break;
    case BarrelState::Inactive:
        return std::nullopt;
    }

    const auto box = hitbox();
    const auto& bounds = level.playfield;
    if (box.y >= bounds.y + bounds.height || box.x + box.width <= bounds.x ||
        box.x >= bounds.x + bounds.width) {
        state_ = BarrelState::Inactive;
    }
    return decision;
}

std::optional<LadderDecision> Barrel::roll(const LevelGeometry& level, const BarrelRouting& routing,
                 const BarrelConfig& config, std::mt19937& random, double seconds,
                 const SteeringInput& steering) {
    const Point start = contact_;
    const auto* platform = supportAt(level, start, direction_, config.contactTolerance);
    double speed = config.rollingSpeed;
    if (platform) {
        const auto& left = platform->left;
        const auto& right = platform->right;
        const double grade = direction_ * (right.y - left.y) / (right.x - left.x);
        speed += grade * config.slopeSpeedFactor;
    }
    speed = std::clamp(speed, config.minRollingSpeed, config.maxRollingSpeed);
    const double target = start.x + direction_ * speed * seconds;
    const Point reached = followSurface(level, start, target, config.contactTolerance);

    // Each strictly forward center crossing makes one decision, in travel order.
    std::optional<LadderDecision> decision;
    Point probe = start;
    while (const auto* ladder = nextLadder(level, routing.eligibleLadders, probe, reached,
                                           direction_, config.contactTolerance)) {
        probe = followSurface(level, probe, ladder->centerX, config.contactTolerance);
        const bool valid = (ladder->connected() || (!ladder->complete && ladder->barrelPathOnIncomplete)) &&
            supportAt(level, {ladder->centerX, ladder->bottomY}, direction_, config.contactTolerance);
        decision = decideLadder(static_cast<std::size_t>(ladder - level.ladders.data()), probe, valid,
                                steering, config.alignmentTolerance, config.heightTolerance, random);
        if (decision->descends()) {
            rotation_ += probe.x - start.x;
            contact_ = probe;
            ladderBottomY_ = ladder->bottomY;
            state_ = BarrelState::DescendingLadder;
            return decision;
        }
    }

    contact_ = reached;
    rotation_ += reached.x - start.x;
    if (reached.x != target) {
        const double remaining = seconds - std::abs(reached.x - start.x) / speed;
        state_ = BarrelState::Falling;
        fellFromEdge_ = true;
        fall(level, routing, config, remaining);
    }
    return decision;
}

void Barrel::fall(const LevelGeometry& level, const BarrelRouting& routing,
                  const BarrelConfig& config, double seconds) {
    velocity_.y = std::min(config.maxFallSpeed, velocity_.y + config.gravity * seconds);
    velocity_.x = direction_ * config.edgeDriftSpeed;
    const Point next{contact_.x + velocity_.x * seconds, contact_.y + velocity_.y * seconds};
    if (const auto landing = firstLanding(level, contact_, next, config.contactTolerance)) {
        land(level, routing, config, *landing, fellFromEdge_ && config.reverseAfterEdgeFall);
    } else {
        contact_ = next;
    }
}

void Barrel::land(const LevelGeometry& level, const BarrelRouting& routing,
                  const BarrelConfig& config, Point contact, bool reverse) {
    contact_ = contact;
    if (reverse) {
        direction_ = -direction_;
    }
    if (const auto* surface = supportAt(level, contact_, 0, config.contactTolerance)) {
        contact_.y = surface->heightAt(contact_.x);
        const auto index = static_cast<std::size_t>(surface - level.platforms.data());
        if (index < routing.landingDirections.size() && routing.landingDirections[index] != 0) {
            direction_ = routing.landingDirections[index] < 0 ? -1 : 1;
        }
    }
    velocity_ = {};
    fellFromEdge_ = false;
    landingTime_ = config.landingPause;
    state_ = landingTime_ > 0.0 ? BarrelState::Landing : BarrelState::Rolling;
}
