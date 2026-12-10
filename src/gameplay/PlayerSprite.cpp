#include "gameplay/PlayerSprite.hpp"
#include "gameplay/MotionFrames.hpp"

#include "gameplay/Hammer.hpp"
#include "gameplay/Player.hpp"
#include "PixelSprite.hpp"

namespace {
using Frame = sprite::Frame<16>;
using Half = sprite::Frame<8>;

// A shared head keeps the cap, nose and mustache registered between side poses.
constexpr Half sideHead{
    ".....rrrr.....", "....rRRRrr....", "....rrrrrrrrr.", "....iskss.....",
    "....issesk....", ".....sssssss..", ".....smmmmms..", "......ssss...."
};

constexpr Half idle{
    ".....uuou.....", "....uuouus....", "....suoous....", ".....oooor....",
    ".....oo.oo....", "....oo..oo....", "....ii..ii....", "...iii..iii..."
};

constexpr Half stride{
    ".....uuou.....", "...uusuouuss..", "...ssuoooo....", ".....oooor....",
    "....oo..ooo...", "...oo.....oo..", "...ii.....ii..", "..iii.....iii."
};

constexpr Half step{
    ".....uuou.....", "......ouus....", ".....suoo.....", ".....oooor....",
    ".....ooo......", ".....o.oo.....", ".....i.ii.....", "....iii.ii...."
};

constexpr Half jump{
    "....suuous....", "....suoous....", ".....ooor.....", "....oo.ooo....",
    "....ii.iii....", ".....i........", "..............", ".............."
};

constexpr Half leap{
    "...suuouuuss..", "...ssuoouuss..", ".....oooorr...", "....ooo..oo...",
    "...ii...ooo...", "...ii....ii...", "..............", ".............."
};

constexpr Half fall{
    "..ssuuuouss...", "...suuouuss...", ".....oooor....", ".....ooooo....",
    "....ooo.oo....", "....oo...oo...", "...ii....iii..", "...ii.....ii.."
};

constexpr Half raised{
    "....uuuu......", "....usouu.....", "....ssoo......", ".....oooor....",
    ".....oo.oo....", "....oo..oo....", "....ii..ii....", "...iii..iii..."
};

constexpr Half forward{
    ".....uuou.....", "....uuouuuuss.", "....sooouuuss.", ".....oooor....",
    ".....oo.oo....", "....oo..oo....", "....ii..ii....", "...iii..iii..."
};

constexpr Frame climb{
    ".........ss...", ".........ss...", ".....rrr.uu...", "....rRRr.uu...",
    "....rrrr.uu...", "..ssisss.uu...", "..ssuoouuuu...", "...uuooou.....",
    "....ooouo.....", "....ooooo.....", "....ooooo.....", "...ioo.oo.....",
    "...ii..oo.....", ".......oo.....", "......iii.....", "......ii......"
};

constexpr Frame stunned{
    ".....rrrr.....", "....rRRRrr....", "....rrrrrrrr..", "....ismss.....",
    "....issiee....", ".....ssssss...", ".....smms.....", "...s..ssss.s..",
    "...suuouuu.s..", "....uuoouuu...", ".....oooorr...", ".....ooooo....",
    ".....oo.oo....", "....ii..iii...", "...iii...ii...", ".........ii..."
};

constexpr Frame victory{
    "..ss.....ss...", "..ss.rrrrss...", "..uu.rRRruu...", "..uu.rrrrruu..",
    "...u.isss.uu..", "...uuiseesuu..", "....usssssu...", ".....smmms....",
    ".....uuouu....", "....uoouu.....", ".....oouu.....", ".....oooor....",
    ".....oo.oo....", "....oo..oo....", "....ii..ii....", "...iii..iii..."
};

constexpr Frame sidePose(const Half& body, Half head = sideHead) {
    Frame frame{};
    for (std::size_t row = 0; row < head.size(); ++row) {
        frame[row] = head[row];
        frame[row + head.size()] = body[row];
    }
    return frame;
}

constexpr Half raisedArm{
    ".....rrrr.ss..", "....rRRRr.ss..", "....rrrrrrru..", "....iskss..u..",
    "....issesk.u..", ".....ssssssu..", ".....smmmmmu..", "......ssssuu.."
};

constexpr Frame hammerStride(bool overhead, const Half& legs) {
    auto frame = sidePose(overhead ? raised : forward, overhead ? raisedArm : sideHead);
    for (std::size_t row = 4; row < legs.size(); ++row) frame[8 + row] = legs[row];
    return frame;
}

constexpr std::array frames{sidePose(idle), sidePose(step), sidePose(stride), sidePose(jump),
    sidePose(leap), sidePose(fall), climb, sidePose(raised, raisedArm), sidePose(forward), stunned, victory};
constexpr std::array raisedWalk{hammerStride(true, stride), hammerStride(true, idle),
                                hammerStride(true, step), hammerStride(true, idle)};
constexpr std::array forwardWalk{hammerStride(false, stride), hammerStride(false, idle),
                                 hammerStride(false, step), hammerStride(false, idle)};
constexpr sprite::Frame<8> collapsed{
    "............rr..", "...........rRRr.", "....oo....rrrRr.", ".iioooouuu.issr.",
    ".iioooooouuismm.", "..iiooouuussmms.", "...iioooooossss.", "....iioooooooo.."
};
static_assert(sprite::rectangular(collapsed, 16));

constexpr bool artworkValid() {
    for (const auto& frame : frames) {
        if (!sprite::rectangular(frame, 14)) return false;
    }
    return true;
}
static_assert(artworkValid());

ALLEGRO_COLOR ink(char symbol) {
    switch (symbol) {
    case 'r': return al_map_rgb(234, 48, 61);
    case 'R': return al_map_rgb(255, 89, 74);
    case 'u': return al_map_rgb(75, 111, 230);
    case 'o': return al_map_rgb(212, 43, 57);
    case 'i': return al_map_rgb(48, 48, 123);
    case 's': return al_map_rgb(255, 191, 132);
    case 'k': return al_map_rgb(172, 91, 57);
    case 'e': return al_map_rgb(255, 233, 180);
    default: return al_map_rgb(63, 34, 45);
    }
}
} // namespace

