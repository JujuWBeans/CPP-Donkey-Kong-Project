#pragma once

#include "gameplay/ElevatorStage.hpp"

void drawElevatorStage(const LevelGeometry& level, const ElevatorStage& stage, bool debug);
void drawSpring(const Spring& spring, bool debug);
void drawLiftDeck(double left, double right, double y, double depth);
// Production hoist-yard scenery follows the live collision surfaces.
void drawHoistYard(const LevelGeometry& level, const ElevatorCourse& course);
