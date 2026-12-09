#pragma once

#include "levels/LevelGeometry.hpp"

#include <cstddef>
#include <random>

struct FireballConfig {
    double walkSpeed = 35.0;
    double climbSpeed = 32.0;
    double emergeDuration = 0.35;
    double turnDuration = 0.11;
    double decisionInterval = 0.90;
    double horizontalDeadZone = 12.0;
    double floorDeadZone = 9.0;
    int pursuitPercent = 36;
    int ladderPercent = 44;
    int difficultyStep = 6;
};

enum class FireballState { Emerging, Walking, Turning, ClimbingUp, ClimbingDown, Falling, Retired };
enum class FireballDecision { Spawned, EdgeTurn, PursuitTurn, KeptCourse, LadderTaken, LadderPassed };
enum class FlameKind { Fireball, Firefox };

class Fireball {
public:
    Fireball(std::size_t id, Point feet, int direction, const FireballConfig& config, FlameKind kind = FlameKind::Fireball);
    void update(const LevelGeometry& level, const std::vector<std::size_t>& eligibleLadders,
                Point playerFeet, int difficulty, const FireballConfig& config,
                std::mt19937& random, double seconds);
    std::size_t id() const { return id_; }
    Point feet() const { return feet_; }
    int direction() const { return direction_; }
    Rect hitbox() const;
    FireballState state() const { return state_; }
    FireballDecision lastDecision() const { return lastDecision_; }
    double age() const { return age_; }
    FlameKind kind() const { return kind_; }
    std::optional<std::size_t> activeLadder() const {
        return state_ == FireballState::ClimbingUp || state_ == FireballState::ClimbingDown ?
            std::optional<std::size_t>{ladderIndex_} : std::nullopt;
    }
    bool interactive() const { return state_ != FireballState::Emerging && state_ != FireballState::Retired; }

private:
    void turn(const FireballConfig& config, FireballDecision reason);

    std::size_t id_;
    FlameKind kind_;
    Point feet_;
    int direction_;
    FireballState state_ = FireballState::Emerging;
    FireballDecision lastDecision_ = FireballDecision::Spawned;
    double stateTime_;
    double decisionTime_;
    std::size_t ladderIndex_ = 0;
    double age_ = 0.0;
    double fallSpeed_ = 0.0;
};
