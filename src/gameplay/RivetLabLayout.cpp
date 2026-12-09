#include "gameplay/RivetLab.hpp"

const RivetLabLayout& rivetLab() {
    static const auto lab = [] {
        RivetLabLayout layout;
        layout.geometry = {{0, 0, 224, 256}, {69, 197},
            {{{25, 197}, {99, 197}}, {{99, 197}, {108, 197}}, {{108, 197}, {204, 197}},
             {{36, 137}, {122, 137}}, {{122, 137}, {131, 137}}, {{131, 137}, {196, 137}},
             {{129, 88}, {161, 88}}, {{161, 88}, {208, 88}}},
            {{59, 10, 137, 197}, {174, 10, 137, 197}, {151, 10, 88, 137}}};
        layout.combat.hammerCenters = {{42, 185}};
        layout.markers.paulineAnchors = {{142, 88}};
        layout.markers.collectibles = {{CollectibleKind::Hat, {157, 128}}};
        layout.course.rivets = {{1}, {4}};
        layout.course.firefoxes.spawns = {{{46, 137}, SpawnSide::Left, 1}, {{39, 197}, SpawnSide::Left, 1},
            {{186, 137}, SpawnSide::Right, -1}, {{186, 197}, SpawnSide::Right, -1}};
        layout.course.firefoxes.ladders = {0, 1};
        layout.course.firefoxes.firstDelay = 3.0;
        layout.course.firefoxes.maxActive = 3;
        layout.course.kong = RivetKongPlacement{{188, 88}, -1, Rect{177, 64, 22, 24}, Rect{160, 55, 17, 16}};
        layout.course.collapseSurfaces = {5, 7};
        layout.defeat = {0, {182, 235}, {157, 88}, {143, 88}};
        return layout;
    }();
    return lab;
}
