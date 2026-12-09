#include "gameplay/HazardSprites.hpp"
#include "gameplay/ConveyorSprites.hpp"

#include <allegro5/allegro_primitives.h>

#include <array>
#include <cmath>
#include <string_view>

namespace {
constexpr int gorillaWidth = 34;
constexpr int gorillaHeight = 28;
using GorillaFrame = std::array<std::string_view, gorillaHeight>;

// Original gantry keeper. Pose changes keep the same ground anchor.
constexpr GorillaFrame idle{
    "..................................", ".............ooooooo..............",
    "...........oofffffffo.............", "..........oofffffffffo............",
    "..........ooffttttttffo...........", "..........offteettteefo...........",
    "..........oftteittteitt...........", ".........ooftttttoootttt..........",
    "........oooottttttttttt...........", ".......ooaaoottttoooooto..........",
    "....oooofaaafffttttttfaooo........", "...oooooffaatttttttttaaaoooo......",
    "...oooofffaaattttttttaafooooo.....", "...oooofffaaatttttttaaafooooo.....",
    "...ooooffftaattttttaaaffooooo.....", "..oooooofftaaatttttaatfoooooo.....",
    "..oooooofffaaattttaaaffooooooo....", "..ooooooofffaaaaggaaffoooooooo....",
    "..ooooooooffaaaaggaffooooooooo....", "..oooooooooffaaaaaafoooooooooo....",
    "...ooooooooooooooooooooooooooo....", "...ottttoooffoooofffffooottto.....",
    "....ttttoofffooooofffffoottt......", ".....oooooffoo..oofffffoooo.......",
    ".....oofffffoo..ooffffffo.........", ".....oofffffo...oooffffoo.........",
    ".....otttttto....otttttt..........", "......ooooooo....oooooo..........."
};

constexpr GorillaFrame idleVariation{
    ".............ooooooo..............", "...........oofffffffo.............",
    "..........oofffffffffo............", "..........ooffttttttffo...........",
    "..........offteettteefo...........", "..........oftteittteitt...........",
    "..........oftttttoootttt..........", ".........ooottttttttttt...........",
    "........ooooottttooooot...........", ".......ooaaffffffttttfoo..........",
    "....oooofaaafffttttfffaoooo.......", "...oooooffaatttttttttaaaoooo......",
    "...oooofffaaattttttttaafoooo......", "...oooofffaaatttttttaaafooooo.....",
    "...ooooffftaattttttaaaffooooo.....", "...ooooofftttttttttttttooooooo....",
    "...oooooffftttttttattttooooooo....", "....ooooofffaaaaggaaffooooooo.....",
    ".....oooooffaaaaggaffooooooo......", "......oooooffaaaaaafoooo.oo.......",
    "......oofooooooooooooooo..........", "......offffffooooffffffoo.........",
    "......offffffooooofffffoo.........", ".....oofffffoo..oofffffoo.........",
    ".....oofffffoo..ooffffffo.........", ".....oofffffo...oooffffoo.........",
    ".....otttttto....otttttt..........", "......ooooooo....oooooo..........."
};

constexpr GorillaFrame preparing{
    "..................................", ".oooo........ooooooo..............",
    ".oootttt...oofffffffo.............", "ooootttt..oofffffffffo............",
    "ooootttt..ooffttttttffo...........", "oooooo....offteettteefo...........",
    ".oooooo...oftteittteitt...........", ".ooooooo.ooftttttoootttt..........",
    "..oooooooooottttttttttt...........", "..oooooooaaoottttoooooto..........",
    "...ooooofaaafffttttttfaoo.........", "...oooooffaatttttttttaaaooo.......",
    "....ooofffaaattttttttaafooooo.....", ".....oofffaaatttttttaaafooooo.....",
    "......offftaattttttaaaffooooo.....", ".......offtaaatttttaatfoooooo.....",
    ".......offfaaattttaaaffooooooo....", ".......oofffaaaaggaaffoooooooo....",
    ".......oooffaaaaggaffooooooooo....", "......oooooffaaaaaafoooooooooo....",
    "......oofoooooooooooooooooooo.....", "......offffffoooofffffooottto.....",
    "......offffffooooofffffoottto.....", ".....oofffffoo..oofffffooooo......",
    ".....oofffffoo..ooffffffo.........", ".....oofffffo...oooffffoo.........",
    ".....otttttto....otttttt..........", "......ooooooo....oooooo..........."
};

constexpr GorillaFrame holding{
    "..................................", ".............ooooooo..............",
    "...........oofffffffo.............", "..........oofffffffffo............",
    "..........ooffttttttffo...........", "..........offteettteefo...........",
    "..........oftteittteitt...........", ".........ooftttttoootttt..........",
    "........oooottttttttttt...........", ".......ooaaoottttoooooto..........",
    ".....ooofaaafffttttttfaooo........", "....ooooffaatttttttttaaaoooo......",
    "...oooofffaaattttttttaattttto.....", "...oooofffaaatttttttaaattttto.....",
    "...ooooffftaattttttaaaftttttoo....", "....oooofftaaatttttaatfoottttto...",
    "....oooofffaaattttaaaffoottttto...", ".......oofffaaaaggaaffoooooooo....",
    ".......oooffaaaaggaffooo...oo.....", "......oooooffaaaaaafoooo..........",
    "......oofooooooooooooooo..........", "......offffffooooffffffoo.........",
    "......offffffooooofffffoo.........", ".....oofffffoo..oofffffoo.........",
    ".....oofffffoo..ooffffffo.........", ".....oofffffo...oooffffoo.........",
    ".....otttttto....otttttt..........", "......ooooooo....oooooo..........."
};

constexpr GorillaFrame releasing{
    "..................................", "...............ooooooo............",
    ".............oofffffffo...........", "............oofffffffffo..........",
    "............ooffttttttffo.........", "............offteettteefo.........",
    "............oftteittteitt.........", ".........ooooftttttoootttt........",
    "........ooofoottttttttttt.........", ".......ooaaffoottttooooot.........",
    "....oooofaaafffttttttttoo.........", "...oooooffaatttttttttaaao.........",
    "...oooofffaaattttttttaafooo.......", "...oooofffaaatttttttaaafoooooo....",
    "...ooooffftaattttttaaaffooooooo...", "...ooooofftaaatttttaatfooooooooo..",
    "...ooooofffaaattttaaaffoooooooooo.", "...oooooofffaaaaggaaffoooooooottt.",
    "...oooooooffaaaaggaffooooooooottt.", "....oooooooffaaaaaafoooo..oooottt.",
    "....oooooooooooooooooooo...oooooo.", "....ttttoooffooooffffffoo...ooo...",
    "....ttttoofffooooofffffoo.........", ".....oooffffoo..oofffffoo.........",
    ".....oofffffoo..ooffffffo.........", ".....oofffffo...oooffffoo.........",
    ".....otttttto....otttttt..........", "......ooooooo....oooooo..........."
};

constexpr GorillaFrame recovering{
    "..................................", "..................................",
    "..................................", ".............ooooooo..............",
    "...........oofffffffo.............", "..........oofffffffffo............",
    "..........ooffttttttffo...........", ".........ooffteettteefo...........",
    "........oooftteittteitt...........", ".......ooaoftttttoootttt..........",
    ".......ofaootttttttttttoo.........", ".....oooffaoottttoooootaoo........",
    "....ooofffaaattttttttaafoooo......", "....ooofffaaatttttttaaafoooo......",
    "...ooooffftaattttttaaaffoooo......", "...ooooofftaaatttttaatfooooo......",
    "...ooooofffaaattttaaaffoooooo.....", "..ooooooofffaaaaggaaffooooooo.....",
    "..ooooooooffaaaaggaffoooooooo.....", "..oooooooooffaaaaaafoooooooo......",
    "...oooooooooooooooooooooooo.......", "...ottttoooffooooffoooooottt......",
    "...ottttoooffooooofoooooottt......", "....ooooooffoo..oofoooooo.........",
    ".....oooooffoo..ooffffffo.........", ".....oofffffo...oooffffoo.........",
    ".....otttttto....otttttt..........", "......ooooooo....oooooo..........."
};

ALLEGRO_COLOR pixelColor(char pixel, bool blue) {
    switch (pixel) {
    case 'o': return al_map_rgb(56, 34, 31);
    case 'f': return al_map_rgb(126, 76, 55);
    case 't': return al_map_rgb(223, 164, 109);
    case 'e': return al_map_rgb(77, 47, 42);
    case 'i': return al_map_rgb(255, 242, 192);
    case 'a': return al_map_rgb(72, 167, 151);
    case 'g': return al_map_rgb(254, 198, 86);
    case 'w': return blue ? al_map_rgb(46, 103, 220) : al_map_rgb(175, 93, 45);
    case 'l': return blue ? al_map_rgb(111, 216, 249) : al_map_rgb(244, 169, 80);
    case 'm': return al_map_rgb(139, 168, 185);
    default: return al_map_rgb(52, 67, 83);
    }
}

template <std::size_t Rows>
void drawPixels(const std::array<std::string_view, Rows>& frame, Point feet, bool flip,
                bool blue = false, bool inverted = false) {
    const int width = static_cast<int>(frame.front().size());
    const float left = std::round(feet.x) - width / 2.0f;
    const float top = std::round(feet.y) - Rows;
    for (std::size_t row = 0; row < Rows; ++row) {
        for (int x = 0; x < width; ++x) {
            const char pixel = frame[inverted ? Rows - 1 - row : row][flip ? width - 1 - x : x];
            if (pixel != '.') {
                al_draw_filled_rectangle(left + x, top + row, left + x + 1, top + row + 1,
                                         pixelColor(pixel, blue));
            }
        }
    }
}

using BarrelFrame = std::array<std::string_view, 8>;
constexpr std::array<BarrelFrame, 4> rollFrames{{
    {"..oooooo..", ".omlwllmo.", "omwllwllmo", "ommwllwmmo",
     "ommmwlwllo", "omwlwllwmo", ".omlwllmo.", "..oooooo.."},
    {"..oooooo..", ".omwlllmo.", "omwwllmmmo", "omwlmmmwmo",
     "ommmwlwlmo", "ommwlwllmo", ".omlllwmo.", "..oooooo.."},
    {"..oooooo..", ".omlwllmo.", "omwwllwlmo", "omlwmmmwmo",
     "omllwllmmo", "omwllwlwmo", ".omlllwmo.", "..oooooo.."},
    {"..oooooo..", ".omlwlwmo.", "ommmwlwlmo", "omwlwllwmo",
     "omllwllmmo", "omlwmmmwmo", ".omwlwlmo.", "..oooooo.."}
}};
constexpr BarrelFrame upright{
    "...oooo...", "..ommmmo..", ".omwwwwmo.", ".olwllwwo.",
    ".olwllwwo.", ".omwwwwmo.", "..ommmmo..", "...oooo..."
};
}  // namespace

