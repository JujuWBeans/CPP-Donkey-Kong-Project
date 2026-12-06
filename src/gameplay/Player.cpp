#include "gameplay/Player.hpp"

#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace {
using surface_collision::firstLanding;
using surface_collision::followSurface;
using surface_collision::near;
using surface_collision::supportAt;

constexpr double hitboxWidth = 12.0;
constexpr double hitboxHeight = 16.0;

double clampX(const LevelGeometry& level, double x) {
    const double halfWidth = hitboxWidth / 2.0;
    return std::clamp(x, level.playfield.x + halfWidth,
                      level.playfield.x + level.playfield.width - halfWidth);
}
}  // namespace

Player::Player(PlayerConfig config) : config_(config) {}

void Player::reset(const LevelGeometry& level) {
    feet_ = level.playerSpawn;
    feet_.x = clampX(level, feet_.x);
    feet_.y = std::max(feet_.y, level.playfield.y + hitboxHeight);
    velocity_ = {};
    state_ = PlayerState::Falling;
    if (const auto* surface = supportAt(level, feet_)) {
        feet_.y = surface->heightAt(feet_.x);
        state_ = PlayerState::Idle;
    }
    facing_ = Facing::Right;
    ladderIndex_ = 0;
    animationTime_ = 0.0;
    fallOriginY_ = feet_.y;
    fallDistance_ = 0.0;
    deathCause_ = DeathCause::None;
}

Rect Player::hitbox() const {
    return {feet_.x - hitboxWidth / 2.0, feet_.y - hitboxHeight, hitboxWidth, hitboxHeight};
}

bool Player::grounded() const {
    return state_ == PlayerState::Idle || state_ == PlayerState::Walking;
}

bool Player::beginDeath(DeathCause cause) {
    if (cause == DeathCause::None || state_ == PlayerState::Dying || state_ == PlayerState::Dead) {
        return false;
    }
    deathCause_ = cause;
    state_ = PlayerState::Dying;
    animationTime_ = 0.0;
    velocity_ = {};
    return true;
}

double Player::deathProgress() const {
    return std::clamp(animationTime_ / config_.deathDuration, 0.0, 1.0);
}

void Player::update(const PlayerInput& input, const LevelGeometry& level, double seconds, bool hammerActive) {
    if (state_ == PlayerState::Dying) {
        animationTime_ += seconds;
        if (animationTime_ >= config_.deathDuration) {
            state_ = PlayerState::Dead;
        }
        return;
    }
    if (state_ == PlayerState::Dead) {
        return;
    }
    const auto oldState = state_;
    const auto oldFeet = feet_;
    const bool wasGrounded = grounded();
    if (wasGrounded || state_ == PlayerState::Climbing) {
        fallOriginY_ = feet_.y;
    }
    PlayerInput permitted = input;
    if (hammerActive) {
        permitted.jumpPressed = false;
        if (state_ != PlayerState::Climbing) {
            permitted.vertical = 0;
        }
    }
    fallDistance_ = 0.0;
    move(permitted, level, seconds);
    const bool inAir = state_ == PlayerState::Jumping || state_ == PlayerState::Falling;
    const bool justLanded = !wasGrounded && oldState != PlayerState::Climbing && grounded();
    if (inAir || justLanded) {
        fallDistance_ = std::max(0.0, feet_.y - fallOriginY_);
    }
    if (state_ != oldState) {
        animationTime_ = 0.0;
    }
    // Centering on a slope can change Y before the player starts climbing.
    if ((state_ == PlayerState::Walking && feet_.x != oldFeet.x) ||
        (state_ == PlayerState::Climbing && feet_.x == oldFeet.x && feet_.y != oldFeet.y)) {
        animationTime_ += seconds;
    }
}

