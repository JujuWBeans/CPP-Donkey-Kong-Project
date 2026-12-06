#pragma once

#include "levels/LevelGeometry.hpp"

struct HitboxSweep {
    Rect before;
    Rect after;
};

bool overlaps(Rect a, Rect b);
bool sweptOverlap(Rect a, Rect nextA, Rect b, Rect nextB);
bool crossesAbove(Point before, Point after, Rect oldHazard, Rect newHazard, double maxClearance);
bool onTakeoffRoute(const LevelGeometry& level, Point takeoff, Point contact, double tolerance);
