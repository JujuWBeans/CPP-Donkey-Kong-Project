#pragma once

#include "gameplay/StageGameplay.hpp"

#include <string>
#include <vector>

// Optional preflight for authored stages. Uses the same placement indices as StageGameplay::reset.
// Reports structural problems. Playtesting still determines route and jump reachability.
std::vector<std::string> validateStageConfiguration(
    const LevelGeometry& level, const BarrelCourse& barrels, const CombatCourse& combat,
    const StageMarkers& markers, const ConveyorCourse& conveyors = {},
    const ElevatorCourse& elevators = {}, const RivetCourse& rivets = {});
