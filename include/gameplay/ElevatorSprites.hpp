#pragma once

#include "gameplay/ElevatorStage.hpp"

void drawElevatorStage(const LevelGeometry& level, const ElevatorStage& stage, bool debug);
// Production hoist-yard scenery follows the live collision surfaces.
void drawHoistYard(const LevelGeometry& level, const ElevatorCourse& course);
