#include "gameplay/CombatSprites.hpp"

#include "PixelSprite.hpp"

#include <algorithm>
#include <cmath>

namespace {
using Flame = sprite::Frame<12>;
constexpr std::array<Flame, 2> flames{{
    {".....r....", "....rr....", "...ro.r...", "..rooor...", "..rooyrr..", ".rooyyorr.",
     ".roeyyeorr", "roykyykyor", "royyyyyyor", ".royyyyorr", ".rroooorr.", "..rrrrrr.."},
    {"...r......", "...rr.r...", "..rorro...", "..rooorr..", "..rooyor..", ".rooyyorr.",
     ".roeyyeorr", "roykyykyor", "royyyyyyor", ".royyyyorr", ".rroooorr.", "..rrrrrr.."}
}};
constexpr std::array<Flame, 2> foxFlames{{
    {".r....r...", ".rr...rr..", ".or...or..", ".oor.roor.", "rooorroor.", "royyyoooor",
     "royekeyoor", "royeykyoor", ".royyyyorr", ".rroooorr.", "..rr..rr..", "..rr...r.."},
    {"..r....r..", ".rr...rr..", ".or..ror..", ".oorroor..", "rooorroor.", "royyyoooor",
     "royekeyoor", "royeykyoor", ".royyyyorr", ".rroooorr.", ".rr...rr..", ".r....rr.."}
}};
constexpr sprite::Frame<5> spark{"....", ".r..", ".o.r", "oyor", "rrrr"};
constexpr sprite::Frame<3> oilLetters{"ccc.c.c..", "c.c.c.c..", "ccc.c.ccc"};

ALLEGRO_COLOR flameInk(char pixel, bool vulnerable) {
    switch (pixel) {
    case 'r': return vulnerable ? al_map_rgb(67, 94, 218) : al_map_rgb(230, 51, 58);
    case 'o': return vulnerable ? al_map_rgb(108, 196, 246) : al_map_rgb(255, 126, 50);
    case 'k': return al_map_rgb(52, 29, 45);
    case 'e': return al_map_rgb(255, 249, 219);
    default: return vulnerable ? al_map_rgb(183, 235, 255) : al_map_rgb(255, 218, 118);
    }
}

void fill(double x, double y, double width, double height, ALLEGRO_COLOR color) {
    if (width > 0 && height > 0) al_draw_filled_rectangle(x, y, x + width, y + height, color);
}

void gripLine(Point hand, Point head) {
    int x = static_cast<int>(std::round(hand.x));
    int y = static_cast<int>(std::round(hand.y));
    const int toX = static_cast<int>(std::round(head.x));
    const int toY = static_cast<int>(std::round(head.y));
    const int dx = std::abs(toX - x);
    const int dy = -std::abs(toY - y);
    const int stepX = x < toX ? 1 : -1;
    const int stepY = y < toY ? 1 : -1;
    int error = dx + dy;
    while (x != toX || y != toY) {
        fill(x, y, 1, 1, al_map_rgb(240, 154, 73));
        const int previous = 2 * error;
        if (previous >= dy) { error += dy; x += stepX; }
        if (previous <= dx) { error += dx; y += stepY; }
    }
}
} // namespace

void drawFlameArt(Point feet, FlameKind kind, FireballState state, int direction, double age, bool vulnerable) {
    const auto ink = [vulnerable](char symbol) { return flameInk(symbol, vulnerable); };
    const bool climb = state == FireballState::ClimbingUp || state == FireballState::ClimbingDown;
    const auto frame = static_cast<std::size_t>(std::fmod(age * (climb ? 12.0 : 9.0), 2.0));
    const bool flip = climb ? (frame == 1) != (direction < 0) : direction < 0;
    if (state == FireballState::Emerging && age < 0.18) {
        sprite::draw(spark, feet, ink, frame == 1);
        return;
    }
    sprite::draw(kind == FlameKind::Firefox ? foxFlames[frame] : flames[frame], feet, ink, flip);
}

void drawHammerArt(Rect head, Point hand, bool showCollision) {
    const auto x = std::round(head.x);
    const auto y = std::round(head.y);
    const auto width = std::round(head.x + head.width) - x;
    const auto height = std::round(head.y + head.height) - y;
    gripLine(hand, {x + width / 2, y + height / 2});
    fill(x, y, width, height, al_map_rgb(124, 37, 62));
    fill(x + 1, y + 1, width - 2, height - 2, al_map_rgb(219, 57, 79));
    fill(x, y + 1, 1, height - 2, al_map_rgb(248, 177, 122));
    fill(x + width - 1, y + 1, 1, height - 2, al_map_rgb(248, 177, 122));
    fill(x + 2, y + 1, width - 4, 1, al_map_rgb(255, 222, 164));
    if (showCollision) {
        al_draw_rectangle(head.x, head.y, head.x + head.width, head.y + head.height, al_map_rgb(129, 255, 206), 1);
    }
}

void drawHammerPickupArt(Point center) {
    drawHammerArt({center.x - 4, center.y - 4, 8, 5}, {center.x, center.y + 5});
}

