#pragma once

#include "levels/LevelGeometry.hpp"

#include <cstddef>
#include <random>

struct SteeringInput {
    Point playerFeet;
    int horizontal = 0;
    int difficulty = 1;
    bool oilLit = false;
};

enum class LadderReason { Invalid, OilUnlit, PlayerTooHigh, GateFailed, Aligned, Toward, Chance, Passed };

struct LadderDecision {
    std::size_t ladderIndex = 0;
    LadderReason reason = LadderReason::Invalid;
    double playerOffsetX = 0;
    double playerOffsetY = 0;
    int horizontal = 0;
    int difficulty = 1;
    int randomByte = -1;

    bool descends() const;
};

LadderDecision decideLadder(std::size_t ladderIndex, Point entrance, bool valid,
                            const SteeringInput& input, double alignmentTolerance,
                            double heightTolerance, std::mt19937& random);
const char* ladderReasonName(LadderReason reason);
