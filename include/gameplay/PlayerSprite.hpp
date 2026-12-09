#pragma once

#include "levels/LevelGeometry.hpp"

class Player;
enum class Facing;
enum class HammerPose;

enum class MarioArt { Idle, Step, Stride, Jump, Leap, Fall, Climb, Raised, Forward, Stunned, Victory, Down };

void drawMarioArt(MarioArt pose, Point feet, Facing facing, int quarterTurns = 0);

void drawPlayer(const Player& player, bool celebrating = false, std::optional<Point> presentationFeet = std::nullopt,
                std::optional<HammerPose> hammer = std::nullopt);
