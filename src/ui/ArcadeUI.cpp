#include "ui/ArcadeUI.hpp"

#include "gameplay/HazardSprites.hpp"
#include "gameplay/MovementLab.hpp"
#include "gameplay/ObjectiveSprites.hpp"
#include "gameplay/Player.hpp"
#include "gameplay/PlayerSprite.hpp"
#include "ui/PlatformRenderer.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>

namespace ui {
namespace {
using Glyph = std::array<unsigned char, 7>;
// Five by seven pixel glyphs keep every label independent of installed fonts.
constexpr std::array<Glyph, 36> glyphs{{
    {{14,17,19,21,25,17,14}}, {{4,12,4,4,4,4,14}}, {{14,17,1,2,4,8,31}},
    {{30,1,1,14,1,1,30}}, {{2,6,10,18,31,2,2}}, {{31,16,16,30,1,1,30}},
    {{14,16,16,30,17,17,14}}, {{31,1,2,4,8,8,8}}, {{14,17,17,14,17,17,14}},
    {{14,17,17,15,1,1,14}},
    {{14,17,17,31,17,17,17}}, {{30,17,17,30,17,17,30}}, {{14,17,16,16,16,17,14}},
    {{30,17,17,17,17,17,30}}, {{31,16,16,30,16,16,31}}, {{31,16,16,30,16,16,16}},
    {{14,17,16,23,17,17,15}}, {{17,17,17,31,17,17,17}}, {{14,4,4,4,4,4,14}},
    {{7,2,2,2,2,18,12}}, {{17,18,20,24,20,18,17}}, {{16,16,16,16,16,16,31}},
    {{17,27,21,21,17,17,17}}, {{17,25,21,19,17,17,17}}, {{14,17,17,17,17,17,14}},
    {{30,17,17,30,16,16,16}}, {{14,17,17,17,21,18,13}}, {{30,17,17,30,20,18,17}},
    {{15,16,16,14,1,1,30}}, {{31,4,4,4,4,4,4}}, {{17,17,17,17,17,17,14}},
    {{17,17,17,17,17,10,4}}, {{17,17,17,21,21,21,10}}, {{17,17,10,4,10,17,17}},
    {{17,17,10,4,4,4,4}}, {{31,1,2,4,8,16,31}}
}};

ALLEGRO_COLOR white() { return al_map_rgb(255, 246, 221); }
ALLEGRO_COLOR gold() { return al_map_rgb(255, 195, 63); }
ALLEGRO_COLOR cyan() { return al_map_rgb(82, 218, 246); }
ALLEGRO_COLOR quiet() { return al_map_rgb(145, 158, 187); }

void text(std::string_view label, int x, int y, ALLEGRO_COLOR color, int scale = 1) {
    for (const char c : label) {
        Glyph glyph{};
        if (c >= '0' && c <= '9') glyph = glyphs[c - '0'];
        else if (c >= 'A' && c <= 'Z') glyph = glyphs[c - 'A' + 10];
        else if (c == '/') glyph = {{1,2,2,4,8,8,16}};
        else if (c == '-') glyph = {{0,0,0,31,0,0,0}};
        else if (c == '+') glyph = {{0,4,4,31,4,4,0}};
        else if (c == '=') glyph = {{0,0,31,0,31,0,0}};
        else if (c == '>') glyph = {{16,8,4,2,4,8,16}};
        for (int row = 0; row < 7; ++row) {
            for (int column = 0; column < 5; ++column) {
                if (glyph[row] & (1 << (4 - column))) {
                    al_draw_filled_rectangle(x + column * scale, y + row * scale,
                        x + (column + 1) * scale, y + (row + 1) * scale, color);
                }
            }
        }
        x += 6 * scale;
    }
}

void centered(std::string_view label, int y, ALLEGRO_COLOR color, int scale = 1) {
    const int width = (static_cast<int>(label.size()) * 6 - 1) * scale;
    text(label, (224 - width) / 2, y, color, scale);
}

std::string paddedNumber(std::uint64_t number, std::size_t width) {
    auto digits = std::to_string(number);
    if (digits.size() < width) digits.insert(0, width - digits.size(), '0');
    return digits;
}

void scoreNumber(std::uint64_t score, int x, int y) {
    const auto digits = paddedNumber(score, 6);
    if (digits.size() <= 17) {
        text(digits, x, y, white());
        return;
    }
    constexpr std::array<std::array<unsigned char, 5>, 10> compact{{
        {{7,5,5,5,7}}, {{2,6,2,2,7}}, {{7,1,7,4,7}}, {{7,1,7,1,7}}, {{5,5,7,1,1}},
        {{7,4,7,1,7}}, {{7,4,7,5,7}}, {{7,1,2,2,2}}, {{7,5,7,5,7}}, {{7,5,7,1,7}}
    }};
    for (const auto digit : digits) {
        const auto& glyph = compact[digit - '0'];
        for (int row = 0; row < 5; ++row) {
            for (int column = 0; column < 3; ++column) {
                if (glyph[row] & (4 >> column)) {
                    al_draw_filled_rectangle(x + column, y + row + 1, x + column + 1, y + row + 2, white());
                }
            }
        }
        x += 4;
    }
}

void button(std::string_view label, int y, bool selected) {
    const auto border = selected ? gold() : al_map_rgb(46, 59, 87);
    al_draw_filled_rectangle(26, y, 198, y + 21, border);
    al_draw_filled_rectangle(27, y + 1, 197, y + 20, al_map_rgb(15, 20, 38));
    centered(label, y + 7, selected ? gold() : white());
    if (selected) text(">", 34, y + 7, gold());
}
} // namespace

void drawMainMenu(int selection) {
    centered("C++", 32, al_map_rgb(160, 52, 47), 3);
    centered("C++", 29, gold(), 3);
    centered("KONG", 60, al_map_rgb(152, 45, 63), 3);
    centered("KONG", 57, al_map_rgb(255, 109, 92), 3);
    drawMarioArt(MarioArt::Victory, {112, 111}, Facing::Right);
    constexpr std::array<const char*, mainMenuItems> labels{{"NEW GAME", "DEMO", "AUDIO OPTIONS", "QUIT"}};
    for (int row = 0; row < mainMenuItems; ++row) {
        button(labels[row], mainMenuTop + row * mainMenuSpacing, selection == row);
    }
    centered("UP/DOWN SELECT", 228, quiet());
    centered("ENTER OR CLICK", 241, white());
}

void drawAudioOptions(int selection, const std::array<float, 3>& volumes,
                      const std::array<bool, 3>& muted) {
    centered("AUDIO", 32, gold(), 3);
    constexpr std::array<const char*, 3> labels{{"MASTER", "MUSIC", "SFX"}};
    for (int row = 0; row < 3; ++row) {
        const int y = 90 + row * 30;
        text(labels[row], 22, y + 4, selection == row ? gold() : white());
        const int filled = static_cast<int>(std::lround(std::clamp(volumes[row], 0.0f, 1.0f) * 10));
        for (int step = 0; step < 10; ++step) {
            const auto color = step < filled && !muted[row] ? cyan() : al_map_rgb(42, 52, 76);
            al_draw_filled_rectangle(82 + step * 9, y + 2, 89 + step * 9, y + 13, color);
        }
        const auto value = muted[row] ? std::string("OFF") : std::to_string(filled * 10);
        text(value, 180, y + 4, muted[row] ? quiet() : white());
        if (selection == row) text(">", 10, y + 4, gold());
    }
    button("BACK", 192, selection == 3);
    centered("LEFT/RIGHT VOLUME", 226, quiet());
    centered("ENTER MUTE  ESC BACK", 240, quiet());
}

void drawHud(std::uint64_t score, std::uint64_t highScore, unsigned cycle, int lives, unsigned bonus) {
    text("1UP", 8, 5, al_map_rgb(255, 109, 92));
    text("HIGH SCORE", 117, 5, al_map_rgb(255, 109, 92));
    scoreNumber(score, 8, 15);
    scoreNumber(highScore, 117, 15);
    text("L=" + paddedNumber(cycle, 2), 8, 28, cyan());
    text("BONUS " + paddedNumber(bonus, 4), 76, 28, bonus <= 1000 ? al_map_rgb(255, 109, 92) : gold());
    for (int i = 0; i < std::clamp(lives, 0, 4); ++i) {
        drawMarioArt(MarioArt::Idle, {158.0 + i * 17, 40}, Facing::Right);
    }
}

void drawScorePopups(const ScorePopups& popups) {
    for (const auto& popup : popups.active()) {
        const auto label = "+" + std::to_string(popup.points);
        const int width = static_cast<int>(label.size()) * 6 - 1;
        const auto position = popup.position();
        const int x = static_cast<int>(std::round(std::clamp(position.x - width / 2.0, 2.0, 222.0 - width)));
        const int y = static_cast<int>(std::round(std::clamp(position.y, 43.0, 245.0)));
        const double alpha = popup.opacity();
        const auto color = [alpha](int r, int g, int b) {
            return al_map_rgba(static_cast<unsigned char>(r * alpha),
                               static_cast<unsigned char>(g * alpha),
                               static_cast<unsigned char>(b * alpha),
                               static_cast<unsigned char>(255 * alpha));
        };
        const auto outline = color(6, 9, 20);
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx || dy) text(label, x + dx, y + dy, outline);
            }
        }
        const auto ink = color(255, 255, 255);
        text(label, x, y, ink);
        if (popup.age < 0.12) {
            const int sparkleX = x + width + 4;
            al_draw_line(sparkleX - 2, y + 3, sparkleX + 2, y + 3, ink, 1);
            al_draw_line(sparkleX, y + 1, sparkleX, y + 5, ink, 1);
        }
    }
}

