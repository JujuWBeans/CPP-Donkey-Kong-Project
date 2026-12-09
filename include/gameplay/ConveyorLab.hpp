#pragma once

#include "gameplay/StageGameplay.hpp"

struct ConveyorLabLayout {
    LevelGeometry geometry;
    BarrelCourse barrels;
    CombatCourse combat;
    StageMarkers markers;
    ConveyorCourse conveyors;
    CharacterCue departure;
};

const ConveyorLabLayout& conveyorLab();
