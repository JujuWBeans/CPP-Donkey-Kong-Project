#pragma once

#include "levels/LevelGeometry.hpp"

#include <array>
#include <cstdint>

namespace ui {
void drawMainMenu(int selection);
void drawAudioOptions(int selection, const std::array<float, 3>& volumes,
                      const std::array<bool, 3>& muted);
void drawHud(std::uint64_t score, int lives);
void drawPaused();
void drawGameOver();
int menuRowAt(Point point);
int audioRowAt(Point point);
} // namespace ui
