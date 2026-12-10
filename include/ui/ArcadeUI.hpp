#pragma once

#include "levels/LevelGeometry.hpp"
#include "ui/CinematicTimeline.hpp"
#include "ui/GameSession.hpp"
#include "ui/ScorePopups.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ui {
inline constexpr int mainMenuItems = 4;
inline constexpr int mainMenuTop = 118;
inline constexpr int mainMenuSpacing = 26;
void drawMainMenu(int selection);
void drawAudioOptions(int selection, const std::array<float, 3>& volumes,
                      const std::array<bool, 3>& muted);
void drawHud(std::uint64_t score, std::uint64_t highScore, unsigned cycle, int lives, unsigned bonus);
void drawScorePopups(const ScorePopups& popups);
void drawPaused();
void drawGameOver(std::uint64_t score, bool newRecord);
void drawStageClear(bool hasNextLevel);
void drawOpening(const CinematicTimeline& timeline, const LevelGeometry& geometry, bool guides);
void drawHeight(BoardProgress progress, std::string_view boardName);
void drawCinematicDebug(std::string_view phase, unsigned tick, bool paused,
                        std::optional<Point> kong, std::optional<Point> player, std::optional<Point> pauline);
inline int menuRowAt(Point point) {
    if (point.x < 26 || point.x >= 198) return -1;
    for (int row = 0; row < mainMenuItems; ++row) {
        const int top = mainMenuTop + row * mainMenuSpacing;
        if (point.y >= top && point.y < top + 21) return row;
    }
    return -1;
}
int audioRowAt(Point point);
void drawDeveloperPanel(std::string_view heading, const std::vector<std::string>& rows, int selected,
                        std::string_view status = {});
int developerRowAt(Point point, int count);
void drawDeveloperBadge(std::string_view label, std::string_view status = {});
} // namespace ui
