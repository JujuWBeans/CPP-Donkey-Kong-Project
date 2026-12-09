#include "gameplay/ObjectiveSprites.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace {
using RescueFrame = std::array<std::string_view, 16>;
using ItemFrame = std::array<std::string_view, 8>;
// Original rescue actor and pickup icons on the logical pixel grid.
constexpr RescueFrame idle{
    "...hhhh.....", "..hhHHhh....", "..hhhhhhs...", "..hshsses...",
    "..hssssss...", "..hhsss.....", "...cttc.....", "...ctttcs...",
    "...ctttss...", "...tttt.....", "..tttttt....", "..ttgtttt...",
    "..ggggggg...", "...ss.ss....", "...dd.dd....", "...ddd.ddd.."
};
constexpr RescueFrame help{
    "...hhhh...ss", "..hhHHhh..ss", "..hhhhhhs.ct", "..hshsses.ct",
    "..hssssss.ct", "..hhsss.cct.", "...cttccct..", "...ctttct...",
    "...ctttss...", "...tttt.....", "..tttttt....", "..ttgtttt...",
    "..ggggggg...", "...ss.ss....", "...dd.dd....", "...ddd.ddd.."
};
constexpr RescueFrame rescued{
    "ss.hhhh..ss.", "sshhHHhh.ss.", "cthhhhhhsct.", "cthshssesct.",
    "cthssssssct.", "cchhsss.cc..", "...cttc.....", "...ctttc....",
    "...cttt.....", "...tttt.....", "..tttttt....", "..ttgtttt...",
    "..ggggggg...", "...ss.ss....", "...dd.dd....", "...ddd.ddd.."
};
constexpr RescueFrame carried{
    "...hhhh.....", "..hhHHhh....", "..hhhhhhs...", "..hshsses...",
    "..hssssss...", "..hhsss.....", "...cttcss...", "...ctttss...",
    "...ctttc....", "...tttt.....", "..tttttt....", "..ttgtttt...",
    "..ggggggg...", "...ss.ss....", "..dd..dd....", "..dd..ddd..."
};
constexpr ItemFrame purse{
    "..kkkk..", ".kk..kk.", "..gggg..", ".gmmmmg.",
    ".mgmmgm.", ".mgmmgm.", ".mmmmmm.", "..kkkk.."
};
constexpr ItemFrame parasol{
    "...gg...", ".gmmmgg.", "gmmmgmmg", "gmggmgmg",
    "...d....", "...d....", "...d.d..", "...ddd.."
};
constexpr ItemFrame hat{
    "...gg...", "..tggt..", "..tttt..", ".tggggt.",
    ".kggggk.", "ktggggtk", "..kkkk..", "........"
};
constexpr ItemFrame heart{
    ".mm..mm.", "mmmmmmmm", "gmmmmmmm", ".mmmmmm.", "..mmmm..", "...mm...", "........", "........"
};

ALLEGRO_COLOR ink(char symbol) {
    switch (symbol) {
    case 'h': return al_map_rgb(79, 37, 62);
    case 'H': return al_map_rgb(212, 111, 84);
    case 's': return al_map_rgb(255, 197, 147);
    case 'e': return al_map_rgb(40, 26, 53);
    case 'c': return al_map_rgb(230, 223, 184);
    case 't': return al_map_rgb(77, 190, 178);
    case 'g': return al_map_rgb(252, 192, 84);
    case 'm': return al_map_rgb(184, 102, 226);
    case 'd': return al_map_rgb(61, 65, 117);
    default: return al_map_rgb(42, 26, 48);
    }
}

template <std::size_t Rows>
void drawRows(const std::array<std::string_view, Rows>& rows, float x, float y) {
    for (std::size_t row = 0; row < Rows; ++row) {
        for (std::size_t col = 0; col < rows[row].size(); ++col) {
            const auto symbol = rows[row][col];
            if (symbol != '.') {
                al_draw_filled_rectangle(x + col, y + row, x + col + 1, y + row + 1, ink(symbol));
            }
        }
    }
}

const ItemFrame& itemFrame(CollectibleKind kind) {
    switch (kind) {
    case CollectibleKind::Purse: return purse;
    case CollectibleKind::Parasol: return parasol;
    case CollectibleKind::Hat: return hat;
    }
    return purse;
}

void drawActor(RescuePose pose, Point feet) {
    const float x = std::round(feet.x) - 6.0f;
    const float y = std::round(feet.y) - 16.0f;
    switch (pose) {
    case RescuePose::Idle: drawRows(idle, x, y); break;
    case RescuePose::Help:
        drawRows(help, x, y);
        al_draw_filled_rectangle(x + 13, y - 2, x + 14, y + 1, ink('g'));
        al_draw_filled_rectangle(x + 12, y - 1, x + 15, y, ink('g'));
        break;
    case RescuePose::Rescued: drawRows(rescued, x, y); break;
    case RescuePose::Carried: drawRows(carried, x, y); break;
    }
}
}  // namespace

void drawStageObjectives(const StageObjectives& objectives, bool showCollision) {
    for (const auto& item : objectives.collectibles()) {
        const float x = std::round(item.placement.center.x);
        const float y = std::round(item.placement.center.y);
        if (item.available) {
            drawRows(itemFrame(item.placement.kind), x - 4, y - 4);
            if (showCollision) {
                const auto box = item.hitbox();
                al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, ink('m'), 1);
            }
        } else if (item.flashRemaining > 0.0) {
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
        drawActor(pose, feet);
        if (pose == RescuePose::Rescued && sequence.reunionHeartVisible()) {
            const auto mario = *sequence.reunionPlayerFeet();
            drawRows(heart, std::round((mario.x + feet.x) * 0.5) - 4, std::round(std::min(mario.y, feet.y)) - 26);
        }
    }
    if (showCollision) {
        for (const auto& goal : objectives.goals()) {
            const auto box = goal.region;
            al_draw_rectangle(box.x, box.y, box.x + box.width, box.y + box.height, ink('g'), 1);
        }
    }
}
