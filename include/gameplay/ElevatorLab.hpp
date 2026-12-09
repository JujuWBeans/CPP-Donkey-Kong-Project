#pragma once

#include "gameplay/StageGameplay.hpp"

struct ElevatorLabLayout {
    LevelGeometry geometry;
    BarrelCourse barrels;
    CombatCourse combat;
    StageMarkers markers;
    ElevatorCourse elevators;
    CharacterCue departure;
};

const ElevatorLabLayout& elevatorLab();
