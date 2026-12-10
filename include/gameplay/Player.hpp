#pragma once

#include "levels/LevelGeometry.hpp"
#include "gameplay/GameplayEvent.hpp"

#include <cstddef>
#include <optional>

struct PlayerInput {
    int horizontal = 0;  // -1 left, 0 neutral, +1 right
    int vertical = 0;    // -1 up, 0 neutral, +1 down
    bool jumpPressed = false;
};

struct PlayerConfig {
    double walkSpeed = 40.0;       // Sustained logical pixels/second.
    double jumpSpeed = 116.0;      // initial upward speed
    double gravity = 480.0;        // logical pixels/second squared
    double maxFallSpeed = 160.0;
    double climbSpeed = 42.0;
    double ladderAlignSpeed = 48.0;
    double jumpHorizontalSpeed = 56.0;
    double deathDuration = 1.15;
    double jumpHeightScale = 1.10; // Scales the arc above the launch surface at the same duration.
};

enum class PlayerState { Idle, Walking, Jumping, Falling, Climbing, Dying, Dead };
enum class Facing { Left, Right };

class Player {
public:
    explicit Player(PlayerConfig config = {});

    void reset(const LevelGeometry& level);
    // The coordinator supplies a positive fixed time step in seconds.
    void update(const PlayerInput& input, const LevelGeometry& level, double seconds,
                bool hammerActive = false);
    bool beginDeath(DeathCause cause);

    Point feet() const { return feet_; }
    Point velocity() const { return velocity_; }
    double walkingVelocity() const { return walkingVelocity_; }
    Rect hitbox() const;
    PlayerState state() const { return state_; }
    Facing facing() const { return facing_; }
    bool grounded() const;
    double animationTime() const { return animationTime_; }
    double fallDistance() const { return fallDistance_; }
    std::optional<std::size_t> supportingElevator() const { return elevatorSupport_; }
    std::optional<std::size_t> activeLadder() const {
        return state_ == PlayerState::Climbing ? std::optional<std::size_t>(ladderIndex_) : std::nullopt;
    }
    DeathCause deathCause() const { return deathCause_; }
    double deathProgress() const;

private:
    void move(const PlayerInput& input, const LevelGeometry& level, double seconds);
    void walk(int direction, const LevelGeometry& level, double seconds);
    void moveInAir(const LevelGeometry& level, double seconds, const PlatformSurface* departed = nullptr,
                   double elapsedFraction = 0.0);
    bool enterLadder(int direction, const LevelGeometry& level);
    void climb(int direction, const LevelGeometry& level, double seconds);

    PlayerConfig config_;
    Point feet_{};
    Point velocity_{};
    double walkingVelocity_ = 0.0;
    PlayerState state_ = PlayerState::Falling;
    Facing facing_ = Facing::Right;
    std::size_t ladderIndex_ = 0;
    std::optional<std::size_t> elevatorSupport_;
    double animationTime_ = 0.0;
    int walkPhase_ = 0;
    double fallOriginY_ = 0.0;
    double fallDistance_ = 0.0;
    bool jumpArc_ = false;
    DeathCause deathCause_ = DeathCause::None;
};
