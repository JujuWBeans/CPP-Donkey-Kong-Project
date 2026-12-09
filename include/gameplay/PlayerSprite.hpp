#pragma once

#include "levels/LevelGeometry.hpp"

class Player;

void drawPlayer(const Player& player, bool celebrating = false, std::optional<Point> presentationFeet = std::nullopt);
