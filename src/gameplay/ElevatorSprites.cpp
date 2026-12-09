#include "gameplay/ElevatorSprites.hpp"

#include <allegro5/allegro_primitives.h>

#include <array>
#include <cmath>
#include <string_view>

namespace {
void fill(double left, double top, double right, double bottom, ALLEGRO_COLOR color) {
    al_draw_filled_rectangle(left, top, right, bottom, color);
}

void drawSpring(const Spring& spring, bool debug) {
    constexpr std::array<std::string_view, 7> extended{
        "..oooooo..", ".oyyyyyyo.", "..ossooo..", "..oossoo..", "..ooosso..", ".occcccco.", "..oooooo.."
    };
    constexpr std::array<std::string_view, 7> compressed{
        "..........", "..........", "..oooooo..", ".oyyyyyyo.", "..osssso..", ".occcccco.", "..oooooo.."
    };
    constexpr std::string_view palette = "oysc";
    const ALLEGRO_COLOR colors[]{al_map_rgb(95, 57, 104), al_map_rgb(247, 197, 126),
                                al_map_rgb(236, 222, 236), al_map_rgb(212, 105, 140)};
    const bool compressedPose = spring.state == SpringState::Bouncing && (spring.phase < 0.13 || spring.phase > 0.89);
    const auto& pixels = compressedPose ? compressed : extended;
    const double x = std::round(spring.feet.x) - 5;
    const double y = std::round(spring.feet.y) - pixels.size();
    for (std::size_t row = 0; row < pixels.size(); ++row) {
        for (std::size_t column = 0; column < pixels[row].size(); ++column) {
            const auto shade = palette.find(pixels[row][column]);
            if (shade != std::string_view::npos) {
                fill(x + column, y + row, x + column + 1, y + row + 1, colors[shade]);
            }
        }
    }
    if (debug) {
        const auto box = spring.hitbox();
        al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, al_map_rgb(255, 221, 141), 1);
    }
}
}  // namespace

void drawElevatorStage(const LevelGeometry& level, const ElevatorStage& stage, bool debug) {
    const auto rail = al_map_rgb(70, 104, 150);
    const auto edge = al_map_rgb(135, 203, 231);
    const auto guides = al_map_rgb(125, 232, 213);
    if (debug) {
        for (const auto& shaft : stage.course().shafts) {
            al_draw_rectangle(shaft.leftX, shaft.topY, shaft.leftX + shaft.width, shaft.bottomY, guides, 1.0);
        }
        for (const auto& area : stage.course().lethalRegions) {
            al_draw_rectangle(area.x, area.y, area.x + area.width, area.y + area.height, al_map_rgb(255, 130, 160), 1);
        }
    }
    for (const auto& platform : stage.platforms()) {
        const auto& surface = level.platforms[platform.surfaceIndex];
        if (!surface.elevator->active) {
            continue;
        }
        const auto& shaft = stage.course().shafts[platform.shaft];
        const double x = std::round(surface.left.x);
        const double right = std::round(surface.right.x);
        const double y = std::round(surface.left.y);
        fill(x, y, right, y + shaft.platformHeight, rail);
        fill(x, y, right, y + 1, edge);
        fill(x + 2, y + 2, x + 4, y + 4, edge);
        fill(right - 4, y + 2, right - 2, y + 4, edge);
    }
    for (const auto& spring : stage.springs().springs()) {
        drawSpring(spring, debug);
    }
}