void drawPaused() {
    // Draw only glyph pixels: the world remains visible through the entire logo.
    centered("PAUSED", 119, al_map_rgb(8, 11, 20), 3);
    centered("PAUSED", 115, cyan(), 3);
    centered("PAUSED", 113, white(), 3);
    centered("PRESS P TO RESUME", 146, white());
}

void drawGameOver(std::uint64_t score, bool newRecord) {
    al_draw_filled_rectangle(0, 77, 224, 180, al_map_rgba(7, 10, 23, 215));
    centered("GAME OVER", 98, al_map_rgb(255, 109, 92), 2);
    centered("SCORE " + paddedNumber(score, 6), 123, white());
    if (newRecord) centered("NEW HIGH SCORE", 137, gold());
    centered("ENTER NEW GAME  ESC MENU", 159, quiet());
}

void drawStageClear(bool hasNextLevel) {
    al_draw_filled_rectangle(0, 87, 224, 180, al_map_rgba(7, 10, 23, 215));
    centered("LEVEL CLEAR", 99, gold(), 2);
    centered(hasNextLevel ? "ENTER NEXT LEVEL" : "ENTER PLAY AGAIN", 138, white());
    centered("ESC FOR MENU", 157, quiet());
}

void drawOpening(const CinematicTimeline& timeline, const LevelGeometry& geometry, bool guides) {
    al_clear_to_color(al_map_rgb(10, 15, 27));
    const auto frame = timeline.opening();
    auto visible = geometry;
    for (std::size_t i = 0; i < visible.platforms.size(); ++i) {
        auto& deck = visible.platforms[i];
        const double stable = timeline.girderSettle(i, visible.platforms.size());
        const double middle = std::round((deck.left.y + deck.right.y) / 2.0);
        const double lift = i % 2 == 0 ? -8.0 : 5.0;
        deck.left.y = std::round(middle + lift + (deck.left.y - middle - lift) * stable);
        deck.right.y = std::round(middle + lift + (deck.right.y - middle - lift) * stable);
    }
    if (frame.phase == OpeningPhase::Reveal) drawMovementLab(visible);
    else ui::drawPlatforms(visible);

    const auto steel = al_map_rgb(58, 97, 129);
    const auto brace = al_map_rgb(38, 66, 94);
    al_draw_filled_rectangle(35, 61, 37, 222, steel);
    al_draw_filled_rectangle(49, 61, 51, 222, steel);
    for (int y = 64; y <= 221; y += 7) al_draw_filled_rectangle(36, y, 50, y + 1, brace);
    al_draw_filled_rectangle(32, 221, 57, 225, steel);
    al_draw_filled_rectangle(35, 66, 97, 69, steel);
    al_draw_filled_rectangle(69, 68, 73, 76, brace);
    al_draw_filled_rectangle(88, 55, 92, 61, frame.phase >= OpeningPhase::Release ? cyan() : gold());
    centered("NIGHT SHIFT", 19, quiet());
    if (frame.phase == OpeningPhase::Climb) drawClimbingKong(frame.kong, frame.alternate);
    else drawStageKong({frame.kong, 1, frame.alternate, frame.alternate});
    drawPaulineArt(frame.carried ? RescuePose::Carried :
                   frame.phase == OpeningPhase::Reveal ? RescuePose::Help : RescuePose::Idle,
                   frame.pauline, true);
    if (guides) {
        for (const auto point : {frame.kong, frame.pauline}) {
            al_draw_line(point.x - 3, point.y, point.x + 4, point.y, cyan(), 1);
            al_draw_line(point.x, point.y - 3, point.x, point.y + 4, cyan(), 1);
        }
    }
}

