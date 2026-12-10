#pragma once

#include "gameplay/Barrel.hpp"
#include "gameplay/BarrelThrower.hpp"
#include "gameplay/StageKong.hpp"

void drawThrower(const ThrowerPlacement& placement, ThrowerPose pose, BarrelColor heldColor, double remaining = 1.0);
void drawBarrelArt(Point feet, BarrelColor color, BarrelState state, double rotation = 0.0);
void drawBarrel(const Barrel& barrel);
void drawBarrelDebug(const Barrel& barrel);
void drawStageKong(const StageKong& kong, std::optional<Point> sequenceFeet = std::nullopt, double sequenceTime = 0.0);
void drawClimbingKong(Point feet, bool alternate);
void drawDefeatKong(const StageKong& kong, Point feet, bool onGround);
