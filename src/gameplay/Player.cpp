#include "gameplay/Player.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace {
constexpr double hitboxWidth = 12.0;
constexpr double hitboxHeight = 16.0;
constexpr double contactTolerance = 0.000001;

bool near(double a, double b) {
    return std::abs(a - b) <= contactTolerance;
}

bool coversX(const PlatformSurface& surface, double x) {
    return surface.left.x <= x && x <= surface.right.x;
}

const PlatformSurface* supportAt(const LevelGeometry& level, Point feet, int direction = 0) {
    for (const auto& surface : level.platforms) {
        if (coversX(surface, feet.x) && near(feet.y, surface.heightAt(feet.x)) &&
            (direction <= 0 || feet.x < surface.right.x) &&
            (direction >= 0 || feet.x > surface.left.x)) {
            return &surface;
        }
    }
    return nullptr;
}

Point followSurface(const LevelGeometry& level, Point feet, double targetX) {
    const int direction = (targetX > feet.x) - (targetX < feet.x);
    while (feet.x != targetX) {
        const auto* surface = supportAt(level, feet, direction);
        if (!surface) {
            break;
        }
        // Each iteration reaches the target or a new endpoint. A joined slope can
        // continue from there if its endpoint shares the same height.
        feet.x = std::clamp(targetX, surface->left.x, surface->right.x);
        feet.y = surface->heightAt(feet.x);
    }
    return feet;
}

std::optional<Point> firstLanding(const LevelGeometry& level, Point from, Point to) {
    if (to.y < from.y) {
        return std::nullopt;
    }
    std::optional<Point> landing;
    double earliest = 1.0;
    for (const auto& surface : level.platforms) {
        // Both paths are lines, so the difference between foot and surface Y
        // changes linearly over this tick. Solve for the crossing fraction.
        const double startGap = from.y - surface.heightAt(from.x);
        const double endGap = to.y - surface.heightAt(to.x);
        if (startGap > contactTolerance || endGap < -contactTolerance || endGap <= startGap) {
            continue;
        }
        const double time = std::clamp(-startGap / (endGap - startGap), 0.0, 1.0);
        const double x = from.x + time * (to.x - from.x);
        if (time > earliest || !coversX(surface, x)) {
            continue;
        }
        if (time == 0.0 && ((x == surface.left.x && to.x < x) ||
                            (x == surface.right.x && to.x > x))) {
            continue;  // The player is stepping away from this edge.
        }
        earliest = time;
        landing = Point{x, surface.heightAt(x)};
    }
    return landing;
}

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
}

Rect Player::hitbox() const {
    return {feet_.x - hitboxWidth / 2.0, feet_.y - hitboxHeight, hitboxWidth, hitboxHeight};
}

bool Player::grounded() const {
    return state_ == PlayerState::Idle || state_ == PlayerState::Walking;
}

void Player::update(const PlayerInput& input, const LevelGeometry& level, double seconds) {
    const auto oldState = state_;
    const auto oldFeet = feet_;
    move(input, level, seconds);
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
        velocity_ = {speed, 0.0};
        state_ = PlayerState::Falling;
        moveInAir(level, remaining);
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
        if (std::abs(feet_.x - ladder.centerX) > ladder.width / 2.0 ||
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
