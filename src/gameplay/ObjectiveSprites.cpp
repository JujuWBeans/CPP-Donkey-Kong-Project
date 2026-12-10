#include "gameplay/ObjectiveSprites.hpp"

#include "PixelSprite.hpp"

#include <algorithm>

namespace {
constexpr sprite::Frame<16> idle{
    "....hhhh....", "...hHHHhh...", "..hHHhhhs...", "..hhhshses..", ".hhhhhssss..", ".hhh..sss...", "..h..ppc....", "....ppppcs..", "....ppppss..", "....ppppp...", "...pppppp...", "...pPPpppp..", "..cPPPPPPc..", ".....s.s....", "....dd.dd...", "....ddd.dd.."
};

constexpr sprite::Frame<16> help{
    "....hhhh..ss", "...hHHHhh.ss", "..hHHhhhs.pp", "..hhhshsespp", ".hhhhhsssspp", ".hhh..ssspp.", "..h..ppcpp..", "....ppppp...", "....pppp....", "....ppppp...", "...pppppp...", "...pPPpppp..", "..cPPPPPPc..", ".....s.s....", "....dd.dd...", "....ddd.dd.."
};

constexpr sprite::Frame<16> rescued{
    "....hhhh....", "...hHHhh....", "...hshhhs...", "..hhseses...", "..hhsssss...", ".hhh.ssss...", ".h...ppc..s.", "...spppc.ss.", "...spppppp..", "....ppppp...", "...pppppp...", "...PPpppPP..", "..cPPPPPPc..", "....ss.s....", "....dd.dd...", "....ddd.dd.."
};

constexpr sprite::Frame<16> carried{
    "...hhhh.....", "..hhHHhh....", "..hhhhhhs...", "..hshsses...", "..hssssss...", "..hhsss.....", "...cppcss...", "...cpppss...", "...cpppc....", "...ppppp....", "..ppppppp...", "..pPPPPPPc..", "...PPPc.....", "...s.s......", "..dd.dd.....", "..dd..dd...."
};

constexpr sprite::Frame<8> purse{
    "..kkkk..", ".kc..ck.", ".pPPPPp.", ".pppppp.", ".ppgtpp.", ".pppppp.", "..pppp..", "........"
};

constexpr sprite::Frame<8> parasol{
    "...cc...", "..tPtP..", ".tPtPtP.", "tPtPtPtP", "...dd...", "...d....", "...d.d..", "...ddd.."
};

constexpr sprite::Frame<8> hat{
    "........", "...cc...", "..tttt..", "..tdtt..", ".dddddd.", "cccccccc", ".tttttt.", "........"
};

constexpr sprite::Frame<8> heart{
    ".PP..PP.", "PPpPPpPP", "PPPPPPPP", ".PPPPPP.", "..PPPP..", "...PP...", "........", "........"
};

constexpr sprite::Frame<5> call{
    "c.c.ccc.c...ccc", "c.c.c...c...c.c", "ccc.cc..c...ccc", "c.c.c...c...c..", "c.c.ccc.ccc.c.."
};

static_assert(sprite::rectangular(idle, 12) && sprite::rectangular(help, 12) &&
              sprite::rectangular(rescued, 12) && sprite::rectangular(carried, 12) &&
              sprite::rectangular(purse, 8) && sprite::rectangular(parasol, 8) &&
              sprite::rectangular(hat, 8) && sprite::rectangular(heart, 8) && sprite::rectangular(call, 15));

ALLEGRO_COLOR ink(char symbol) {
    switch (symbol) {
    case 'h': return al_map_rgb(166, 77, 48);
    case 'H': return al_map_rgb(245, 148, 68);
    case 's': return al_map_rgb(255, 197, 147);
    case 'e': return al_map_rgb(57, 37, 57);
    case 'c': return al_map_rgb(255, 226, 180);
    case 't': return al_map_rgb(124, 188, 241);
    case 'p': return al_map_rgb(213, 63, 126);
    case 'P': return al_map_rgb(251, 130, 175);
    case 'g': return al_map_rgb(252, 192, 84);
    case 'd': return al_map_rgb(76, 62, 142);
    default: return al_map_rgb(85, 43, 68);
    }
}
} // namespace