void Player::move(const PlayerInput& input, const LevelGeometry& level, double seconds) {
    if (state_ == PlayerState::Climbing) {
        climb(input.vertical, level, seconds);
        return;
    }
    if (grounded() && !supportAt(level, feet_)) {
        state_ = PlayerState::Falling;
    }
    if (!grounded()) {
        moveInAir(level, seconds);
        return;
    }

    if (input.horizontal != 0) {
        facing_ = input.horizontal < 0 ? Facing::Left : Facing::Right;
    }
    if (input.jumpPressed) {
        velocity_ = {input.horizontal * config_.jumpHorizontalSpeed, -config_.jumpSpeed};
        state_ = PlayerState::Jumping;
        moveInAir(level, seconds);
    } else if (input.vertical != 0 && enterLadder(input.vertical, level)) {
        climb(input.vertical, level, seconds);
    } else {
        walk(input.horizontal, level, seconds);
    }
}

void Player::walk(int direction, const LevelGeometry& level, double seconds) {
    const double speed = direction * config_.walkSpeed;
    const Point start = feet_;
    const double targetX = clampX(level, feet_.x + speed * seconds);
    feet_ = followSurface(level, feet_, targetX);
    velocity_ = {(feet_.x - start.x) / seconds, (feet_.y - start.y) / seconds};
    state_ = feet_.x == start.x ? PlayerState::Idle : PlayerState::Walking;

    if (feet_.x != targetX) {
        const double remaining = seconds - std::abs((feet_.x - start.x) / speed);
        fallOriginY_ = feet_.y;
        velocity_ = {speed, 0.0};
        state_ = PlayerState::Falling;
        moveInAir(level, remaining);
        // A very short ledge drop can land on another surface within the same tick.
        fallDistance_ = std::max(0.0, feet_.y - fallOriginY_);
    }
}

void Player::moveInAir(const LevelGeometry& level, double seconds) {
    velocity_.y = std::min(velocity_.y + config_.gravity * seconds, config_.maxFallSpeed);
    const double intendedX = feet_.x + velocity_.x * seconds;
    Point next{clampX(level, intendedX), feet_.y + velocity_.y * seconds};
    const double ceiling = level.playfield.y + hitboxHeight;
    if (next.y < ceiling) {
        next.y = ceiling;
        velocity_.y = 0.0;
    }

    if (const auto landing = firstLanding(level, feet_, next)) {
        feet_ = *landing;
        velocity_ = {};
        state_ = PlayerState::Idle;
        return;
    }
    if (next.x != intendedX) {
        velocity_.x = 0.0;
    }
    feet_ = next;
    state_ = velocity_.y < 0.0 ? PlayerState::Jumping : PlayerState::Falling;
}

bool Player::enterLadder(int direction, const LevelGeometry& level) {
    for (std::size_t i = 0; i < level.ladders.size(); ++i) {
        const auto& ladder = level.ladders[i];
        if (!ladder.playerClimbable || std::abs(feet_.x - ladder.centerX) > ladder.width / 2.0 ||
            clampX(level, ladder.centerX) != ladder.centerX) {
            continue;
        }
        const double entryY = direction < 0 ? ladder.bottomY : ladder.topY;
        const Point aligned = followSurface(level, feet_, ladder.centerX);
        if (aligned.x == ladder.centerX && near(aligned.y, entryY)) {
            ladderIndex_ = i;
            state_ = PlayerState::Climbing;
            return true;
        }
    }
    return false;
}

void Player::climb(int direction, const LevelGeometry& level, double seconds) {
    const auto& ladder = level.ladders[ladderIndex_];
    const Point start = feet_;
    if (direction != 0) {
        if (feet_.x != ladder.centerX) {
            const double step = config_.ladderAlignSpeed * seconds;
            const double targetX = feet_.x + std::clamp(ladder.centerX - feet_.x, -step, step);
            feet_ = followSurface(level, feet_, targetX);
        } else {
            feet_.y = std::clamp(feet_.y + direction * config_.climbSpeed * seconds,
                                 ladder.topY, ladder.bottomY);
            const double exitY = direction < 0 ? ladder.topY : ladder.bottomY;
            if (feet_.y == exitY && supportAt(level, feet_)) {
                state_ = PlayerState::Idle;
                velocity_ = {};
                return;
            }
        }
    }
    velocity_ = {(feet_.x - start.x) / seconds, (feet_.y - start.y) / seconds};
}
