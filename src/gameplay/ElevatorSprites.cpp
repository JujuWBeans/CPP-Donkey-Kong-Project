#include "gameplay/ElevatorSprites.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace {
void fill(double left, double top, double right, double bottom, ALLEGRO_COLOR color) {
    al_draw_filled_rectangle(left, top, right, bottom, color);
}
}  // namespace

void drawSpring(const Spring& spring, bool debug) {
    constexpr std::array<std::string_view, 7> extended{
        "..oooooo..", ".oyyyyyyo.", "..ossooo..", "..oossoo..", "..ooosso..", ".occcccco.", "..oooooo.."
    };
    constexpr std::array<std::string_view, 7> compressed{
        "..........", "..........", "..oooooo..", ".oyyyyyyo.", "..osssso..", ".occcccco.", "..oooooo.."
    };
    constexpr std::string_view palette = "oysc";
    const ALLEGRO_COLOR colors[]{al_map_rgb(137, 54, 72), al_map_rgb(255, 189, 91),
                                al_map_rgb(251, 222, 158), al_map_rgb(239, 93, 103)};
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
void drawHoistYard(const LevelGeometry& level, const ElevatorCourse& course) {
    const auto track = al_map_rgb(46, 60, 71);
    const auto frame = al_map_rgb(108, 55, 25);
    const auto rail = al_map_rgb(250, 175, 66);
    const auto bolts = al_map_rgb(255, 224, 151);
    const auto rung = al_map_rgb(114, 209, 184);
    const auto pitMarker = al_map_rgb(106, 51, 33);
    for (const auto& pit : course.lethalRegions) {
        for (double x = pit.x + 5; x + 4 <= pit.x + pit.width; x += 12) {
            fill(x, pit.y + pit.height - 3, x + 4, pit.y + pit.height - 1, pitMarker);
        }
    }
    for (const auto& shaft : course.shafts) {
        const double right = shaft.leftX + shaft.width;
        fill(shaft.leftX - 1, shaft.topY, shaft.leftX, shaft.bottomY, track);
        fill(right, shaft.topY, right + 1, shaft.bottomY, track);
        for (double y = shaft.topY + 8; y < shaft.bottomY; y += 16) {
            fill(shaft.leftX - 2, y, shaft.leftX, y + 2, rail);
            fill(right, y, right + 2, y + 2, rail);
        }
        fill(shaft.leftX - 2, shaft.bottomY, right + 2, shaft.bottomY + 2, frame);
    }
    for (const auto& ladder : level.ladders) {
        const double left = ladder.centerX - ladder.width / 2;
        const double right = ladder.centerX + ladder.width / 2;
        fill(left, ladder.topY, left + 1, ladder.bottomY, rung);
        fill(right - 1, ladder.topY, right, ladder.bottomY, rung);
        for (double y = ladder.topY + 4; y < ladder.bottomY; y += 5) {
            fill(left, y, right, y + 1, rung);
        }
    }
    for (const auto& surface : level.platforms) {
        if (!surface.active || surface.elevator) continue;
        const double left = surface.left.x;
        const double right = surface.right.x;
        const double y = surface.left.y;
        fill(left, y, right, y + 7, frame);
        fill(left, y, right, y + 2, rail);
        fill(left, y + 6, right, y + 7, rail);
        for (double x = left + 2; x + 3 < right; x += 7) {
            fill(x, y + 1, x + 1, y + 2, bolts);
            fill(x + 1, y + 2, x + 3, y + 5, rail);
        }
        fill(left, y + 7, std::min(left + 3, right), y + 10, frame);
        fill(std::max(left, right - 3), y + 7, right, y + 10, frame);
    }
}

void drawLiftDeck(double left, double right, double y, double depth) {
    const auto rail = al_map_rgb(67, 78, 155);
    const auto edge = al_map_rgb(174, 219, 246);
    const auto brace = al_map_rgb(224, 139, 69);
    fill(left, y, right, y + depth, rail);
    fill(left, y, right, y + 1, edge);
    if (right - left >= 8 && depth >= 4) {
        fill(left + 2, y + 2, left + 4, y + 4, brace);
        fill(right - 4, y + 2, right - 2, y + 4, brace);
    }
}

void drawElevatorStage(const LevelGeometry& level, const ElevatorStage& stage, bool debug) {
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
        if (!surface.active || !surface.elevator->active) {
            continue;
        }
        const auto& shaft = stage.course().shafts[platform.shaft];
        const double x = std::round(surface.left.x);
        const double right = std::round(surface.right.x);
        const double y = std::round(surface.left.y);
        drawLiftDeck(x, right, y, shaft.platformHeight);
    }
    for (const auto& spring : stage.springs().springs()) {
        drawSpring(spring, debug);
    }
}