void drawPaulineArt(RescuePose pose, Point feet, bool alternateHelp) {
    switch (pose) {
    case RescuePose::Idle: sprite::draw(idle, feet, ink); break;
    case RescuePose::Help:
        sprite::draw(help, feet, ink);
        if (alternateHelp) {
            const float x = std::round(feet.x) + 9;
            const float y = std::round(feet.y) - 18;
            al_draw_filled_rectangle(x - 1, y, x + 2, y + 1, ink('g'));
            al_draw_filled_rectangle(x, y - 1, x + 1, y + 2, ink('g'));
        } else {
            sprite::draw(call, {feet.x + 1, feet.y - 18}, ink);
        }
        break;
    case RescuePose::Rescued: sprite::draw(rescued, feet, ink); break;
    case RescuePose::Carried: sprite::draw(carried, feet, ink); break;
    }
}

void drawCollectibleArt(CollectibleKind kind, Point center) {
    const auto& frame = kind == CollectibleKind::Purse ? purse : kind == CollectibleKind::Parasol ? parasol : hat;
    sprite::draw(frame, {center.x, center.y + 4}, ink);
}

void drawStageObjectives(const StageObjectives& objectives, bool showCollision) {
    for (const auto& item : objectives.collectibles()) {
        if (item.available) {
            drawCollectibleArt(item.placement.kind, item.placement.center);
            if (showCollision) {
                const auto box = item.hitbox();
                al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, ink('P'), 1);
            }
        } else if (item.flashRemaining > 0.0) {
            const float x = std::round(item.placement.center.x);
            const float y = std::round(item.placement.center.y);
            const float size = item.flashRemaining > 0.12 ? 2.0f : 4.0f;
            al_draw_filled_rectangle(x - size, y, x + size + 1, y + 1, ink('g'));
            al_draw_filled_rectangle(x, y - size, x + 1, y + size + 1, ink('c'));
        }
    }
    const auto& sequence = objectives.sequence();
    for (std::size_t i = 0; i < objectives.actors().size(); ++i) {
        const auto& actor = objectives.actors()[i];
        auto pose = actor.pose();
        auto feet = actor.feet();
        if (const auto carriedAt = sequence.carriedFeet(i)) {
            feet = *carriedAt;
            pose = RescuePose::Carried;
        } else if (const auto together = sequence.reunionActorFeet(i)) {
            feet = *together;
            pose = RescuePose::Rescued;
        } else if (const auto& cue = sequence.cue();
                   cue && cue->kind == CharacterSequenceKind::FinalRescue &&
                   cue->rescueActorIndex && *cue->rescueActorIndex == i) {
            pose = RescuePose::Rescued;
        }
        drawPaulineArt(pose, feet, actor.alternateHelp());
        if (pose == RescuePose::Rescued && sequence.reunionHeartVisible()) {
            const auto mario = *sequence.reunionPlayerFeet();
            sprite::draw(heart, {(mario.x + feet.x) * 0.5, std::min(mario.y, feet.y) - 18}, ink);
        }
    }
    if (const auto signal = sequence.rescueSignal()) {
        const auto feet = sequence.rescueSignalPosition();
        // The rescue signal splits into two short flashes when the pair is separated.
        if (*signal == RescueSignal::Joined) {
            sprite::draw(heart, feet, ink);
        } else {
            const float x = std::round(feet.x);
            const float y = std::round(feet.y) - 5;
            al_draw_filled_rectangle(x - 7, y, x - 4, y + 2, ink('P'));
            al_draw_filled_rectangle(x + 3, y - 2, x + 6, y, ink('P'));
        }
    }
    if (showCollision) {
        for (const auto& goal : objectives.goals()) {
            const auto box = goal.region;
            al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, ink('g'), 1);
        }
    }
}
