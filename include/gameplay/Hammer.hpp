#pragma once

#include "gameplay/HitboxCollision.hpp"
#include "gameplay/Player.hpp"

#include <vector>

struct HammerConfig {
    double duration = 512.0 / 60.0;
    double poseDuration = 8.0 / 60.0;
};

struct HammerPickup {
    Point center;
    bool available = true;
    Rect hitbox() const { return {center.x - 5.0, center.y - 4.0, 10.0, 8.0}; }
};

enum class HammerPose { Raised, Forward };

class Hammer {
public:
    explicit Hammer(HammerConfig config = {});
    void reset(const std::vector<Point>& positions);
    void clearAttack();
    void addPickup(Point center) { pickups_.push_back({center}); }
    void advance(double seconds, std::vector<GameplayEvent>& events);
    bool collect(const Player& before, const Player& after, std::vector<GameplayEvent>& events);
    Rect attackBox(Point feet, Facing facing) const;
    static Rect attackBox(Point feet, Facing facing, HammerPose pose);

    bool active() const { return remaining_ > 0.0; }
    double remaining() const { return remaining_; }
    HammerPose pose() const;
    const std::vector<HammerPickup>& pickups() const { return pickups_; }

private:
    HammerConfig config_;
    std::vector<HammerPickup> pickups_;
    double remaining_ = 0.0;
    double elapsed_ = 0.0;
    std::optional<std::size_t> pendingPickup_;
};
