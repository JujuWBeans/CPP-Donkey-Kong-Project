#pragma once

struct LevelGeometry;
struct BarrelCourse;
struct CombatCourse;
struct StageMarkers;
struct CharacterCue;
class Player;

const LevelGeometry& movementLab();
const BarrelCourse& movementLabBarrelCourse();
const CombatCourse& movementLabCombatCourse();
const StageMarkers& movementLabMarkers();
const CharacterCue& movementLabDeparture();
void drawMovementLab(const LevelGeometry& level, bool blue = false);
void drawCollisionDebug(const LevelGeometry& level, const Player& player);
