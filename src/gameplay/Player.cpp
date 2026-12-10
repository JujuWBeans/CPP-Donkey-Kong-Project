#include "gameplay/Player.hpp"

#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace {
using surface_collision::elevatorById;
using surface_collision::firstPlayerLanding;
using surface_collision::followSurface;
using surface_collision::near;
using surface_collision::playerSupportAt;
using surface_collision::supportAt;

constexpr double hitboxWidth = 12.0;
constexpr double hitboxHeight = 16.0;

double clampX(const LevelGeometry& level, double x) {
    const double halfWidth = hitboxWidth / 2.0;
    return std::clamp(x, level.playfield.x + halfWidth,
                      level.playfield.x + level.playfield.width - halfWidth);
}

std::optional<std::size_t> elevatorId(const PlatformSurface& surface) {
    return surface.elevator ? std::optional<std::size_t>{surface.elevator->id} : std::nullopt;
}
}  // namespace

Player::Player(PlayerConfig config) : config_(config) {
    if (!std::isfinite(config_.jumpHeightScale) || config_.jumpHeightScale <= 0.0) {
        config_.jumpHeightScale = 1.0;
    }
}

void Player::reset(const LevelGeometry& level) {
    feet_ = level.playerSpawn;
    feet_.x = clampX(level, feet_.x);
    feet_.y = std::max(feet_.y, level.playfield.y + hitboxHeight);
    velocity_ = {};
    walkingVelocity_ = 0.0;
    state_ = PlayerState::Falling;
    elevatorSupport_.reset();
    if (const auto* surface = playerSupportAt(level, feet_)) {
        elevatorSupport_ = elevatorId(*surface);
        feet_.y = surface->heightAt(feet_.x);
        state_ = PlayerState::Idle;
    }
    facing_ = Facing::Right;
    ladderIndex_ = 0;
    animationTime_ = 0.0;
    walkPhase_ = 0;
    fallOriginY_ = feet_.y;
    fallDistance_ = 0.0;
    jumpArc_ = false;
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
    walkingVelocity_ = 0.0;
    elevatorSupport_.reset();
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
    double carried = 0.0;
    if (elevatorSupport_) {
        const auto* elevator = elevatorById(level, *elevatorSupport_);
        if (elevator && elevator->elevator->active && !elevator->elevator->recycled) {
            carried = elevator->left.y - feet_.y;
            feet_.y = elevator->left.y;
        } else {
            elevatorSupport_.reset();
            fallOriginY_ = feet_.y;
            velocity_ = {};
            state_ = PlayerState::Falling;
        }
    }
    if (grounded() || state_ == PlayerState::Climbing) {
        fallOriginY_ = feet_.y;
    }
    PlayerInput permitted = input;
    if (hammerActive) {
        permitted.jumpPressed = false;
        permitted.vertical = 0;
    }
    fallDistance_ = 0.0;
    walkingVelocity_ = 0.0;
    move(permitted, level, seconds);
    const bool inAir = state_ == PlayerState::Jumping || state_ == PlayerState::Falling;
    if (inAir) {
        fallDistance_ = std::max(0.0, feet_.y - fallOriginY_);
    } else if (grounded()) {
        velocity_.y += carried / seconds;
    }
    if (state_ != oldState) {
        animationTime_ = 0.0;
    }
    // Centering on a slope can change Y before the player starts climbing.
    if (state_ == PlayerState::Walking ||
        (state_ == PlayerState::Climbing && feet_.x == oldFeet.x && feet_.y != oldFeet.y)) {
        animationTime_ += seconds;
    }
}

void Player::move(const PlayerInput& input, const LevelGeometry& level, double seconds) {
    if (state_ == PlayerState::Climbing) {
        climb(input.vertical, level, seconds);
        return;
    }
    if (grounded() && !elevatorSupport_ && !playerSupportAt(level, feet_)) {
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
        jumpArc_ = true;
        velocity_ = {input.horizontal * config_.jumpHorizontalSpeed, -config_.jumpSpeed * config_.jumpHeightScale};
        state_ = PlayerState::Jumping;
        const auto* departed = elevatorSupport_ ? elevatorById(level, *elevatorSupport_) : nullptr;
        elevatorSupport_.reset();
        moveInAir(level, seconds, departed);
    } else if (input.vertical != 0 && supportAt(level, feet_) && enterLadder(input.vertical, level)) {
        elevatorSupport_.reset();
        climb(input.vertical, level, seconds);
    } else {
        walk(input.horizontal, level, seconds);
    }
}

