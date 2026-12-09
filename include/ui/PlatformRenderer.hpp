#pragma once

struct LevelGeometry;

namespace ui {
// Reads existing surfaces without changing their collision geometry or placement.
void drawPlatforms(const LevelGeometry& level);
}  // namespace ui
