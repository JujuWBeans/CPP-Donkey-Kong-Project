#include "levels/RivetBoard.hpp"

const LevelDefinition& rivetBoard() {
    static const LevelDefinition board = [] {
        LevelDefinition result;
        result.name = "C++ Kong | Boltworks";
        result.board = BoardType::Rivets;
        result.environment = StageEnvironment::Boltworks;
        result.music = Music::Rivets;
        auto& level = result.geometry;
        level.playfield = {0, 0, 224, 256};
        level.playerSpawn = {30, 226};
        const auto girder = [&level](double left, double right, double y) {
            const auto index = level.platforms.size();
            level.platforms.push_back({{left, y}, {right, y}});
            return index;
        };
        const auto rivet = [&girder, &result](double left, double y) {
            result.rivets.rivets.push_back({girder(left, left + 9, y)});
        };
        const auto pier = [&girder, &result](double y) {
            result.rivets.collapseSurfaces.push_back(girder(99, 126, y));
        };
        girder(14, 210, 226);
        // Stagger the fasteners and deck ends to give each floor different approaches.
        girder(15, 70, 190); rivet(70, 190); girder(79, 99, 190);
        pier(190);
        girder(126, 153, 190); rivet(153, 190); girder(162, 207, 190);
        girder(27, 58, 155); rivet(58, 155); girder(67, 99, 155);
        pier(155);
        girder(126, 166, 155); rivet(166, 155); girder(175, 212, 155);
        girder(18, 77, 118); rivet(77, 118); girder(86, 99, 118);
        pier(118);
        girder(126, 143, 118); rivet(143, 118); girder(152, 216, 118);
        girder(33, 69, 80); rivet(69, 80); girder(78, 99, 80);
        pier(80);
        girder(126, 149, 80); rivet(149, 80); girder(158, 199, 80);
        girder(157, 207, 61);
        level.ladders = {
            {36, 10, 190, 226}, {195, 10, 190, 226},
            {185, 10, 155, 190}, {47, 10, 155, 190},
            {45, 10, 118, 155}, {198, 10, 118, 155},
            {177, 10, 80, 118}, {56, 10, 80, 118}, {134, 10, 80, 118},
            {181, 10, 61, 80}
        };
        result.rivets.kong = {{110, 80}, 1, Rect{101, 57, 20, 23}, Rect{84, 50, 15, 17}};
        result.defeat = KongDefeatCue{0, {110, 226}, {169, 61}, {192, 61}};
        auto& foes = result.rivets.firefoxes;
        foes.spawns = {
            {{23, 226}, SpawnSide::Left, 1}, {{202, 226}, SpawnSide::Right, -1},
            {{24, 190}, SpawnSide::Left, 1}, {{205, 118}, SpawnSide::Right, -1}
        };
        foes.ladders = {0, 1, 2, 3, 4, 5};
        foes.firstDelay = 4.7;
        foes.interval = 4.0;
        foes.respawnDelay = 3.8;
        result.combat.hammerCenters = {{21, 181}, {208, 109}};
        result.markers.playerStarts = {level.playerSpawn};
        result.markers.paulineAnchors = {{192, 61}};
        result.markers.collectibles = {
            {CollectibleKind::Purse, {140, 218}},
            {CollectibleKind::Hat, {196, 147}},
            {CollectibleKind::Parasol, {87, 71}}
        };
        return result;
    }();
    return board;
}
