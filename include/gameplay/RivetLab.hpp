#pragma once

#include "gameplay/StageGameplay.hpp"

struct RivetLabLayout {
    LevelGeometry geometry;
    BarrelCourse barrels;
    CombatCourse combat;
    StageMarkers markers;
    RivetCourse course;
    KongDefeatCue defeat;
};

const RivetLabLayout& rivetLab();
void drawRivets(const RivetStage& stage, const LevelGeometry& live, bool debug);
void drawRivetHardware(double left, double right, double y);
