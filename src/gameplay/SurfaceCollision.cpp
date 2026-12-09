#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace surface_collision {
bool near(double a, double b, double tolerance) {
    return std::abs(a - b) <= tolerance;
}

bool coversX(const PlatformSurface& surface, double x) {
    return surface.left.x <= x && x <= surface.right.x;
}

const PlatformSurface* supportAt(const LevelGeometry& level, Point feet,
                                 int direction, double tolerance) {
    for (const auto& surface : level.platforms) {
        if (coversX(surface, feet.x) && near(feet.y, surface.heightAt(feet.x), tolerance) &&
            (direction <= 0 || feet.x < surface.right.x) &&
            (direction >= 0 || feet.x > surface.left.x)) {
            return &surface;
        }
    }
    return nullptr;
}

Point followSurface(const LevelGeometry& level, Point feet, double targetX, double tolerance) {
    const int direction = (targetX > feet.x) - (targetX < feet.x);
    while (feet.x != targetX) {
        const auto* surface = supportAt(level, feet, direction, tolerance);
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

std::optional<Point> firstLanding(const LevelGeometry& level, Point from, Point to, double tolerance,
                                  const PlatformSurface* departed) {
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
        if (startGap > tolerance || endGap < -tolerance || endGap <= startGap) {
            continue;
        }
        const double time = std::clamp(-startGap / (endGap - startGap), 0.0, 1.0);
        const double x = from.x + time * (to.x - from.x);
        if (time > earliest || !coversX(surface, x)) {
            continue;
        }
        if (time == 0.0 && (&surface == departed || (x == surface.left.x && to.x < x) ||
                            (x == surface.right.x && to.x > x))) {
            continue;  // The player is stepping away from this edge.
        }
        earliest = time;
        landing = Point{x, surface.heightAt(x)};
    }
    return landing;
}
}  // namespace surface_collision
