#include "ui/PlatformRenderer.hpp"

#include "levels/LevelGeometry.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>

namespace ui {
void drawPlatforms(const LevelGeometry& level, bool blue) {
    const auto rail = blue ? al_map_rgb(88, 172, 249) : al_map_rgb(255, 55, 75);
    const auto web = blue ? al_map_rgb(24, 48, 88) : al_map_rgb(100, 16, 30);
    const auto brace = blue ? al_map_rgb(64, 112, 205) : al_map_rgb(225, 35, 55);
    constexpr double depth = 5.0;
    constexpr double braceWidth = 8.0;

    for (const auto& surface : level.platforms) {
        if (!surface.active || surface.elevator) {
            continue;
        }
        const float body[] = {
            static_cast<float>(surface.left.x), static_cast<float>(surface.left.y + 1.0),
            static_cast<float>(surface.right.x), static_cast<float>(surface.right.y + 1.0),
            static_cast<float>(surface.right.x), static_cast<float>(surface.right.y + depth),
            static_cast<float>(surface.left.x), static_cast<float>(surface.left.y + depth)
        };
        al_draw_filled_polygon(body, 4, web);
        if (blue) {
            for (double x = surface.left.x + 2; x + 2 <= surface.right.x; x += 7) {
                al_draw_filled_rectangle(x, surface.left.y + 2, x + 2, surface.left.y + 4, brace);
            }
            al_draw_line(surface.left.x, surface.left.y + 0.5,
                         surface.right.x, surface.right.y + 0.5, rail, 1.0);
            continue;
        }

        for (double x = surface.left.x; x < surface.right.x; x += braceWidth) {
            const double end = std::min(x + braceWidth, surface.right.x);
            const double middle = (x + end) / 2.0;
            al_draw_line(x, surface.heightAt(x) + 1.0,
                         middle, surface.heightAt(middle) + depth - 1.0, brace, 1.0);
            al_draw_line(middle, surface.heightAt(middle) + depth - 1.0,
                         end, surface.heightAt(end) + 1.0, brace, 1.0);
        }

        al_draw_line(surface.left.x, surface.left.y + 0.5,
                     surface.right.x, surface.right.y + 0.5, rail, 1.0);
        al_draw_line(surface.left.x, surface.left.y + depth - 0.5,
                     surface.right.x, surface.right.y + depth - 0.5, rail, 1.0);
    }
}
}  // namespace ui
