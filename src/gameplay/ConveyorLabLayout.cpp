#include "gameplay/ConveyorLab.hpp"

const ConveyorLabLayout& conveyorLab() {
    static const auto lab = [] {
        ConveyorLabLayout layout;
        layout.geometry = {{0, 0, 224, 256}, {52, 220},
            {{{20, 220}, {108, 220}}, {{108, 220}, {204, 220}},
             {{45, 167}, {196, 167}}, {{48, 112}, {197, 112}}},
            {{90, 10, 167, 220}, {146, 10, 112, 167}}};
        layout.barrels.oilDrums = {{174, 152, 14, 15}};
        layout.combat.fireballSpawns = {{{169, 167}, -1}};
        layout.combat.fireballLadders = {0, 1};
        layout.combat.hammerCenters = {{123, 211}};
        layout.combat.oilRules = {{true, Rect{177, 145, 8, 10}}};
        layout.combat.timedFireballs = {{0, 12, 10, 0}};
        layout.markers.paulineAnchors = {{190, 112}};
        layout.markers.collectibles = {{CollectibleKind::Purse, {111, 158}}};
        layout.markers.goals = {{{176, 111, 17, 3}, 3, std::nullopt}};
        layout.conveyors.belts = {{0, 18, 1, 3}, {1, 18, 1, 3}, {2, 16}, {3, 15, 1, 3}};
        layout.conveyors.ladders = {{1, 23, 32, 3, 1}};
        layout.conveyors.tubRoutes = {{{0, 1}, {}}, {{2}, {{{174, 157, 14, 10}, 0}}}};
        layout.conveyors.tubSpawns = {{0, 1, 192, 2.5, 5, -1}, {1, 2, 57, 2, 4, 1}};
        layout.conveyors.kong = ConveyorKongPlacement{3, 63, 63, 113, 3, 0.55};
        layout.departure = {CharacterSequenceKind::KongDeparture, 1.5, 0,
                            SequenceTravel{0, {164, 59}, {10, 0}}};
        return layout;
    }();
    return lab;
}
