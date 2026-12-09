#include "gameplay/CombatSprites.hpp"

#include <allegro5/allegro_primitives.h>

#include <array>
#include <cmath>
#include <string_view>

namespace {
using Flame = std::array<std::string_view, 12>;
constexpr std::array<Flame, 2> flames{{
    {".....r....", "....rr....", "..r.roy...", "..rrooy.r.", ".rrroyorr.", ".rroyoyrr.",
     "rrooyyyrr.", "rooyeyeorr", "rooyeyeorr", ".royyyyor.", ".rroooorr.", "..rrrrrr.."},
    {"...r......", "...ro...r.", "..rro..rr.", "..roorrro.", ".rrorooro.", ".rroyoyrr.",
     "rrooyyyrr.", "rooyeyeorr", "rooyeyeorr", ".royyyyor.", ".rroooorr.", "..rrrrrr.."}
}};
constexpr std::array<Flame, 2> foxFlames{{
    {".r....r...", ".rr..roo..", ".oorrro...", "..ooooorr.", ".royyyyorr", "royeyeyo.r",
     "royyyyyoor", "rooyyyyorr", ".roooorrr.", "..rrrrrrr.", ".ro...or..", ".rr....r.."},
    {"..r...r...", ".or..orr..", ".oorrro...", "..ooooorr.", ".royyyyorr", "royeyeyo.r",
     "royyyyyoor", "rooyyyyorr", ".roooorrr.", "..rrrrrrr.", "..or..o.r.", "...r..rr.."}
}};

ALLEGRO_COLOR flameColor(char pixel, bool vulnerable) {
    switch (pixel) {
    case 'r': return vulnerable ? al_map_rgb(54, 81, 201) : al_map_rgb(218, 45, 60);
    case 'o': return vulnerable ? al_map_rgb(85, 174, 249) : al_map_rgb(255, 127, 53);
    case 'e': return al_map_rgb(43, 25, 48);
    default: return al_map_rgb(255, 234, 135);
    }
}

void filled(Rect box, ALLEGRO_COLOR color) {
    al_draw_filled_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, color);
}

void drawFireball(const Fireball& fireball, bool vulnerable, bool debug) {
    const auto feet = fireball.feet();
    const bool climbing = fireball.state() == FireballState::ClimbingUp ||
                          fireball.state() == FireballState::ClimbingDown;
    const auto pose = static_cast<std::size_t>(std::fmod(fireball.age() * (climbing ? 12.0 : 8.0), 2.0));
    const bool flip = climbing ? pose == 1 : fireball.direction() < 0;
    const double x = std::round(feet.x) - 5.0;
    const double y = std::round(feet.y) - 12.0;
    const int firstRow = fireball.interactive() ? 0 : 4 + (pose == 0 ? 3 : 0);
    const auto& frame = fireball.kind() == FlameKind::Firefox ? foxFlames[pose] : flames[pose];
    for (int row = firstRow; row < 12; ++row) {
        for (int col = 0; col < 10; ++col) {
            const char symbol = frame[row][flip ? 9 - col : col];
            if (symbol != '.') {
                filled({x + col, y + row, 1, 1}, flameColor(symbol, vulnerable));
            }
        }
    }
    if (debug && fireball.interactive()) {
        const auto box = fireball.hitbox();
        const auto marker = al_map_rgb(255, 130, 160);
        al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, marker, 1);
        al_draw_line(feet.x, feet.y, feet.x + fireball.direction() * 7.0, feet.y, marker, 1);
    }
}

void drawHammer(Rect head, Point base, bool debug) {
    const auto grip = al_map_rgb(198, 135, 73);
    const auto tip = al_map_rgb(177, 195, 224);
    al_draw_line(std::round(base.x), std::round(base.y), head.x + head.width / 2,
                 head.y + head.height / 2, grip, 2);
    // The rendered head uses the exact collision extents before pixel rounding.
    const Rect pixels{std::round(head.x), std::round(head.y), head.width, head.height};
    filled(pixels, al_map_rgb(83, 102, 147));
    filled({pixels.x + 1, pixels.y + 1, pixels.width - 2, 2}, tip);
    filled({pixels.x + 1, pixels.y + pixels.height - 2, pixels.width - 2, 1}, tip);
    if (debug) {
        al_draw_rectangle(head.x, head.y, head.x + head.width, head.y + head.height,
                          al_map_rgb(129, 255, 206), 1);
    }
}
}  // namespace

void drawOilDrum(Rect drum, const OilDrum& oil) {
    const double bottom = drum.y + drum.height;
    const auto rim = al_map_rgb(114, 180, 244);
    filled({drum.x + 1, drum.y + 2, drum.width - 2, drum.height - 2}, al_map_rgb(33, 73, 158));
    filled({drum.x, drum.y + 2, drum.width, 2}, rim);
    filled({drum.x, bottom - 3, drum.width, 2}, rim);
    filled({drum.x + 4, drum.y + 7, drum.width - 8, 3}, al_map_rgb(251, 224, 144));
    if (oil.lit()) {
        const bool tall = std::fmod(oil.age() * 8.0, 2.0) >= 1.0;
        const double height = oil.state() == OilState::Igniting ? 3.0 : (tall ? 8.0 : 6.0);
        const double x = std::round(drum.x + drum.width / 2.0);
        filled({x - 4, drum.y - 2, 8, 4}, flameColor('r', false));
        filled({x - 2, drum.y - height, 4, height + 1}, flameColor('o', false));
        filled({x, drum.y - height + 2, 2, height - 1}, flameColor('y', false));
    }
    if (oil.consumptionFlash() > 0.0) {
        const double rise = std::round(10.0 * (1.0 - oil.consumptionFlash() / 0.24));
        const double x = std::round(drum.x + drum.width / 2);
        filled({x - 6, drum.y - 4 - rise, 2, 2}, flameColor('o', false));
        filled({x + 5, drum.y - 3 - rise, 2, 2}, flameColor('y', false));
        filled({x - 1, drum.y - 7 - rise, 2, 2}, flameColor('y', false));
    }
}

void drawStageCombat(const StageCombat& combat, const Player& player, bool debug) {
    for (const auto& pickup : combat.hammer().pickups()) {
        if (pickup.available) {
            const double x = std::round(pickup.center.x);
            const double y = std::round(pickup.center.y);
            drawHammer({x - 4, y - 5, 8, 5}, {x, y + 5}, false);
        }
    }
    for (const auto& fireball : combat.fireballs()) {
        drawFireball(fireball, combat.hammer().active(), debug);
    }
    for (const auto& flash : combat.flashes()) {
        const auto x = std::round(flash.contact.x);
        const auto y = std::round(flash.contact.y) - 5;
        const double length = flash.remaining > 0.13 ? 5 : 8;
        const auto color = flameColor(flash.remaining > 0.13 ? 'y' : 'r', false);
        filled({x - length, y - 1, length * 2, 2}, color);
        filled({x - 1, y - length, 2, length * 2}, color);
    }
    if (combat.hammer().active()) {
        const auto feet = player.feet();
        drawHammer(combat.hammer().attackBox(feet, player.facing()),
                   {feet.x + (player.facing() == Facing::Right ? 4.0 : -4.0), feet.y - 10.0}, debug);
    }
}
