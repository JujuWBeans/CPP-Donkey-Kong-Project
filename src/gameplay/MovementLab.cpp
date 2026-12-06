#include "gameplay/MovementLab.hpp"

#include "gameplay/Player.hpp"

#include <allegro5/allegro_primitives.h>

void drawMovementLab(const LevelGeometry& level) {
    const auto rail = al_map_rgb(107, 137, 173);
    for (const auto& ladder : level.ladders) {
        const double left = ladder.centerX - 3.0;
        const double right = ladder.centerX + 3.0;
        const double drawnBottom = ladder.complete ? ladder.bottomY : (ladder.topY + ladder.bottomY) / 2.0;
        al_draw_filled_rectangle(left, ladder.topY, left + 1, drawnBottom, rail);
        al_draw_filled_rectangle(right - 1, ladder.topY, right, drawnBottom, rail);
        for (double y = ladder.topY + 4; y < drawnBottom; y += 5) {
            al_draw_filled_rectangle(left, y, right, y + 1, rail);
        }
    }
    const auto surfaceColor = al_map_rgb(111, 187, 222);
    const auto underside = al_map_rgb(48, 86, 127);
    for (const auto& surface : level.platforms) {
        al_draw_line(surface.left.x, surface.left.y + 3.0, surface.right.x,
                     surface.right.y + 3.0, underside, 4.0);
        al_draw_line(surface.left.x, surface.left.y + 0.5, surface.right.x,
                     surface.right.y + 0.5, surfaceColor, 1.0);
    }
}

void drawCollisionDebug(const LevelGeometry& level, const Player& player) {
    const auto guide = al_map_rgb(250, 188, 93);
    for (const auto& ladder : level.ladders) {
        const double halfWidth = ladder.width / 2.0;
        al_draw_rectangle(ladder.centerX - halfWidth, ladder.topY, ladder.centerX + halfWidth,
                          ladder.bottomY, guide, 1.0);
    }
    const auto surfaceLine = al_map_rgb(245, 126, 169);
    for (const auto& surface : level.platforms) {
        al_draw_line(surface.left.x, surface.left.y, surface.right.x, surface.right.y, surfaceLine, 1.0);
    }
    const auto playerGuide = player.grounded() ? al_map_rgb(127, 242, 165) : al_map_rgb(119, 217, 255);
    const auto box = player.hitbox();
    al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, playerGuide, 1.0);
    const auto feet = player.feet();
    al_draw_filled_circle(feet.x, feet.y, 1.5, playerGuide);
}
