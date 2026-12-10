#include "levels/ElevatorBoard.hpp"

const LevelDefinition& elevatorBoard() {
    static const LevelDefinition board = [] {
        LevelDefinition result;
        result.name = "C++ Kong | Hoist Yard";
        result.music = Music::Elevator;
        result.environment = StageEnvironment::HoistYard;
        result.board = BoardType::Elevators;
        auto& level = result.geometry;
        enum Deck { Loading, Transfer, Switchback, EastLanding, EastStairs, SpringRun, Lookout };
        level.playfield = {0, 0, 224, 256};
        level.platforms = {
            {{14, 226}, {54, 226}},
            {{94, 195}, {123, 195}},
            {{104, 158}, {129, 158}},
            {{179, 174}, {216, 174}},
            {{165, 127}, {219, 127}},
            {{101, 89}, {219, 89}},
            {{134, 53}, {168, 53}},
        };
        level.playerSpawn = {43, level.platforms[Loading].left.y};
        const auto ladder = [&level](double x, Deck lower, Deck upper, double width = 8) {
            level.ladders.push_back({x, width, level.platforms[upper].heightAt(x),
                                     level.platforms[lower].heightAt(x)});
        };
        ladder(111, Transfer, Switchback, 10);
        ladder(202, EastLanding, EastStairs);
        ladder(177, EastStairs, SpringRun);
        ladder(148, SpringRun, Lookout);

        // US sets first visit the reference board after level 1. Its lifts average
        // one logical pixel per two frames at that cadence.
        constexpr double liftSpeed = 30.0;
        result.elevators.shafts = {
            {58, 22, 5, 144, 249, liftSpeed, -1, 3, 35, 11},
            {143, 18, 5, 89, 239, liftSpeed, 1, 3, 50, 13},
        };
        result.elevators.lethalRegions = {{0, 246, 224, 10}};
        result.elevators.kong = ElevatorKongPlacement{{201, 89}, -1};
        SpringPlacement spring;
        spring.origin = {216, 89};
        spring.direction = -1;
        spring.maxOffset = 12;
        spring.bounceHeight = 11;
        spring.bouncePeriod = 0.35;
        spring.retireX = 103;
        spring.removalY = 254;
        result.elevators.springs = {spring};

        result.combat.fireballSpawns = {{{119, 195}, -1}};
        result.combat.fireballLadders = {0};
        result.combat.timedFireballs = {{0, 3.15, 0}};
        result.markers.playerStarts = {level.playerSpawn};
        result.markers.collectibles = {
            {CollectibleKind::Purse, {123, 150}},
            {CollectibleKind::Parasol, {211, 166}},
        };
        result.markers.paulineAnchors = {{161, 53}};
        result.markers.goals = {{{144, 52, 9, 3}, Lookout, 3}};
        result.completion = {CharacterSequenceKind::KongDeparture, 1.5, 0,
                             SequenceTravel{0, {108, 50}, {9, -15}}};
        return result;
    }();
    return board;
}
