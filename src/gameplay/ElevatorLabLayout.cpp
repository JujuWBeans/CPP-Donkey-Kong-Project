#include "gameplay/ElevatorLab.hpp"

const ElevatorLabLayout& elevatorLab() {
    static const auto lab = [] {
        ElevatorLabLayout layout;
        layout.geometry = {{0, 0, 224, 256}, {55, 206},
            {{{18, 206}, {63, 206}}, {{95, 178}, {141, 178}}, {{164, 154}, {207, 154}},
             {{139, 113}, {212, 113}}, {{171, 81}, {212, 81}}, {{103, 137}, {138, 137}}},
            {{122, 10, 137, 178}, {181, 10, 113, 154}, {198, 10, 81, 113}}};
        layout.combat.fireballSpawns = {{{135, 178}, -1}};
        layout.combat.fireballLadders = {0};
        layout.combat.timedFireballs = {{0, 4.0, 0}};
        layout.markers.paulineAnchors = {{207, 81}};
        layout.markers.collectibles = {{CollectibleKind::Purse, {110, 169}},
                                       {CollectibleKind::Parasol, {151, 139}}};
        layout.markers.goals = {{{191, 80, 19, 3}, 4, 2}};
        layout.elevators.shafts = {{65, 29, 5, 92, 230, 48, -1, 3, 46, 17},
                                  {144, 18, 5, 105, 225, 42, 1, 3, 40, 10}};
        layout.elevators.lethalRegions = {{0, 239, 224, 17}};
        SpringPlacement spring;
        spring.origin = {218, 113};
        spring.direction = -1;
        spring.speed = 110;
        spring.minOffset = 0;
        spring.maxOffset = 19;
        spring.bouncePeriod = 0.28;
        spring.bounceHeight = 11;
        spring.retireX = 141;
        spring.removalY = 250;
        layout.elevators.springs = {spring};
        layout.elevators.kong = ElevatorKongPlacement{{203, 113}, -1};
        layout.departure = {CharacterSequenceKind::KongDeparture, 1.5, 0,
                            SequenceTravel{0, {156, 44}, {10, 0}}};
        return layout;
    }();
    return lab;
}
