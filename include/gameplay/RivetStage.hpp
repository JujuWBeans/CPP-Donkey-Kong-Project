#pragma once

#include "gameplay/Fireball.hpp"
#include "gameplay/GameplayEvent.hpp"
#include "gameplay/StageKong.hpp"

#include <cstdint>

class Player;

struct RivetPlacement {
    std::size_t platform;
    std::optional<Rect> interaction = std::nullopt;
    bool required = true;
};

enum class SpawnSide { Left, Right };

struct FirefoxSpawn {
    Point feet;
    SpawnSide side;
    int direction = 1;
};

struct FirefoxCourse {
    std::vector<FirefoxSpawn> spawns;
    std::vector<std::size_t> ladders;
    std::size_t initialCount = 0;
    std::size_t maxActive = 5;
    double firstDelay = 1.5;
    double interval = 2.4;
    double respawnDelay = 2.4;
    double difficultyIntervalReduction = 0.15;
    std::optional<double> midpoint;
    std::uint32_t seed = 3156;
    FireballConfig motion{39, 31, 0.36, 0.13, 0.76, 13, 9, 32, 49, 5};
};

struct RivetKongPlacement {
    Point feet;
    int direction = 1;
    std::optional<Rect> contact = std::nullopt;
    std::optional<Rect> jumpProximity = std::nullopt;
};

struct RivetCourse {
    std::vector<RivetPlacement> rivets;
    FirefoxCourse firefoxes;
    std::optional<RivetKongPlacement> kong;
    std::vector<std::size_t> collapseSurfaces;
};

enum class RivetReset { RestoreAll, PreserveRemoved };

struct Rivet {
    std::size_t id;  // Placement index, stable throughout an attempt.
    std::size_t platform;
    Rect interaction;
    bool required;
    bool present = true;
    double flash = 0.0;
};

class RivetStage {
public:
    void reset(const LevelGeometry& level, const RivetCourse& course, RivetReset resetMode);
    void sync(const LevelGeometry& level);
    void update(const Player& before, const Player& after, double seconds, std::vector<GameplayEvent>& events);
    void advanceEffects(double seconds);
    void collapse();
    const LevelGeometry& geometry(const LevelGeometry& level) const { return live_ ? *live_ : level; }
    const std::vector<Rivet>& rivets() const { return rivets_; }
    const RivetCourse& course() const { return course_; }
    const std::optional<StageKong>& kong() const { return kong_; }
    std::size_t removed() const;
    std::size_t requiredRemaining() const;
    bool completed() const { return completed_; }
    std::optional<std::size_t> armed() const { return armed_; }

private:
    void remove(Rivet& rivet, std::vector<GameplayEvent>& events);

    RivetCourse course_;
    std::optional<LevelGeometry> live_;
    std::vector<Rivet> rivets_;
    std::optional<StageKong> kong_;
    std::optional<std::size_t> armed_; // Index in the validated runtime list.
    std::optional<Point> jumpStart_;
    bool completed_ = false;
    bool collapsed_ = false;
    double age_ = 0.0;
};
