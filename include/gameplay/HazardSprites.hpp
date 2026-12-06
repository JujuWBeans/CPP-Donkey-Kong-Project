#pragma once

#include "gameplay/Barrel.hpp"
#include "gameplay/BarrelThrower.hpp"

void drawThrower(const ThrowerPlacement& placement, ThrowerPose pose, BarrelColor heldColor);
void drawBarrel(const Barrel& barrel);
void drawBarrelDebug(const Barrel& barrel);
void drawOilDrum(Rect drum, bool lit);
