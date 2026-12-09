#pragma once

#include "gameplay/Barrel.hpp"
#include "gameplay/BarrelThrower.hpp"
#include "gameplay/StageKong.hpp"

void drawThrower(const ThrowerPlacement& placement, ThrowerPose pose, BarrelColor heldColor);
void drawBarrel(const Barrel& barrel);
void drawBarrelDebug(const Barrel& barrel);
void drawStageKong(const StageKong& kong, std::optional<Point> sequenceFeet = std::nullopt);
void drawDefeatKong(const StageKong& kong, Point feet, bool onGround);
