#include "gameplay/MovementLab.hpp"

#include "gameplay/ConveyorSprites.hpp"
#include "gameplay/Player.hpp"
#include "ui/PlatformRenderer.hpp"

#include <allegro5/allegro_primitives.h>

void drawMovementLab(const LevelGeometry& level, bool blue) {
    const auto rail = blue ? al_map_rgb(240, 181, 105) : al_map_rgb(107, 137, 173);
    for (const auto& ladder : level.ladders) {
        if (ladder.drawsLowerSection()) {
            continue;
        }
        const double left = ladder.centerX - 3.0;
        const double right = ladder.centerX + 3.0;
        const double drawnBottom = ladder.complete ? ladder.bottomY : (ladder.topY + ladder.bottomY) / 2.0;
        al_draw_filled_rectangle(left, ladder.topY, left + 1, drawnBottom, rail);
        al_draw_filled_rectangle(right - 1, ladder.topY, right, drawnBottom, rail);
        for (double y = ladder.topY + 4; y < drawnBottom; y += 5) {
            al_draw_filled_rectangle(left, y, right, y + 1, rail);
        }
    }
    drawRetractableLadders(level);
    ui::drawPlatforms(level, blue);
}

void drawCollisionDebug(const LevelGeometry& level, const Player& player) {
    const auto guide = al_map_rgb(250, 188, 93);
    const auto barrelGuide = al_map_rgb(104, 168, 230);
    for (const auto& ladder : level.ladders) {
        const double halfWidth = ladder.width / 2.0;
        if (!ladder.complete && ladder.barrelPathOnIncomplete) {
            al_draw_line(ladder.centerX, ladder.topY, ladder.centerX, ladder.bottomY, barrelGuide, 1.0);
        }
        if (!ladder.playerClimbable) {
            continue;
        }
        al_draw_rectangle(ladder.centerX - halfWidth, ladder.accessibleTopY(), ladder.centerX + halfWidth,
                          ladder.bottomY, guide, 1.0);
        if (!ladder.connected()) {
            al_draw_line(ladder.centerX - halfWidth, ladder.topY,
                         ladder.centerX + halfWidth, ladder.topY, guide, 1.0);
        }
    }
    const auto surfaceLine = al_map_rgb(245, 126, 169);
    for (const auto& surface : level.platforms) {
        if (!surface.active || (surface.elevator && (!surface.elevator->active || surface.elevator->recycled))) {
            continue;
        }
        al_draw_line(surface.left.x, surface.left.y, surface.right.x, surface.right.y, surfaceLine, 1.0);
    }
    const auto playerGuide = player.grounded() ? al_map_rgb(127, 242, 165) : al_map_rgb(119, 217, 255);
    const auto box = player.hitbox();
    al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, playerGuide, 1.0);
    const auto feet = player.feet();
    al_draw_filled_circle(feet.x, feet.y, 1.5, playerGuide);
}
