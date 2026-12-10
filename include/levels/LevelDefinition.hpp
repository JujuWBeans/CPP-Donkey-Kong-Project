#pragma once

#include "audio/AudioDirector.hpp"
#include "gameplay/StageGameplay.hpp"

#include <string>

enum class StageEnvironment { Girders, HoistYard, Boltworks, MixingYard };
enum class BoardType { Barrels, Conveyors, Elevators, Rivets };

// Authored data for one New Game level. The existing runtime supplies the behavior.
struct LevelDefinition {
    std::string name = "Untitled Level";
    LevelGeometry geometry;
    BarrelCourse barrels;
    CombatCourse combat;
    StageMarkers markers;
    ConveyorCourse conveyors;
    ElevatorCourse elevators;
    RivetCourse rivets;
    Music music = Music::Girders;
    CharacterCue completion{CharacterSequenceKind::FinalRescue, 1.5};
    std::optional<KongDefeatCue> defeat;
    StageEnvironment environment = StageEnvironment::Girders;
    BoardType board = BoardType::Barrels;

    void load(StageGameplay& gameplay, std::vector<GameplayEvent>& events, bool primeEnemies = true) const {
        gameplay.reset(geometry, barrels, combat, markers, events, conveyors, elevators, rivets,
                       RivetReset::RestoreAll, primeEnemies);
    }
};