void drawHeight(BoardProgress progress, std::string_view boardName) {
    al_clear_to_color(al_map_rgb(0, 0, 0));
    centered("ASCENT RECORD", 32, gold(), 2);
    const auto steel = al_map_rgb(38, 76, 108);
    const int lit = static_cast<int>(progress.heightIndex());
    al_draw_filled_rectangle(55, 63, 59, 197, steel);
    for (int i = 0; i <= static_cast<int>(maxHeightIndex); ++i) {
        const int y = 190 - i * 24;
        const auto ink = i == lit ? gold() : i < lit ? cyan() : quiet();
        al_draw_filled_rectangle(51, y, i == lit ? 80 : 67, y + 2, ink);
        if (i == lit) {
            al_draw_filled_rectangle(76, y - 5, 83, y + 7, ink);
            text(std::to_string(25 * (i + 1)) + " M", 89, y - 6, ink, 2);
        } else {
            text(std::to_string(25 * (i + 1)), 76, y - 2, ink);
        }
    }
    auto name = std::string(boardName.substr(boardName.find('|') == std::string_view::npos ?
                                             0 : boardName.find('|') + 2));
    for (auto& c : name) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    centered(name.substr(0, 34), 218, white());
    centered("CYCLE " + std::to_string(progress.cycle), 235, cyan());
}

