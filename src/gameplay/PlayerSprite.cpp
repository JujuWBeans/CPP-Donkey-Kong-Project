#include "gameplay/PlayerSprite.hpp"

#include "gameplay/Player.hpp"

#include <allegro5/allegro_primitives.h>

#include <array>
#include <cmath>
#include <string_view>

namespace {
constexpr int width = 14;
constexpr int height = 16;
using Frame = std::array<std::string_view, height>;

using HalfFrame = std::array<std::string_view, height / 2>;

// Original arcade-style mechanic. Side views share the same head and foot anchor.
constexpr HalfFrame sideHead{
    "....rrrr......", "...rrRRrr.....", "...rrrRarrr...", "....kkkkkkkk..",
    "....kssee.....", "....ksseess...", ".....sskkkk...", ".....ssss....."
};
constexpr HalfFrame idle{
    "....jbbjj.....", "...jjbgbjs....", "...jbbbbbss...", "....bbbbbb....",
    "....bbb.bb....", "....bb..bb....", "...kkk..kkk...", "...kkkk.kkkk.."
};
constexpr HalfFrame stride{
    "....jbbjj.....", "..jjjbgbjjss..", "..ssbbbbbb....", "....bbbbbb....",
    "...bbb..bbb...", "..bbb....bbb..", ".kkk......kk..", ".kkkk.....kkk."
};
constexpr HalfFrame step{
    "....jbbjj.....", "....jbgbj.....", "....jbbbbss...", "....bbbbb.....",
    ".....bbbb.....", ".....b.bb.....", "....kk.kkk....", "....kkk.kkk..."
};
constexpr HalfFrame jump{
    "....jbbjj.sss.", "...jjbgbjjjs..", "...ssbbbbbjj..", "....bbbbbbb...",
    "...bbb...bb...", "..kkkk...kkk..", "..............", ".............."
};
constexpr HalfFrame fall{
    "...sjbbjjs....", "..ssjbgbjjs...", "...jbbbbbjj...", "....bbbbbb....",
    "....bb..bb....", "...bb....bb...", "..kkk....kkk..", "..kkk....kkk.."
};
constexpr Frame climbReach{
    "..........ss..", ".....rrr..ss..", "....rrRRr.jj..", "....rrrrr.jj..",
    "....kkkkk.jj..", "..ssjbbjjjj...", "..ssjbgbj.....", "...jjbbbjj....",
    "....bgbgb.....", "....bbbbb.....", "....bbbbb.....", "...bbb.bb.....",
    "...kkk.bb.....", "...kk..bb.....", "......kkk.....", "......kkk....."
};

constexpr Frame sidePose(const HalfFrame& body) {
    Frame frame{};
    for (std::size_t row = 0; row < sideHead.size(); ++row) {
        frame[row] = sideHead[row];
        frame[row + sideHead.size()] = body[row];
    }
    return frame;
}

constexpr auto standingPose = sidePose(idle);
constexpr auto stridePose = sidePose(stride);
constexpr auto stepPose = sidePose(step);
constexpr auto jumpPose = sidePose(jump);
constexpr auto fallPose = sidePose(fall);
constexpr Frame victoryPose{
    "ss..rrrr...ss.", "ss.rrRRrr..ss.", "jj.rrrRarrrjj.", "jj..kkkkkkkkj.",
    "jj..kssees.jj.", "jj..ksseessjj.", ".jj..sskkkkj..", "..jj.ssssjj...",
    "...jjbbjj.....", "....jbgbj.....", "....jbbbj.....", "....bbbbbb....",
    "....bbb.bb....", "....bb..bb....", "...kkk..kkk...", "...kkkk.kkkk.."
};

constexpr bool hasCorrectWidth(const Frame& frame) {
    for (const auto row : frame) {
        if (row.size() != width) {
            return false;
        }
    }
    return true;
}
static_assert(hasCorrectWidth(standingPose) && hasCorrectWidth(stridePose) &&
              hasCorrectWidth(stepPose) && hasCorrectWidth(jumpPose) &&
              hasCorrectWidth(fallPose) && hasCorrectWidth(climbReach) && hasCorrectWidth(victoryPose));

ALLEGRO_COLOR pixelColor(char symbol) {
    switch (symbol) {
    case 'r': return al_map_rgb(220, 51, 72);    // crimson cap
    case 'R': return al_map_rgb(255, 94, 101);   // cap highlight
    case 'a': return al_map_rgb(255, 224, 142);  // small cap lamp
    case 'j': return al_map_rgb(173, 49, 71);    // shirt
    case 's': return al_map_rgb(255, 185, 135);  // skin
    case 'e': return al_map_rgb(54, 38, 68);     // eye and facial shadow
    case 'b': return al_map_rgb(69, 108, 226);   // blue bib and legs
    case 'g': return al_map_rgb(160, 196, 255);  // bib hardware
    default: return al_map_rgb(47, 32, 60);      // brim, mustache and boots
    }
}
}  // namespace

void drawPlayer(const Player& player, bool celebrating, std::optional<Point> presentationFeet) {
    const Frame* frame = &standingPose;
    bool flip = player.facing() == Facing::Left;
    int quarterTurns = 0;
    switch (player.state()) {
    case PlayerState::Walking: {
        constexpr std::array<const Frame*, 4> walk{&stridePose, &standingPose, &stepPose, &standingPose};
        frame = walk[static_cast<int>(player.animationTime() * 10.0) % walk.size()];
        break;
    }
    case PlayerState::Jumping:
        frame = &jumpPose;
        break;
    case PlayerState::Falling:
        frame = &fallPose;
        break;
    case PlayerState::Climbing:
        frame = &climbReach;
        flip = static_cast<int>(player.animationTime() * 7.0) % 2 == 1;
        break;
    case PlayerState::Idle:
        break;
    case PlayerState::Dying:
    case PlayerState::Dead:
        frame = &fallPose;
        quarterTurns = player.deathProgress() >= 0.68 ? 1 :
            static_cast<int>(player.deathProgress() * 16.0) % 4;
        break;
    }

    if (celebrating) {
        frame = &victoryPose;
        quarterTurns = 0;
    }
    const bool sideways = quarterTurns % 2 != 0;
    const auto feet = presentationFeet.value_or(player.feet());
    const float left = std::round(feet.x) - (sideways ? height : width) / 2.0f;
    const float top = std::round(feet.y) - (sideways ? width : height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            const char pixel = (*frame)[row][flip ? width - 1 - column : column];
            if (pixel != '.') {
                const int x = quarterTurns == 1 ? height - 1 - row : quarterTurns == 2 ?
                              width - 1 - column : quarterTurns == 3 ? row : column;
                const int y = quarterTurns == 1 ? column : quarterTurns == 2 ?
                              height - 1 - row : quarterTurns == 3 ? width - 1 - column : row;
                al_draw_filled_rectangle(left + x, top + y, left + x + 1, top + y + 1, pixelColor(pixel));
            }
        }
    }
}
