#include "gameplay/HitboxCollision.hpp"

#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>

namespace {
bool sweepAxis(double start, double end, double low, double high, double& entry, double& exit) {
    const double change = end - start;
    if (change == 0.0) {
        return low < start && start < high;
    }
    const double t1 = (low - start) / change;
    const double t2 = (high - start) / change;
    entry = std::max(entry, std::min(t1, t2));
    exit = std::min(exit, std::max(t1, t2));
    return entry < exit;
}
}  // namespace

bool overlaps(Rect a, Rect b) {
    return a.x < b.x + b.width && a.x + a.width > b.x &&
           a.y < b.y + b.height && a.y + a.height > b.y;
}

bool sweptOverlap(Rect a, Rect nextA, Rect b, Rect nextB) {
    // Subtract the hazard's motion. Both axes must overlap during the same time interval.
    double entry = 0.0;
    double exit = 1.0;
    return sweepAxis(a.x - b.x, nextA.x - nextB.x, -a.width, b.width, entry, exit) &&
           sweepAxis(a.y - b.y, nextA.y - nextB.y, -a.height, b.height, entry, exit);
}

bool crossesAbove(Point before, Point after, Rect oldHazard, Rect newHazard, double maxClearance) {
    const double start = before.x - (oldHazard.x + oldHazard.width / 2.0);
    const double end = after.x - (newHazard.x + newHazard.width / 2.0);
    if (!((start < 0 && end >= 0) || (start > 0 && end <= 0))) {
        return false;
    }
    const double t = -start / (end - start);
    const double oldClearance = oldHazard.y - before.y;
    const double clearance = oldClearance + t * (newHazard.y - after.y - oldClearance);
    return clearance >= 0.0 && clearance <= maxClearance;
}

bool onTakeoffRoute(const LevelGeometry& level, Point takeoff, Point contact, double tolerance) {
    const auto reached = surface_collision::followSurface(level, takeoff, contact.x, tolerance);
    return reached.x == contact.x && surface_collision::near(reached.y, contact.y, tolerance);
}
