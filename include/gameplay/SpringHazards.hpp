#pragma once

#include "gameplay/GameplayEvent.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

class Player;

struct SpringPlacement {
    Point origin;  // Bottom center at the bottom of a bounce.
    int direction = 1;
    double speed = 120.0;
    double minOffset = 0.0;
    double maxOffset = 24.0;
    double bounceHeight = 13.0;
    double bouncePeriod = 0.40;
    double retireX = 180.0;
    double removalY = 256.0;
    double retireSpeed = 180.0;
    double firstDelay = 1.4;
    std::array<double, 5> intervals{2.0, 1.9, 1.8, 1.65, 1.5};
    double maxJumpClearance = 10.0;
};

enum class SpringState { Bouncing, Retiring };

struct Spring {
    std::size_t id;
    std::size_t placement;
    Point feet;
    double offset;
    double phase = 0.0;  // Fraction of the current bounce in [0, 1).
    SpringState state = SpringState::Bouncing;

    Rect hitbox() const;
};

class SpringHazards {
public:
    void reset(const std::vector<SpringPlacement>& spawns, std::size_t cap, std::uint32_t seed);
    std::size_t update(const LevelGeometry& level, const Player& before, const Player& after,
                       int difficulty, double seconds, std::vector<GameplayEvent>& events,
                       bool automatic = true);
    bool spawnNow(const LevelGeometry& level, const Player& player, int difficulty,
                  std::vector<GameplayEvent>& events);
    void clearActive();
    void finishJump(const LevelGeometry& level, const Player& player, bool survived,
                    std::vector<GameplayEvent>& events);

    const std::vector<Spring>& springs() const { return springs_; }
    std::uint32_t seed() const { return seed_; }

private:
    void spawn(const LevelGeometry& level, const Player& before, const Player& after,
               int difficulty, double seconds, std::vector<GameplayEvent>& events, bool manual = false);

    std::vector<SpringPlacement> spawns_;
    std::vector<double> timers_;
    std::vector<Spring> springs_;
    std::mt19937 random_;
    std::uint32_t seed_ = 0;
    std::size_t cap_ = 0;
    std::size_t nextId_ = 1;
    std::optional<Point> takeoff_;
    std::vector<GameplayEvent> clearances_;
};
