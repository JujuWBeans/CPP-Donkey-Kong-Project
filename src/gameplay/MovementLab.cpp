#include "gameplay/MovementLab.hpp"

#include "gameplay/BarrelHazards.hpp"
#include "gameplay/Player.hpp"

#include <allegro5/allegro_primitives.h>

const LevelGeometry& movementLab() {
    constexpr PlatformSurface lowerSlope{{65, 177}, {119, 157}};
    constexpr PlatformSurface upperSlope{{75, 111}, {134, 128}};
    constexpr PlatformSurface rightUpperSlope{{134, 128}, {169, 111}};
    constexpr PlatformSurface rightLowerSlope{{149, 157}, {192, 173}};
    static const LevelGeometry lab{
        {0, 0, 224, 256},
        {30, 224},
        {
            {{12, 224}, {212, 224}},
            {{18, 177}, {65, 177}}, lowerSlope, {{119, 157}, {149, 157}},
            rightLowerSlope, {{192, 173}, {206, 173}},
            {{24, 111}, {75, 111}}, upperSlope,
            rightUpperSlope, {{169, 111}, {193, 111}}
        },
        {{44, 10, 177, 224}, {105, 10, upperSlope.heightAt(105), lowerSlope.heightAt(105)},
         {160, 10, rightUpperSlope.heightAt(160), rightLowerSlope.heightAt(160), false, false, true}}
    };
    return lab;
}

const BarrelCourse& movementLabBarrelCourse() {
    static const BarrelCourse course{
        {{47, 111}, {68, 111}, 1},
        {{0, 1, 2}, {1, -1, -1, -1, -1, -1, 1, 1, 1, 1}},
        Rect{65, 208, 13, 16}
    };
    return course;
}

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
