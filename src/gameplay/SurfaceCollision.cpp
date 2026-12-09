#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace surface_collision {
bool near(double a, double b, double tolerance) {
    return std::abs(a - b) <= tolerance;
}

namespace {
bool coversX(const PlatformSurface& surface, double x) {
    return surface.left.x <= x && x <= surface.right.x;
}

bool isPresent(const PlatformSurface& surface, bool includeElevators) {
    return surface.active && (!surface.elevator || (includeElevators && surface.elevator->active && !surface.elevator->recycled));
}

const PlatformSurface* support(const LevelGeometry& level, Point feet, int direction,
                               double tolerance, bool includeElevators) {
    for (const auto& surface : level.platforms) {
        if (isPresent(surface, includeElevators) && coversX(surface, feet.x) &&
            near(feet.y, surface.heightAt(feet.x), tolerance) &&
            (direction <= 0 || feet.x < surface.right.x) &&
            (direction >= 0 || feet.x > surface.left.x)) {
            return &surface;
        }
    }
    return nullptr;
}

std::optional<PlayerLanding> landing(const LevelGeometry& level, Point from, Point to,
                                     double tolerance, const PlatformSurface* departed,
                                     bool includeElevators, double elapsedFraction) {
    std::optional<PlayerLanding> contact;
    double earliest = 1.0;
    for (const auto& surface : level.platforms) {
        if (!isPresent(surface, includeElevators) || (!surface.elevator && to.y < from.y)) {
            continue;
        }
        double previousHeight = surface.heightAt(from.x);
        if (surface.elevator) {
            previousHeight += (surface.elevator->previousY - surface.left.y) * (1.0 - elapsedFraction);
        }
        // The feet and surface both move linearly over this part of the tick.
        const double startGap = from.y - previousHeight;
        const double endGap = to.y - surface.heightAt(to.x);
        if (startGap > tolerance || endGap < -tolerance || endGap <= startGap) {
            continue;
        }
        const double time = std::clamp(-startGap / (endGap - startGap), 0.0, 1.0);
        const double x = from.x + time * (to.x - from.x);
        if (time > earliest || !coversX(surface, x) ||
            (time == earliest && contact && !contact->elevator && surface.elevator)) {
            continue;
        }
        if ((&surface == departed && (surface.elevator || time == 0.0)) ||
            (time == 0.0 && ((x == surface.left.x && to.x < x) ||
                             (x == surface.right.x && to.x > x)))) {
            continue;
        }
        earliest = time;
        contact = PlayerLanding{{x, surface.heightAt(x)}, surface.elevator ?
                               std::optional<std::size_t>{surface.elevator->id} : std::nullopt,
                               surface.elevator ? from.y + time * (to.y - from.y) : surface.heightAt(x)};
    }
    return contact;
}
}  // namespace

const PlatformSurface* supportAt(const LevelGeometry& level, Point feet,
                                 int direction, double tolerance) {
    return support(level, feet, direction, tolerance, false);
}

const PlatformSurface* playerSupportAt(const LevelGeometry& level, Point feet, int direction) {
    return support(level, feet, direction, defaultTolerance, true);
}

const PlatformSurface* elevatorById(const LevelGeometry& level, std::size_t id) {
    for (const auto& platform : level.platforms) {
        if (platform.elevator && platform.elevator->id == id) {
            return &platform;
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
    const auto contact = landing(level, from, to, tolerance, departed, false, 0.0);
    return contact ? std::optional<Point>{contact->feet} : std::nullopt;
}

std::optional<PlayerLanding> firstPlayerLanding(const LevelGeometry& level, Point from, Point to,
                                                const PlatformSurface* departed, double elapsedFraction) {
    return landing(level, from, to, defaultTolerance, departed, true, elapsedFraction);
}
}  // namespace surface_collision
