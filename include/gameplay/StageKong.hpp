#pragma once

#include "levels/LevelGeometry.hpp"

struct StageKong {
    Point feet;
    int direction = 1;
    bool beating = false;
    bool alternateFist = false;
};
