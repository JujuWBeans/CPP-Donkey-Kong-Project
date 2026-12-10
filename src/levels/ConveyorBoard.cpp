#include "levels/ConveyorBoard.hpp"

namespace {
constexpr double beltSpeed = 30.0;

enum Deck {
    Entrance, LoadingWest, LoadingEast, WestLanding, MixerFeed, EastCatwalk,
    SortingBelt, Transfer, EastBelt, UpperBelt, Lookout
};
enum LadderIndex {
    EntryLadder, ServiceLadder, WestLadder, FeedLadder, EastCatwalkLadder,
    SortingLadder, EastBeltLadder, UpperBeltLadder, LookoutLadder
};
}

const LevelDefinition& conveyorBoard() {
    static const LevelDefinition board = [] {
        LevelDefinition result;
        result.name = "C++ Kong | Mixing Yard";
        result.board = BoardType::Conveyors;
        result.environment = StageEnvironment::MixingYard;
        result.music = Music::Conveyor;

        auto& level = result.geometry;
        level.playfield = {0, 0, 224, 256};
        level.platforms = {
            {{8, 236}, {215, 236}},    // Stationary entrance
            {{16, 203}, {122, 203}},   // Shared loading route, west section
            {{122, 203}, {212, 203}},  // Shared loading route, east section
            {{10, 162}, {74, 162}},
            {{74, 162}, {135, 162}},   // Feed belt ends at the mixer
            {{152, 174}, {214, 174}},  // Lower eastern bypass
            {{15, 123}, {83, 123}},
            {{83, 123}, {122, 123}},   // Launch before the 17-pixel transfer gap
            {{139, 124}, {210, 124}},
            {{98, 87}, {213, 87}},
            {{159, 50}, {211, 50}},
        };
        level.playerSpawn = {30, level.platforms[Entrance].left.y};
        const auto ladder = [&level](double x, Deck lower, Deck upper) {
            return Ladder{x, 10, level.platforms[upper].heightAt(x), level.platforms[lower].heightAt(x)};
        };
        level.ladders = {
            ladder(34, Entrance, LoadingWest),
            ladder(188, Entrance, LoadingEast),
            ladder(52, LoadingWest, WestLanding),
            ladder(110, LoadingWest, MixerFeed),
            ladder(182, LoadingEast, EastCatwalk),
            ladder(56, WestLanding, SortingBelt),
            ladder(173, EastCatwalk, EastBelt),
            ladder(198, EastBelt, UpperBelt),
            ladder(203, UpperBelt, Lookout)
        };

        auto& course = result.conveyors;
        course.belts = {
            {LoadingWest, beltSpeed, 1, 6.0},
            {LoadingEast, beltSpeed, 1, 6.0},
            {MixerFeed, beltSpeed, 1},
            {SortingBelt, beltSpeed, -1, 3.6, 0.6},
            {EastBelt, beltSpeed, 1, 4.5},
            {UpperBelt, beltSpeed, -1, 2.3},
        };
        course.ladders = {
            {FeedLadder, 16, 27, 2.7, 1.0, 0.0, false},
            {SortingLadder, 18, 25, 3.0, 0.8},
            {UpperBeltLadder, 15, 22, 3.2, 0.8, 1.1}
        };
        course.tubRoutes = {
            {{LoadingWest, LoadingEast}, {}},
            {{MixerFeed}, {{{123, 154, 12, 8}, 0}}},
            {{EastBelt}, {}}
        };
        course.tubSpawns = {
            {0, LoadingWest, 22, 3.0, 7.4, 1, 0.45},
            {0, LoadingEast, 205, 5.0, 7.4, -1, 0.45},
            {1, MixerFeed, 78, 1.8, 6.2, 1, 0.45},
            {2, EastBelt, 145, 7.0, 8.6, 1, 0.45},
            {2, EastBelt, 204, 8.7, 8.6, -1, 0.45}
        };
        course.maxTubs = 4;
        course.kong = ConveyorKongPlacement{UpperBelt, 182, 116, 183, 3.8, 0.55, 0.1};

        result.barrels.oilDrums = {{122, 146, 13, 16}};
        result.combat.steerUsingOilState = false;
        result.combat.oilRules = {{true, Rect{124, 133, 9, 13}}};
        result.combat.fireballSpawns = {{{115, 162}, -1}, {{172, 124}, -1}};
        result.combat.fireballLadders = {WestLadder, FeedLadder, SortingLadder, EastBeltLadder, UpperBeltLadder};
        result.combat.timedFireballs = {{0, 6.4, 11.5, 0}, {1, 14.0, 13.5, 0}};
        // The stationary transfer is a jump route, so its hammer sits on the lower bypass.
        result.combat.hammerCenters = {{75, 195}, {162, 166}};

        result.markers.playerStarts = {level.playerSpawn};
        result.markers.paulineAnchors = {{176, 50}};
        result.markers.collectibles = {
            {CollectibleKind::Hat, {101, 228}},
            {CollectibleKind::Purse, {195, 166}},
            {CollectibleKind::Parasol, {103, 115}}
        };
        result.markers.goals = {{{181, 49, 18, 3}, Lookout}};
        result.completion = {CharacterSequenceKind::KongDeparture, 2.65, 0,
            SequenceTravel{0, {148, 45}, {8, -12}, Point{168, 63}, Point{160, 65}}};
        return result;
    }();
    return board;
}
