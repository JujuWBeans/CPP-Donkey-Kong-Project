#pragma once

struct LevelGeometry;
struct BarrelCourse;
struct CombatCourse;
class Player;

const LevelGeometry& movementLab();
const BarrelCourse& movementLabBarrelCourse();
const CombatCourse& movementLabCombatCourse();
void drawMovementLab(const LevelGeometry& level);
void drawCollisionDebug(const LevelGeometry& level, const Player& player);
