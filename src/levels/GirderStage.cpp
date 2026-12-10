#include "levels/GirderStage.hpp"

const LevelDefinition& girderStage() {
    static const LevelDefinition stage = [] {
        LevelDefinition result;
        result.name = "C++ Kong | Girder Climb";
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
        // Keep the original five-ladder route, with alternate climbs and barrel-only stubs.
        for (std::size_t lower = 0; lower < 5; ++lower) {
            const double fullX = lower % 2 == 0 ? 76.0 : 148.0;
            const double brokenX = lower % 2 == 0 ? 128.0 : 96.0;
            level.ladders.push_back({fullX, 10, level.platforms[lower + 1].heightAt(fullX),
                                    level.platforms[lower].heightAt(fullX)});
            level.ladders.push_back({brokenX, 10, level.platforms[lower + 1].heightAt(brokenX),
                                    level.platforms[lower].heightAt(brokenX), false, false, true});
        }
        result.barrels.throwers = {
            {{28, level.platforms[5].heightAt(28)}, {52, level.platforms[5].heightAt(52)}, 1, 0}
        };
        // Keep the original and alternate full climbs. Separate adjacent stubs and
        // share the second-to-third-deck climb at X 148 with the alternate route.
        const auto link = [&level](std::size_t floor, double x, bool complete, bool climbable) {
            const double top = level.platforms[floor + 1].heightAt(x);
            const double bottom = level.platforms[floor].heightAt(x);
            level.ladders.push_back({x, 10, top, bottom, climbable, complete, !complete,
                !complete && climbable ? std::optional<double>{bottom - 13} : std::nullopt});
        };
        link(0, 88, false, true);
        link(2, 89, false, false);
        link(3, 164, false, true);
        link(4, 114, true, true);
        result.barrels.routing.landingDirections = {-1, 1, -1, 1, -1, 1};
        for (std::size_t i = 0; i < level.ladders.size(); ++i) {
            const auto& ladder = level.ladders[i];
            if (ladder.connected() || ladder.barrelPathOnIncomplete) {
                result.barrels.routing.eligibleLadders.push_back(i);
            }
            if (ladder.connected()) result.combat.fireballLadders.push_back(i);
        }
        result.barrels.oilDrums = {{9, level.platforms[0].heightAt(15) - 16, 12, 16}};
        result.combat.fireballSpawns = {{{27, level.platforms[0].heightAt(27)}, 1}};
        result.combat.oilFireballSpawns = {0};
        // Hammers sit beyond the main ladder route, so picking one up is optional.
        result.combat.hammerCenters = {
            {192, level.platforms[1].heightAt(192) - 9},
            {18, level.platforms[3].heightAt(18) - 9}
        };
        result.markers.playerStarts = {level.playerSpawn};
        result.markers.paulineAnchors = {{192, level.platforms[5].heightAt(192)}};
        // Character-only movement uses the authored top deck and maintenance ladder.
        const auto& upperDeck = level.platforms[5];
        const Point returnToLadder{114, upperDeck.heightAt(114)};
        result.completion = {CharacterSequenceKind::KongDeparture, 3.2, 0,
            SequenceTravel{0, {returnToLadder.x, 42}, {8, -12},
                           Point{183, upperDeck.heightAt(183)}, returnToLadder}};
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