void drawThrower(const ThrowerPlacement& placement, ThrowerPose pose, BarrelColor heldColor) {
    const GorillaFrame* frame = &idle;
    switch (pose) {
    case ThrowerPose::Idle: break;
    case ThrowerPose::IdleVariation: frame = &idleVariation; break;
    case ThrowerPose::Preparing: frame = &preparing; break;
    case ThrowerPose::Holding: frame = &holding; break;
    case ThrowerPose::Releasing: frame = &releasing; break;
    case ThrowerPose::Recovering: frame = &recovering; break;
    }
    drawPixels(*frame, placement.feet, placement.direction < 0);
    if (pose == ThrowerPose::Holding) {
        const Point held{placement.releaseContact.x - placement.direction * 8.0,
                         placement.releaseContact.y - 8.0};
        drawPixels(upright, held, false, heldColor == BarrelColor::Blue);
    }
}

void drawStageKong(const StageKong& kong, std::optional<Point> sequenceFeet) {
    const auto& frame = sequenceFeet ? idleVariation : !kong.beating ? idle :
                        kong.alternateFist ? idleVariation : preparing;
    drawPixels(frame, sequenceFeet.value_or(kong.feet), kong.direction < 0);
}

void drawConveyorKong(const ConveyorKong& kong, std::optional<Point> sequenceFeet) {
    drawStageKong(kong, sequenceFeet);
}

