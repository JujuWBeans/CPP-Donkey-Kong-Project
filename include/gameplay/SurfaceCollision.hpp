#pragma once

#include "levels/LevelGeometry.hpp"

#include <optional>

namespace surface_collision {
constexpr double defaultTolerance = 0.000001;
bool near(double a, double b, double tolerance = defaultTolerance);
const PlatformSurface* supportAt(const LevelGeometry& level, Point feet,
                                 int direction = 0, double tolerance = defaultTolerance);
Point followSurface(const LevelGeometry& level, Point feet, double targetX,
                    double tolerance = defaultTolerance);
std::optional<Point> firstLanding(const LevelGeometry& level, Point from, Point to,
                                  double tolerance = defaultTolerance,
                                  const PlatformSurface* departed = nullptr);
}  // namespace surface_collision
