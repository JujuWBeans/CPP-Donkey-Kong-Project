#include "levels/GirderStage.hpp"

const LevelDefinition& girderStage() {
    static const LevelDefinition stage = [] {
        LevelDefinition result;
        result.name = "C++ Kong | Girder Climb";
        result.completion.rescueActorIndex = 0;
        auto& level = result.geometry;
        level.playfield = {0, 0, 224, 256};
        // Alternating overhangs catch barrels falling from the floor above.
        level.platforms = {
            {{8, 240}, {216, 232}},
            {{8, 199}, {200, 207}},
            {{24, 174}, {216, 166}},
            {{8, 133}, {200, 141}},
            {{24, 108}, {216, 100}},
            {{8, 67}, {200, 75}}
        };
        level.playerSpawn = {24, level.platforms[0].heightAt(24)};
        for (std::size_t lower = 0; lower < 5; ++lower) {
            const double x = lower % 2 == 0 ? 180.0 : 44.0;
            level.ladders.push_back({x, 10, level.platforms[lower + 1].heightAt(x),
                                    level.platforms[lower].heightAt(x)});
        }
        result.barrels.throwers = {
            {{28, level.platforms[5].heightAt(28)}, {52, level.platforms[5].heightAt(52)}, 1, 0}
        };
        result.barrels.routing = {{0, 1, 2, 3, 4}, {-1, 1, -1, 1, -1, 1}};
        result.barrels.oilDrums = {{9, level.platforms[0].heightAt(15) - 16, 12, 16}};
        // Hammers sit beyond the main ladder route, so picking one up is optional.
        result.combat.hammerCenters = {
            {192, level.platforms[1].heightAt(192) - 9},
            {18, level.platforms[3].heightAt(18) - 9}
        };
        result.markers.playerStarts = {level.playerSpawn};
        result.markers.paulineAnchors = {{192, level.platforms[5].heightAt(192)}};
        result.markers.collectibles = {
            {CollectibleKind::Purse, {108, level.platforms[0].heightAt(108) - 8}},
            {CollectibleKind::Parasol, {112, level.platforms[2].heightAt(112) - 8}},
            {CollectibleKind::Hat, {108, level.platforms[4].heightAt(108) - 8}}
        };
        result.markers.goals = {{{184, 72, 16, 5}, 5}};
        return result;
    }();
    return stage;
}