void drawDefeatKong(const StageKong& kong, Point feet, bool onGround) {
    drawPixels(onGround ? recovering : preparing, feet, kong.direction < 0, false, true);
    if (onGround) {
        const auto color = al_map_rgb(253, 217, 123);
        const float x = std::round(feet.x);
        const float y = std::round(feet.y) - gorillaHeight - 5;
        al_draw_filled_rectangle(x - 5, y + 2, x - 2, y + 3, color);
        al_draw_filled_rectangle(x - 4, y + 1, x - 3, y + 4, color);
        al_draw_filled_rectangle(x + 4, y - 1, x + 7, y, color);
        al_draw_filled_rectangle(x + 5, y - 2, x + 6, y + 1, color);
    }
}

void drawBarrel(const Barrel& barrel) {
    const int count = static_cast<int>(rollFrames.size());
    const double cycle = std::fmod(barrel.rotation() / 3.0, count);
    const int frame = (static_cast<int>(std::floor(cycle)) + count) % count;
    const auto& sprite = barrel.state() == BarrelState::DescendingLadder ? upright : rollFrames[frame];
    drawPixels(sprite, barrel.contact(), false, barrel.color() == BarrelColor::Blue);
}

void drawBarrelDebug(const Barrel& barrel) {
    const auto color = barrel.state() == BarrelState::DescendingLadder ? al_map_rgb(112, 224, 229) :
                       (barrel.state() == BarrelState::Falling || barrel.state() == BarrelState::Thrown)
                           ? al_map_rgb(255, 131, 102) : al_map_rgb(255, 200, 91);
    const auto box = barrel.hitbox();
    const auto foot = barrel.contact();
    al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, color, 1);
    al_draw_filled_rectangle(foot.x - 1, foot.y, foot.x + 1, foot.y + 2, color);
    al_draw_line(foot.x, foot.y - 4, foot.x + 7 * barrel.direction(), foot.y - 4, color, 1);
}
