#pragma once

#include <cstddef>
#include <optional>
#include <vector>

struct Point {
    double x = 0.0;
    double y = 0.0;
};

struct Rect {
    double x;
    double y;
    double width;
    double height;
};

struct ElevatorMotion {
    std::size_t id;
    double previousY;
    bool active = true;
    bool recycled = false;
};

struct PlatformSurface {
    Point left;
    Point right;  // Strictly to the right of left.
    double surfaceVelocity = 0.0;  // Signed horizontal belt speed in live geometry.
    std::optional<ElevatorMotion> elevator = std::nullopt;
    bool active = true;  // Live removable surfaces keep their placement index.

    double heightAt(double x) const {
        const double fraction = (x - left.x) / (right.x - left.x);
        return left.y + fraction * (right.y - left.y);
    }
};

struct Ladder {
    double centerX;
    double width;
    double topY;
    double bottomY;
    bool playerClimbable = true;
    bool complete = true;
    bool barrelPathOnIncomplete = false;
    std::optional<double> visibleTopY = std::nullopt;  // Live extension or authored lower stub tip.

    bool drawsLowerSection() const { return visibleTopY || (!complete && playerClimbable); }
    double accessibleTopY() const {
        return visibleTopY.value_or(!complete && playerClimbable ? (topY + bottomY) / 2.0 : topY);
    }
    bool connected() const { return complete && accessibleTopY() == topY; }
};

struct LevelGeometry {
    Rect playfield;
    Point playerSpawn;  // Bottom center of the player hitbox.
    std::vector<PlatformSurface> platforms;
    std::vector<Ladder> ladders;
};
