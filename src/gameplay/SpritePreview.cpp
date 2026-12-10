#include "gameplay/SpritePreview.hpp"

#include "gameplay/CombatSprites.hpp"
#include "gameplay/ConveyorSprites.hpp"
#include "gameplay/ElevatorSprites.hpp"
#include "gameplay/HazardSprites.hpp"
#include "gameplay/ObjectiveSprites.hpp"
#include "gameplay/PlayerSprite.hpp"
#include "gameplay/RivetLab.hpp"

#include <allegro5/allegro_primitives.h>

#include <array>
#include <cmath>
#include <string_view>

namespace {
constexpr std::array<std::string_view, 26> glyphs{
    "010101111101101", "110101110101110", "011100100100011", "110101101101110",
    "111100110100111", "111100110100100", "011100101101011", "101101111101101",
    "111010010010111", "001001001101010", "101101110101101", "100100100100111",
    "101111111101101", "101111111111101", "010101101101010", "110101110100100",
    "010101101011001", "110101110101101", "011100010001110", "111010010010010",
    "101101101101111", "101101101101010", "101101111111101", "101101010101101",
    "101101010010010", "111001010100111"
};

void label(std::string_view name, int x, int y, ALLEGRO_COLOR color) {
    for (const auto letter : name) {
        if (letter >= 'A' && letter <= 'Z') {
            const auto bits = glyphs[letter - 'A'];
            for (int pixel = 0; pixel < 15; ++pixel) {
                if (bits[pixel] == '1') {
                    const int px = x + pixel % 3;
                    const int py = y + pixel / 3;
                    al_draw_filled_rectangle(px, py, px + 1, py + 1, color);
                }
            }
        }
        x += 4;
    }
}

void marker(Point p, bool show, ALLEGRO_COLOR color) {
    if (show) al_draw_line(p.x - 6, p.y + 1, p.x + 6, p.y + 1, color, 1);
}
} // namespace

void drawSpritePreview(double time, bool guides, bool left) {
    const auto pale = al_map_rgb(248, 226, 184);
    const auto muted = al_map_rgb(117, 147, 193);
    const auto guide = al_map_rgb(108, 212, 190);
    label("SPRITE PREVIEW", 12, 10, pale);
    label("P PAUSE   F FACE   ESC EXIT", 105, 10, muted);
    label("MARIO", 12, 26, muted);
    constexpr std::array poses{MarioArt::Idle, MarioArt::Stride, MarioArt::Leap, MarioArt::Fall,
                                MarioArt::Climb, MarioArt::Raised, MarioArt::Forward, MarioArt::Victory};
    for (std::size_t i = 0; i < poses.size(); ++i) {
        const Point p{18.0 + i * 26, 58};
        const auto face = left ? Facing::Left : Facing::Right;
        drawMarioArt(poses[i], p, face);
        marker(p, guides, guide);
        if (i == 5 || i == 6) {
            const auto pose = i == 5 ? HammerPose::Raised : HammerPose::Forward;
            drawHammerArt(Hammer::attackBox(p, face, pose), {p.x + (i == 5 ? 4 : 5), p.y - (i == 5 ? 14 : 8)}, guides);
        }
    }

    label("KONG", 12, 71, muted);
    const bool alternate = static_cast<int>(time * 5) % 2 == 1;
    drawStageKong({{25, 108}});
    drawStageKong({{64, 108}, 1, true, alternate});
    drawThrower({{104, 108}, {123, 108}, 1}, ThrowerPose::Holding, BarrelColor::Wood);
    drawStageKong({{146, 108}}, Point{146, 108}, time);
    drawDefeatKong({{189, 108}}, {189, 108}, true);
    for (const auto x : {25, 64, 104, 146, 189}) marker({double(x), 108}, guides, guide);

    label("PAULINE", 12, 121, muted);
    drawPaulineArt(RescuePose::Idle, {20, 151});
    drawPaulineArt(RescuePose::Help, {62, 151}, alternate);
    drawPaulineArt(RescuePose::Carried, {100, 151});
    drawPaulineArt(RescuePose::Rescued, {136, 151});
    drawMarioArt(MarioArt::Stunned, {165, 151}, Facing::Right);
    drawMarioArt(MarioArt::Down, {194, 151}, Facing::Right);
    for (const auto x : {20, 62, 100, 136, 165, 194}) marker({double(x), 151}, guides, guide);

    label("HAZARDS", 12, 166, muted);
    drawBarrelArt({20, 190}, BarrelColor::Wood, BarrelState::Rolling, time * 42);
    drawBarrelArt({47, 190}, BarrelColor::Blue, BarrelState::Rolling, time * 42);
    drawBarrelArt({74, 190}, BarrelColor::Wood, BarrelState::DescendingLadder);
    drawBarrelArt({101, 190}, BarrelColor::Wood, BarrelState::Thrown, time * 32);
    drawFlameArt({128, 190}, FlameKind::Fireball, FireballState::Walking, 1, time, false);
    drawFlameArt({155, 190}, FlameKind::Firefox, FireballState::ClimbingUp, -1, time, false);
    drawFlameArt({184, 190}, FlameKind::Firefox, FireballState::Walking, 1, time, true);
    drawDestructionArt({{209, 190}, alternate ? 0.10 : 0.20, HazardKind::Firefox});

    label("PICKUPS AND DEVICES", 12, 207, muted);
    drawCollectibleArt(CollectibleKind::Purse, {20, 238});
    drawCollectibleArt(CollectibleKind::Hat, {47, 238});
    drawCollectibleArt(CollectibleKind::Parasol, {74, 238});
    drawHammerPickupArt({101, 238});
    OilDrum lit;
    lit.setLit(true);
    lit.advance(alternate ? 0.16 : 0.04);
    drawOilDrum({117, 225, 12, 16}, OilDrum{});
    drawOilDrum({136, 225, 12, 16}, lit);
    drawCementTub({0, 0, 0, {169, 238}}, guides);
    const double phase = std::fmod(time * 2.5, 1.0);
    drawSpring({0, 0, {200, 241 - 34 * phase * (1 - phase)}, 0, phase}, guides);
    label("LIFT", 12, 248, muted);
    drawLiftDeck(32, 54, 248, 5);
    label("RIVET", 67, 248, muted);
    drawRivetHardware(94, 103, 248);
}
