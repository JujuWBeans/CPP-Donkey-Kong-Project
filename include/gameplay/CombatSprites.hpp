#pragma once

#include "gameplay/StageCombat.hpp"

void drawOilDrum(Rect drum, const OilDrum& oil, std::optional<Rect> lethalFlame = std::nullopt);
void drawFlameArt(Point feet, FlameKind kind, FireballState state, int direction, double age, bool vulnerable);
void drawHammerArt(Rect head, Point hand, bool showCollision = false);
void drawHammerPickupArt(Point center);
void drawDestructionArt(const DestructionFlash& flash);
void drawCombatObjects(const StageCombat& combat, bool showCollision);
void drawCombatForeground(const StageCombat& combat, const Player& player, bool showCollision);
void drawStageCombat(const StageCombat& combat, const Player& player, bool showCollision);
