#pragma once

struct LevelGeometry;
class Player;

const LevelGeometry& movementLab();
void drawMovementLab(const LevelGeometry& level);
void drawCollisionDebug(const LevelGeometry& level, const Player& player);
