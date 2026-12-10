#include "gameplay/ConveyorSprites.hpp"
#include "ui/PlatformRenderer.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

void drawFixedLadders(const LevelGeometry& level, ALLEGRO_COLOR rail) {
    for (const auto& ladder : level.ladders) {
        if (ladder.drawsLowerSection()) continue;
        const double left = ladder.centerX - 3.0;
        const double right = ladder.centerX + 3.0;
        const double bottom = ladder.complete ? ladder.bottomY : (ladder.topY + ladder.bottomY) / 2.0;
        al_draw_filled_rectangle(left, ladder.topY, left + 1, bottom, rail);
        al_draw_filled_rectangle(right - 1, ladder.topY, right, bottom, rail);
        for (double y = ladder.topY + 4; y < bottom; y += 5) {
            al_draw_filled_rectangle(left, y, right, y + 1, rail);
        }
    }
}

void drawRetractableLadders(const LevelGeometry& level) {
    const auto rail = al_map_rgb(103, 182, 198);
    const auto tip = al_map_rgb(166, 234, 225);
    for (const auto& ladder : level.ladders) {
        if (!ladder.drawsLowerSection()) {
            continue;
        }
        const double middle = std::round(ladder.centerX);
        const double halfWidth = std::max(1.0, std::floor(ladder.width * 0.3));
        const double top = std::round(ladder.accessibleTopY());
        const double bottom = std::round(ladder.bottomY);
        al_draw_filled_rectangle(middle - halfWidth, top, middle - halfWidth + 1, bottom, rail);
        al_draw_filled_rectangle(middle + halfWidth - 1, top, middle + halfWidth, bottom, rail);
        if (!ladder.connected()) {
            al_draw_filled_rectangle(middle - halfWidth, top, middle - halfWidth + 1, top + 2, tip);
            al_draw_filled_rectangle(middle + halfWidth - 1, top, middle + halfWidth, top + 2, tip);
        }
        for (double y = bottom - 4; y >= top; y -= 5) {
            al_draw_filled_rectangle(middle - halfWidth, y, middle + halfWidth, y + 1, rail);
        }
    }
}

void drawMixingYard(const LevelGeometry& level, const std::vector<Rect>& oilDrums) {
    const auto mount = al_map_rgb(37, 57, 80);
    const auto pin = al_map_rgb(80, 119, 146);
    for (const auto& drum : oilDrums) {
        const double left = std::round(drum.x) - 3;
        const double right = std::round(drum.x + drum.width) + 3;
        const double deck = std::round(drum.y + drum.height);
        al_draw_filled_rectangle(left, deck + 4, left + 2, deck + 19, mount);
        al_draw_filled_rectangle(right - 2, deck + 4, right, deck + 19, mount);
        al_draw_line(left + 1, deck + 6, right - 1, deck + 18, mount, 1);
        al_draw_line(right - 1, deck + 6, left + 1, deck + 18, mount, 1);
        al_draw_filled_rectangle(left, deck + 18, right, deck + 20, pin);
    }
    drawFixedLadders(level, al_map_rgb(79, 214, 232));
    drawRetractableLadders(level);
    ui::drawPlatforms(level);
}

void drawConveyors(const LevelGeometry& level, const ConveyorStage& conveyors, bool debug, bool mixingYard) {
    const auto rail = mixingYard ? al_map_rgb(100, 39, 59) : al_map_rgb(117, 57, 52);
    const auto tread = mixingYard ? al_map_rgb(241, 146, 76) : al_map_rgb(221, 144, 93);
    const auto edge = mixingYard ? al_map_rgb(255, 207, 108) : al_map_rgb(255, 189, 116);
    const auto guide = al_map_rgb(113, 242, 206);
    for (std::size_t i = 0; i < conveyors.course().belts.size(); ++i) {
        const auto& belt = conveyors.course().belts[i];
        if (belt.platform >= level.platforms.size()) {
            continue;
        }
        const auto& surface = level.platforms[belt.platform];
        if (!surface.active || std::abs(surface.left.y - surface.right.y) > 0.000001) {
            continue;
        }
        const double left = std::round(surface.left.x);
        const double right = std::round(surface.right.x);
        const double y = std::round(surface.left.y);
        al_draw_filled_rectangle(left, y, right, y + 8, rail);
        al_draw_filled_rectangle(left, y, right, y + 1, edge);
        al_draw_filled_rectangle(left, y + 7, right, y + 8, tread);
        for (double x = left + std::floor(conveyors.beltOffsets()[i]) - 8.0; x < right; x += 8.0) {
            if (x + 4 > left) {
                al_draw_filled_rectangle(std::max(x, left), y + 2, std::min(x + 4, right), y + 4, tread);
            }
        }
        if (mixingYard) {
            const auto ends = al_map_rgb(79, 154, 174);
            al_draw_filled_rectangle(left, y + 4, left + 2, y + 7, ends);
            al_draw_filled_rectangle(right - 2, y + 4, right, y + 7, ends);
        }
        if (debug && surface.surfaceVelocity != 0.0) {
            const double middle = (left + right) * 0.5;
            const double dx = surface.surfaceVelocity > 0.0 ? 8 : -8;
            al_draw_line(middle, y + 12, middle + dx, y + 12, guide, 1);
            al_draw_line(middle + dx, y + 12, middle + dx / 2, y + 10, guide, 1);
            al_draw_line(middle + dx, y + 12, middle + dx / 2, y + 14, guide, 1);
        }
    }
    for (const auto& tub : conveyors.tubs()) drawCementTub(tub, debug);
}

void drawCementTub(const CementTub& tub, bool debug) {
    constexpr std::array<std::string_view, 7> sprite{
        "...ccccc....", "..chhhccc...", ".chhhcchcc..", "rrrrrrrrrrrr",
        ".dssssssssd.", "..dsdssdjd..", "...dddddd..."
    };
    const ALLEGRO_COLOR colors[]{al_map_rgb(54, 68, 166), al_map_rgb(93, 128, 225),
        al_map_rgb(150, 209, 249), al_map_rgb(167, 203, 243), al_map_rgb(221, 169, 114),
        al_map_rgb(255, 225, 159)};
    constexpr std::string_view palette = "dsjrch";
    const double x = std::round(tub.feet.x) - 6;
    const double y = std::round(tub.feet.y) - 7;
    for (std::size_t row = 0; row < sprite.size(); ++row) {
        for (std::size_t col = 0; col < sprite[row].size(); ++col) {
            const auto shade = palette.find(sprite[row][col]);
            if (shade != std::string_view::npos) {
                al_draw_filled_rectangle(x + col, y + row, x + col + 1, y + row + 1, colors[shade]);
            }
        }
    }
    if (debug) {
        const auto box = tub.hitbox();
        al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, al_map_rgb(113, 242, 206), 1);
    }
}
