#pragma once

#include "gameplay/GameplayEvent.hpp"
#include "gameplay/HitboxCollision.hpp"
#include "gameplay/StageKong.hpp"

#include <optional>
#include <vector>

class Player;

struct BeltPlacement {
    std::size_t platform = 0;
    double speed = 0.0;
    int direction = 1;
    double reverseEvery = 0.0;  // Zero makes this a fixed-direction belt.
    double phaseOffset = 0.0;
    bool active = true;
};

struct RetractableLadderPlacement {
    std::size_t ladder = 0;
    double retractedLength = 8.0;
    double travelSpeed = 16.0;
    double extendedDwell = 3.0;
    double retractedDwell = 2.0;
    double phaseOffset = 0.0;
    bool startsExtended = true;
};

struct CementTubDestination {
    Rect region{};
    std::optional<std::size_t> oilDrum;
};

struct CementTubRoute {
    // Ordered from left to right. Tubs leave at either open end.
    std::vector<std::size_t> platforms;
    std::vector<CementTubDestination> destinations;
};

struct CementTubSpawn {
    std::size_t route = 0;
    std::size_t platform = 0;
    double x = 0.0;
    double firstDelay = 1.0;
    double interval = 3.0;
    int requiredDirection = 0;
    double difficultyIntervalReduction = 0.0;
};

struct ConveyorKongPlacement {
    std::size_t platform = 0;
    double startX = 0.0;
    double minX = 0.0;
    double maxX = 0.0;
    double beatEvery = 4.0;
    double beatDuration = 0.5;
    double phaseOffset = 0.0;
};

struct ConveyorCourse {
    std::vector<BeltPlacement> belts;
    std::vector<RetractableLadderPlacement> ladders{};
    std::vector<CementTubRoute> tubRoutes{};
    std::vector<CementTubSpawn> tubSpawns{};
    std::size_t maxTubs = 4;
    std::optional<ConveyorKongPlacement> kong = std::nullopt;
};

struct CementTub {
    std::size_t id;
    std::size_t route;
    std::size_t section;  // Index within the route.
    Point feet;

    Rect hitbox() const;
};

using ConveyorKong = StageKong;

class ConveyorStage {
public:
    void reset(const LevelGeometry& level, const ConveyorCourse& course);
    void advance(double seconds);
    std::size_t updateTubs(const Player& before, const Player& after,
                           const std::optional<HitboxSweep>& hammer, std::size_t drumCount,
                           double seconds, std::vector<GameplayEvent>& events, bool automatic = true,
                           int difficulty = 1);
    bool spawnTubNow(const Player& player, std::vector<GameplayEvent>& events, int difficulty = 1);
    void clearTubs();
    void finishJump(const Player& player, bool survived, std::vector<GameplayEvent>& events);

    const LevelGeometry& geometry(const LevelGeometry& original) const {
        return level_ ? *level_ : original;
    }
    const ConveyorCourse& course() const { return course_; }
    const std::vector<CementTub>& tubs() const { return tubs_; }
    const std::vector<double>& beltOffsets() const { return beltOffsets_; }
    const std::optional<ConveyorKong>& kong() const { return kong_; }
    bool validTubRoute(std::size_t index) const;

private:
    bool moveTub(CementTub& tub, double seconds) const;
    void spawnTubs(const Player& before, const Player& after, double seconds,
                   std::vector<GameplayEvent>& events, int difficulty, bool manual = false);

    std::optional<LevelGeometry> level_;
    ConveyorCourse course_;
    std::vector<double> spawnTimers_;
    std::vector<double> beltOffsets_;
    std::vector<CementTub> tubs_;
    std::optional<ConveyorKong> kong_;
    std::size_t nextId_ = 1;
    double time_ = 0.0;
    std::optional<Point> takeoff_;
    std::vector<std::size_t> cleared_;
};
