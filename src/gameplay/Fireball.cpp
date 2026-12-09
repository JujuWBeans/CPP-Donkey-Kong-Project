#include "gameplay/Fireball.hpp"

#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace {
using surface_collision::followSurface;
using surface_collision::near;
using surface_collision::supportAt;

bool chance(int percent, int difficulty, int step, std::mt19937& random) {
    const int threshold = std::clamp(percent + (std::clamp(difficulty, 1, 5) - 1) * step, 0, 100);
    return std::uniform_int_distribution<int>(0, 99)(random) < threshold;
}

const Ladder* nextLadder(const LevelGeometry& level, const std::vector<std::size_t>& eligible,
                         Point from, Point to, int direction, bool upward) {
    const Ladder* nearest = nullptr;
    for (auto index : eligible) {
        if (index >= level.ladders.size()) {
            continue;
        }
        const auto& ladder = level.ladders[index];
        const double distance = (ladder.centerX - from.x) * direction;
        if (distance <= 0.0 || (to.x - ladder.centerX) * direction < 0.0 ||
            !ladder.connected() || ladder.width <= 0.0 || ladder.topY >= ladder.bottomY ||
            (nearest && distance >= (nearest->centerX - from.x) * direction)) {
            continue;
        }
        const auto entrance = followSurface(level, from, ladder.centerX);
        const double sourceY = upward ? ladder.bottomY : ladder.topY;
        const double targetY = upward ? ladder.topY : ladder.bottomY;
        if (entrance.x == ladder.centerX && near(entrance.y, sourceY) &&
            (supportAt(level, {ladder.centerX, targetY}, 1) ||
             supportAt(level, {ladder.centerX, targetY}, -1))) {
            nearest = &ladder;
        }
    }
    return nearest;
}
}  // namespace

Fireball::Fireball(std::size_t id, Point feet, int direction, const FireballConfig& config, FlameKind kind)
    : id_(id), kind_(kind), feet_(feet), direction_(direction < 0 ? -1 : 1),
      stateTime_(config.emergeDuration), decisionTime_(config.decisionInterval) {}

Rect Fireball::hitbox() const {
    return {feet_.x - 4.0, feet_.y - 9.0, 8.0, 9.0};
}

void Fireball::turn(const FireballConfig& config, FireballDecision reason) {
    direction_ = -direction_;
    state_ = FireballState::Turning;
    stateTime_ = config.turnDuration;
    decisionTime_ = config.decisionInterval;
    lastDecision_ = reason;
}

void Fireball::update(const LevelGeometry& level, const std::vector<std::size_t>& eligible,
                      Point playerFeet, int difficulty, const FireballConfig& config,
                      std::mt19937& random, double seconds) {
    age_ += seconds;
    if (state_ == FireballState::Retired) {
        return;
    }
    if (kind_ == FlameKind::Firefox && !activeLadder() && !supportAt(level, feet_)) {
        state_ = FireballState::Falling;
        fallSpeed_ = std::min(140.0, fallSpeed_ + 380.0 * seconds);
        const Point next{feet_.x, feet_.y + fallSpeed_ * seconds};
        if (const auto landed = surface_collision::firstLanding(level, feet_, next)) {
            feet_ = *landed;
            fallSpeed_ = 0.0;
            turn(config, FireballDecision::EdgeTurn);
        } else {
            feet_ = next;
            if (feet_.y >= level.playfield.y + level.playfield.height + 9.0) {
                state_ = FireballState::Retired;
            }
        }
        return;
    }
    if (state_ == FireballState::Emerging || state_ == FireballState::Turning) {
        stateTime_ -= seconds;
        if (stateTime_ <= 0.0) {
            state_ = FireballState::Walking;
        }
        return;
    }
    if (state_ == FireballState::ClimbingUp || state_ == FireballState::ClimbingDown) {
        const auto& ladder = level.ladders[ladderIndex_];
        const bool up = state_ == FireballState::ClimbingUp;
        const double target = up ? std::min(feet_.y, ladder.accessibleTopY()) : ladder.bottomY;
        const double distance = target - feet_.y;
        const double step = config.climbSpeed * seconds;
        if (std::abs(distance) <= step) {
            feet_.y = target;
            if (up && !ladder.connected()) {
                return;
            }
            state_ = FireballState::Walking;
            decisionTime_ = config.decisionInterval;
            if (!supportAt(level, feet_, direction_)) {
                turn(config, FireballDecision::EdgeTurn);
            }
        } else {
            feet_.y += std::copysign(step, distance);
        }
        return;
    }

    decisionTime_ -= seconds;
    if (decisionTime_ <= 0.0) {
        decisionTime_ = config.decisionInterval;
        if ((playerFeet.x - feet_.x) * direction_ < -config.horizontalDeadZone &&
            supportAt(level, feet_, -direction_)) {
            if (chance(config.pursuitPercent, difficulty, config.difficultyStep, random)) {
                turn(config, FireballDecision::PursuitTurn);
                return;
            }
            lastDecision_ = FireballDecision::KeptCourse;
        }
    }

    const auto* surface = supportAt(level, feet_, direction_);
    // Leave enough own traction to turn away from a moving belt at its edge.
    const double carry = surface ? surface->surfaceVelocity * direction_ : 0.0;
    const double speed = std::max(config.walkSpeed * 0.25, config.walkSpeed + carry);
    const double x = feet_.x + direction_ * speed * seconds;
    const Point reached = followSurface(level, feet_, x);
    const double floorDelta = playerFeet.y - feet_.y;
    if (std::abs(floorDelta) > config.floorDeadZone) {
        const bool upward = floorDelta < 0.0;
        if (const auto* ladder = nextLadder(level, eligible, feet_, reached, direction_, upward)) {
            if (chance(config.ladderPercent, difficulty, config.difficultyStep, random)) {
                feet_ = {ladder->centerX, upward ? ladder->bottomY : ladder->topY};
                ladderIndex_ = static_cast<std::size_t>(ladder - level.ladders.data());
                state_ = upward ? FireballState::ClimbingUp : FireballState::ClimbingDown;
                lastDecision_ = FireballDecision::LadderTaken;
                return;
            }
            lastDecision_ = FireballDecision::LadderPassed;
        }
    }
    feet_ = reached;
    if (reached.x != x) {
        turn(config, FireballDecision::EdgeTurn);
    }
}