void drawMarioArt(MarioArt pose, Point feet, Facing facing, int quarterTurns) {
    if (pose == MarioArt::Down) {
        sprite::draw(collapsed, feet, ink, facing == Facing::Left);
        return;
    }
    sprite::draw(frames[static_cast<std::size_t>(pose)], feet, ink, facing == Facing::Left, quarterTurns);
}

void drawPlayer(const Player& player, bool celebrating, std::optional<Point> presentationFeet,
                std::optional<HammerPose> hammer) {
    const auto feet = presentationFeet.value_or(player.feet());
    auto facing = player.facing();
    auto pose = MarioArt::Idle;
    const auto frame = motion_frames::walk(player.animationTime()) % 4;
    int turns = 0;
    switch (player.state()) {
    case PlayerState::Walking: {
        constexpr std::array walk{MarioArt::Stride, MarioArt::Idle, MarioArt::Step, MarioArt::Idle};
        pose = walk[frame];
        break;
    }
    case PlayerState::Jumping: pose = player.velocity().x == 0.0 ? MarioArt::Jump : MarioArt::Leap; break;
    case PlayerState::Falling: pose = MarioArt::Fall; break;
    case PlayerState::Climbing:
        pose = MarioArt::Climb;
        facing = motion_frames::climb(player.animationTime()) % 2 ? Facing::Left : Facing::Right;
        break;
    case PlayerState::Idle: break;
    case PlayerState::Dying:
    case PlayerState::Dead: {
        const auto progress = player.deathProgress();
        pose = progress < 0.18 ? MarioArt::Stunned : progress >= 0.70 ? MarioArt::Down : MarioArt::Fall;
        if (pose == MarioArt::Fall) turns = (1 + static_cast<int>((progress - 0.18) * 14.0)) % 4;
        break;
    }
    }

    if (celebrating) {
        drawMarioArt(MarioArt::Victory, feet, facing);
    } else if (hammer && player.grounded()) {
        const bool overhead = *hammer == HammerPose::Raised;
        if (player.state() == PlayerState::Walking) {
            const auto& walk = overhead ? raisedWalk : forwardWalk;
            sprite::draw(walk[frame], feet, ink, facing == Facing::Left);
        } else {
            drawMarioArt(overhead ? MarioArt::Raised : MarioArt::Forward, feet, facing);
        }
    } else {
        drawMarioArt(pose, feet, facing, turns);
    }
}
