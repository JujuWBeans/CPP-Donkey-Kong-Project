#include "gameplay/RivetLab.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>

void drawRivetHardware(double left, double right, double y) {
    const auto gold = al_map_rgb(243, 177, 58);
    const auto glint = al_map_rgb(255, 232, 144);
    const auto shadow = al_map_rgb(119, 74, 46);
    const double x = std::round((left + right) * 0.5);
    al_draw_filled_rectangle(left, y, right, y + 2, gold);
    al_draw_filled_rectangle(x - 2, y + 2, x + 2, y + 5, shadow);
    al_draw_filled_rectangle(x - 1, y + 2, x + 1, y + 4, gold);
    if (right - left >= 3) al_draw_filled_rectangle(left + 1, y, x + 1, y + 1, glint);
}

void drawRivets(const RivetStage& stage, const LevelGeometry& live, bool debug) {
    const auto gold = al_map_rgb(243, 177, 58);
    const auto glint = al_map_rgb(255, 232, 144);
    const auto missing = al_map_rgb(215, 114, 101);
    if (debug && stage.course().kong && stage.course().kong->contact) {
        const auto region = *stage.course().kong->contact;
        al_draw_rectangle(region.x, region.y, region.x + region.width, region.y + region.height, missing, 1);
    }
    for (const auto& rivet : stage.rivets()) {
        const auto& surface = live.platforms[rivet.platform];
        const double y = std::round(surface.left.y);
        const double x = std::round((surface.left.x + surface.right.x) * 0.5);
        const double left = std::round(surface.left.x);
        const double right = std::round(surface.right.x);
        if (rivet.present && surface.active) {
            drawRivetHardware(left, right, y);
        } else if (rivet.flash > 0.0) {
            const double spread = std::floor(2 + 22 * (0.22 - rivet.flash));
            al_draw_filled_rectangle(x - spread, y - spread, x - spread + 2, y - spread + 2, gold);
            al_draw_filled_rectangle(x + spread, y - spread - 2, x + spread + 2, y - spread, glint);
        }
        if (debug) {
            const auto region = rivet.interaction;
            al_draw_rectangle(region.x, region.y, region.x + region.width, region.y + region.height,
                              rivet.present ? glint : missing, 1);
            if (!surface.active) {
                for (double left = surface.left.x; left < surface.right.x; left += 4) {
                    al_draw_line(left, y, std::min(left + 2, surface.right.x), y, missing, 1);
                }
            }
        }
    }
}
