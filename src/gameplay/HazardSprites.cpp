#include "gameplay/HazardSprites.hpp"
#include "gameplay/MotionFrames.hpp"
#include "gameplay/ConveyorSprites.hpp"
#include "PixelSprite.hpp"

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
    case 'o': return al_map_rgb(105, 42, 37);
    case 'f': return al_map_rgb(185, 74, 47);
    case 't': return al_map_rgb(255, 183, 122);
    case 'e': return al_map_rgb(75, 37, 42);
    case 'i': return al_map_rgb(255, 240, 197);
    case 'a': return al_map_rgb(219, 114, 68);
    case 'g': return al_map_rgb(252, 163, 89);
    case 'w': return blue ? al_map_rgb(58, 112, 233) : al_map_rgb(206, 113, 54);
    case 'l': return blue ? al_map_rgb(107, 223, 250) : al_map_rgb(255, 187, 93);
    case 'm': return blue ? al_map_rgb(203, 243, 250) : al_map_rgb(108, 124, 166);
    default: return al_map_rgb(52, 67, 83);
    }
}

template <std::size_t Rows>
void drawPixels(const std::array<std::string_view, Rows>& frame, Point feet, bool flip,
                bool blue = false, bool inverted = false) {
    sprite::draw(frame, feet, [blue](char pixel) { return pixelColor(pixel, blue); }, flip, inverted ? 2 : 0);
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
    "..oommoo..", ".ommmmmmo.", ".olwwlwwo.", ".olwwlwwo.",
    ".olwwlwwo.", ".olwwlwwo.", ".ommmmmmo.", "..oommoo.."
};
constexpr BarrelFrame wild{
    "...ommm...", "..omllmo..", ".omlwlwo..", ".olwwlwo..",
    "..olwlwmo.", "..omlwmo..", "...mmmo...", "....oo...."
};
constexpr sprite::Frame<16> defeated{
    "...........ooo....................", ".......ooooffffooo................",
    "....oooofffffffffooo..............", "...ooffffffaaaaaffffoooo..........",
    "..oofffffaaaaaaaafffffoooo........", "..offfffaaatttttaaaffffffffoo.....",
    ".ooffffftttteettffaaafffffffoo....", ".offffftttteeettttfffffffffffoo...",
    ".offfftteeetttttttfffffffffffooo..", ".offfttttttttttttooooooffffffooto.",
    ".otttttttootttooooffffooooffoottto", ".ottttttooooooooffffffffoooottttto",
    "..ottttooooooooffffffffoooottttto.", "...oooooooooooooooooooooooooooo...",
    ".....oooooooooooo...oooooooooo....", "..........oooooo.....ooooooo......"
};

// Rear pose with opposing hands and feet. The mirrored step keeps the same origin.
constexpr sprite::Frame<24> climbing{
    "...tttt.................",
    "..otttto................",
    "..otttto....oooooo......",
    "..offfoo..ooffffffoo....",
    "..offfoo..offafffffo....",
    "...offfo.ooffaaffffo....",
    "...offfoooffafffffo.....",
    "...ooffffaafffffo.......",
    "....offffaffffooffo.....",
    "....oooffaffffofffoo....",
    ".....ooffaffffoffffoo...",
    "......offaffaaooffffo...",
    "......offafffffooftto...",
    "......ooffafffooottto...",
    ".......ooffffffooott....",
    ".......ooffffffoo.......",
    ".......oooffffffo.......",
    ".......offoooffo........",
    "......offoo.ooffo.......",
    ".....offoo...offfo......",
    ".....otto....offfo......",
    ".....ooo.....offfo......",
    ".............ottto......",
    ".............ooooo......"
};
static_assert(sprite::rectangular(climbing, 24));

constexpr bool artValid() {
    return sprite::rectangular(idle, gorillaWidth) && sprite::rectangular(idleVariation, gorillaWidth) &&
           sprite::rectangular(preparing, gorillaWidth) && sprite::rectangular(holding, gorillaWidth) &&
           sprite::rectangular(releasing, gorillaWidth) && sprite::rectangular(recovering, gorillaWidth) &&
           sprite::rectangular(defeated, gorillaWidth) && sprite::rectangular(upright, 10) && sprite::rectangular(wild, 10);
}
static_assert(artValid());
}  // namespace

void drawThrower(const ThrowerPlacement& placement, ThrowerPose pose, BarrelColor heldColor, double remaining) {
    const GorillaFrame* frame = &idle;
    switch (pose) {
    case ThrowerPose::Idle: break;
    case ThrowerPose::IdleVariation: frame = &idleVariation; break;
    case ThrowerPose::Preparing: frame = remaining > 0.20 ? &preparing : &holding; break;
    case ThrowerPose::Holding: frame = &holding; break;
    case ThrowerPose::Releasing: frame = &releasing; break;
    case ThrowerPose::Recovering: frame = &recovering; break;
    }
    drawPixels(*frame, placement.feet, placement.direction < 0);
    if (pose == ThrowerPose::Holding) {
        const Point held{placement.feet.x + (placement.direction < 0 ? -12.0 : 12.0), placement.feet.y - 7.0};
        drawPixels(upright, held, false, heldColor == BarrelColor::Blue);
    }
}

void drawStageKong(const StageKong& kong, std::optional<Point> sequenceFeet, double sequenceTime) {
    const auto& frame = sequenceFeet ? (motion_frames::kongTravel(sequenceTime) % 2 ? preparing : idleVariation) : !kong.beating ? idle :
                        kong.alternateFist ? idleVariation : preparing;
    drawPixels(frame, sequenceFeet.value_or(kong.feet), kong.direction < 0);
}

void drawConveyorKong(const ConveyorKong& kong, std::optional<Point> sequenceFeet) {
    drawStageKong(kong, sequenceFeet);
}

void drawClimbingKong(Point feet, bool alternate) {
    sprite::draw(climbing, feet, [](char pixel) { return pixelColor(pixel, false); }, alternate);
}

void drawDefeatKong(const StageKong& kong, Point feet, bool onGround) {
    if (onGround) drawPixels(defeated, feet, kong.direction < 0);
    else drawPixels(preparing, feet, kong.direction < 0, false, true);
    if (onGround) {
        const auto color = al_map_rgb(253, 217, 123);
        const float x = std::round(feet.x);
        const float y = std::round(feet.y) - 20;
        al_draw_filled_rectangle(x - 5, y + 2, x - 2, y + 3, color);
        al_draw_filled_rectangle(x - 4, y + 1, x - 3, y + 4, color);
        al_draw_filled_rectangle(x + 4, y - 1, x + 7, y, color);
        al_draw_filled_rectangle(x + 5, y - 2, x + 6, y + 1, color);
    }
}

void drawBarrelArt(Point feet, BarrelColor color, BarrelState state, double rotation) {
    const int count = static_cast<int>(rollFrames.size());
    const double cycle = std::fmod(rotation / 3.0, count);
    const int frame = (static_cast<int>(std::floor(cycle)) + count) % count;
    const auto& art = state == BarrelState::DescendingLadder ? upright : state == BarrelState::Thrown ? wild : rollFrames[frame];
    drawPixels(art, feet, state == BarrelState::Thrown && frame % 2 == 1, color == BarrelColor::Blue);
}

void drawBarrel(const Barrel& barrel) {
    drawBarrelArt(barrel.contact(), barrel.color(), barrel.state(), barrel.rotation());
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
