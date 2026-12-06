#pragma once

struct LevelGeometry;
struct BarrelCourse;
class Player;

const LevelGeometry& movementLab();
const BarrelCourse& movementLabBarrelCourse();
void drawMovementLab(const LevelGeometry& level);
void drawCollisionDebug(const LevelGeometry& level, const Player& player);