void drawOilDrum(Rect drum, const OilDrum& oil, std::optional<Rect> lethalFlame) {
    const auto x = std::round(drum.x);
    const auto y = std::round(drum.y);
    const auto width = std::round(drum.x + drum.width) - x;
    const auto height = std::round(drum.y + drum.height) - y;
    const auto rim = al_map_rgb(96, 196, 243);
    const auto navy = al_map_rgb(41, 80, 183);
    fill(x + 1, y, width - 2, height, navy);
    fill(x, y + 1, width, 2, rim);
    fill(x, y + height - 2, width, 1, rim);
    fill(x + 2, y + 3, 1, height - 5, al_map_rgb(78, 132, 220));
    if (width >= 11 && height >= 9) {
        sprite::draw(oilLetters, {x + width / 2, y + height / 2 + 2},
                     [rim](char) { return rim; });
    }
    if (oil.lit()) {
        const bool tall = std::fmod(oil.age() * 8.0, 2.0) >= 1.0;
        const bool igniting = oil.state() == OilState::Igniting;
        const double fy = igniting ? 3.0 : tall ? 8.0 : 6.0;
        const Rect flame = lethalFlame.value_or(Rect{x + width / 2 - 4, y - fy, 8, fy + 2});
        const auto left = std::round(flame.x);
        const auto tip = std::round(flame.y);
        const auto flameWidth = std::round(flame.x + flame.width) - left;
        const auto flameHeight = std::round(flame.y + flame.height) - tip;
        fill(left, tip + 2, flameWidth, flameHeight - 2, flameInk('r', false));
        fill(left + 1, tip + 1, flameWidth - 2, flameHeight - 1, flameInk('o', false));
        const auto core = left + std::round(flameWidth / 2.0);
        fill(core - (tall ? 2 : 0), tip, 2, flameHeight - 1, flameInk('y', false));
        fill(core - 1, tip + 2, 2, std::max(1.0, flameHeight - 3), flameInk('e', false));
    }
    if (oil.consumptionFlash() > 0.0) {
        const double rise = std::round(9.0 * (1.0 - oil.consumptionFlash() / 0.24));
        const double center = std::round(x + width / 2);
        fill(center - 5, y - rise - 3, 1, 2, flameInk('o', false));
        fill(center + 5, y - rise - 4, 1, 1, flameInk('y', false));
        fill(center, y - rise - 7, 1, 2, flameInk('o', false));
    }
}

void drawDestructionArt(const DestructionFlash& flash) {
    const auto x = std::round(flash.contact.x);
    const auto y = std::round(flash.contact.y) - 5;
    const bool early = flash.remaining > 0.14;
    const double radius = early ? 4 : 7;
    const auto rim = flash.hazard == HazardKind::Firefox || flash.hazard == HazardKind::Fireball ?
                     al_map_rgb(133, 208, 249) : al_map_rgb(249, 152, 74);
    const auto core = al_map_rgb(255, 225, 143);
    if (early) {
        fill(x - 1, y - radius, 2, radius * 2, core);
        fill(x - radius, y - 1, radius * 2, 2, core);
    }
    for (const auto& point : std::array<Point, 4>{{{-radius,-radius},{radius,-radius},{-radius,radius},{radius,radius}}}) {
        fill(x + point.x, y + point.y, early ? 2 : 1, early ? 2 : 1, rim);
    }
}

void drawCombatObjects(const StageCombat& combat, bool debug) {
    for (const auto& pickup : combat.hammer().pickups()) {
        if (!pickup.available) continue;
        drawHammerPickupArt(pickup.center);
        if (debug) {
            const auto box = pickup.hitbox();
            al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, al_map_rgb(129, 255, 206), 1);
        }
    }
    for (const auto& fireball : combat.fireballs()) {
        const auto feet = fireball.feet();
        drawFlameArt(feet, fireball.kind(), fireball.state(), fireball.direction(), fireball.age(), combat.hammer().active());
        if (debug && fireball.interactive()) {
            const auto box = fireball.hitbox();
            const auto color = al_map_rgb(255, 130, 160);
            al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, color, 1);
            al_draw_line(feet.x, feet.y, feet.x + 7 * fireball.direction(), feet.y, color, 1);
        }
    }
}

void drawCombatForeground(const StageCombat& combat, const Player& player, bool debug) {
    if (combat.hammer().active()) {
        const auto feet = player.feet();
        const double facing = player.facing() == Facing::Right ? 1.0 : -1.0;
        const bool raised = combat.hammer().pose() == HammerPose::Raised;
        drawHammerArt(combat.hammer().attackBox(feet, player.facing()),
                      {feet.x + facing * (raised ? 4 : 5), feet.y - (raised ? 14 : 8)}, debug);
    }
    for (const auto& flash : combat.flashes()) drawDestructionArt(flash);
}

void drawStageCombat(const StageCombat& combat, const Player& player, bool debug) {
    drawCombatObjects(combat, debug);
    drawCombatForeground(combat, player, debug);
}