void drawCinematicDebug(std::string_view phase, unsigned tick, bool paused,
                        std::optional<Point> kong, std::optional<Point> player, std::optional<Point> pauline) {
    al_draw_filled_rectangle(0, 0, 224, 33, al_map_rgb(8, 14, 23));
    text(phase, 5, 4, cyan());
    text("T" + std::to_string(tick) + (paused ? " PAUSE" : ""), 147, 4, gold());
    const auto coordinates = [](std::string name, Point p) {
        return name + std::to_string(std::lround(p.x)) + "/" + std::to_string(std::lround(p.y));
    };
    if (kong) text(coordinates("K", *kong), 5, 15, white());
    if (player) text(coordinates("M", *player), 77, 15, white());
    if (pauline) text(coordinates("P", *pauline), 149, 15, white());
    text("R REPLAY P PAUSE F5 STEP V BACK", 5, 25, quiet());
}

void drawDeveloperPanel(std::string_view heading, const std::vector<std::string>& rows, int selected,
                        std::string_view status) {
    al_draw_filled_rectangle(4, 5, 220, 251, al_map_rgba(9, 15, 29, 246));
    al_draw_rectangle(4.5, 5.5, 219.5, 250.5, cyan(), 1);
    centered(heading, 17, gold(), 2);
    for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
        const int y = 41 + row * 16;
        if (row == selected) {
            al_draw_filled_rectangle(10, y - 3, 214, y + 10, al_map_rgb(38, 53, 74));
            text(">", 14, y, gold());
        }
        text(rows[row], 24, y, row == selected ? gold() : white());
    }
    centered(status.substr(0, 34), 232, cyan());
}

int developerRowAt(Point point, int count) {
    if (point.x < 10 || point.x >= 214 || point.y < 38) return -1;
    const int row = (static_cast<int>(point.y) - 38) / 16;
    return row < count ? row : -1;
}

void drawDeveloperBadge(std::string_view label, std::string_view status) {
    text(label.substr(0, 32), 8, 7, cyan());
    text(status.substr(0, 32), 8, 18, gold());
}

int audioRowAt(Point point) {
    if (point.x < 10 || point.x >= 214) return -1;
    for (int row = 0; row < 3; ++row) {
        if (point.y >= 88 + row * 30 && point.y < 110 + row * 30) return row;
    }
    if (point.x >= 26 && point.x < 198 && point.y >= 192 && point.y < 213) return 3;
    return -1;
}
} // namespace ui