void Player::walk(int direction, const LevelGeometry& level, double seconds) {
    walkingVelocity_ = direction * config_.walkSpeed;
    if (direction == 0 || state_ != PlayerState::Walking) walkPhase_ = 0;
    // Two displacement ticks followed by the pose tick, with belt carry on all three.
    const bool poseTick = direction != 0 && walkPhase_ == 2;
    if (direction != 0) walkPhase_ = (walkPhase_ + 1) % 3;
    const double walkStepSpeed = poseTick ? 0.0 : 1.5 * walkingVelocity_;
    const Point start = feet_;
    const auto* surface = elevatorSupport_ ? elevatorById(level, *elevatorSupport_) : playerSupportAt(level, feet_, direction);
    if (!surface) {
        surface = playerSupportAt(level, feet_);
    }
    double remaining = seconds;
    while (remaining > 0.0) {
        const double speed = walkStepSpeed + surface->surfaceVelocity;
        const double targetX = clampX(level, feet_.x + speed * remaining);
        const double nextX = std::clamp(targetX, surface->left.x, surface->right.x);
        remaining -= speed == 0.0 ? remaining : std::abs((nextX - feet_.x) / speed);
        feet_ = {nextX, surface->heightAt(nextX)};
        if (nextX == targetX) {
            break;
        }
        const int travel = speed > 0.0 ? 1 : -1;
        const auto* nextSurface = playerSupportAt(level, feet_, travel);
        if (!nextSurface) {
            fallOriginY_ = feet_.y;
            // A belt supplies no airborne force, but carry alone can take us off the edge.
            velocity_ = {walkStepSpeed * travel < 0.0 ? 0.0 : walkStepSpeed, 0.0};
            state_ = PlayerState::Falling;
            elevatorSupport_.reset();
            moveInAir(level, remaining, surface, 1.0 - remaining / seconds);
            return;
        }
        if ((walkStepSpeed + nextSurface->surfaceVelocity) * travel <= 0.0) {
            break;  // Neither adjoining surface can carry the player across this seam.
        }
        surface = nextSurface;
    }
    elevatorSupport_ = elevatorId(*surface);
    velocity_ = {(feet_.x - start.x) / seconds, (feet_.y - start.y) / seconds};
    state_ = direction != 0 && (feet_.x != start.x || poseTick) ? PlayerState::Walking : PlayerState::Idle;
}

void Player::moveInAir(const LevelGeometry& level, double seconds, const PlatformSurface* departed,
                       double elapsedFraction) {
    const double scale = jumpArc_ ? config_.jumpHeightScale : 1.0;
    velocity_.y = std::min(velocity_.y + config_.gravity * scale * seconds, config_.maxFallSpeed);
    const double intendedX = feet_.x + velocity_.x * seconds;
    Point next{clampX(level, intendedX), feet_.y + velocity_.y * seconds};
    const double ceiling = level.playfield.y + hitboxHeight;
    if (next.y < ceiling) {
        next.y = ceiling;
        velocity_.y = 0.0;
        jumpArc_ = false;
    }

    if (const auto landing = firstPlayerLanding(level, feet_, next, departed, elapsedFraction)) {
        feet_ = landing->feet;
        elevatorSupport_ = landing->elevator;
        fallDistance_ = std::max(0.0, landing->impactY - fallOriginY_);
        velocity_ = {};
        state_ = PlayerState::Idle;
        jumpArc_ = false;
        return;
    }
    if (next.x != intendedX) {
        velocity_.x = 0.0;
    }
    feet_ = next;
    if (feet_.y > fallOriginY_) jumpArc_ = false;
    state_ = velocity_.y < 0.0 ? PlayerState::Jumping : PlayerState::Falling;
}

bool Player::enterLadder(int direction, const LevelGeometry& level) {
    for (std::size_t i = 0; i < level.ladders.size(); ++i) {
        const auto& ladder = level.ladders[i];
        if (!ladder.playerClimbable || ladder.topY >= ladder.bottomY ||
            std::abs(feet_.x - ladder.centerX) > ladder.width / 2.0 ||
            clampX(level, ladder.centerX) != ladder.centerX ||
            (direction > 0 && !ladder.connected())) {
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
    if (feet_.x != ladder.centerX && ladder.visibleTopY && !ladder.connected() &&
        near(feet_.y, ladder.topY)) {
        state_ = PlayerState::Idle;
        velocity_ = {};
        return;
    }
    if (direction != 0) {
        if (feet_.x != ladder.centerX) {
            const double step = config_.ladderAlignSpeed * seconds;
            const double targetX = feet_.x + std::clamp(ladder.centerX - feet_.x, -step, step);
            feet_ = followSurface(level, feet_, targetX);
        } else {
            // A rung can retract behind an attached player. Up waits for its return.
            const double accessibleTop = std::clamp(ladder.accessibleTopY(), ladder.topY, ladder.bottomY);
            const double top = direction < 0 ? std::min(feet_.y, accessibleTop) : ladder.topY;
            feet_.y = std::clamp(feet_.y + direction * config_.climbSpeed * seconds, top, ladder.bottomY);
            const double exitY = direction < 0 ? ladder.topY : ladder.bottomY;
            if (feet_.y == exitY && (direction > 0 || ladder.connected()) &&
                supportAt(level, feet_)) {
                state_ = PlayerState::Idle;
                velocity_ = {};
                return;
            }
        }
    }
    velocity_ = {(feet_.x - start.x) / seconds, (feet_.y - start.y) / seconds};
}
