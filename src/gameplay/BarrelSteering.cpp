#include "gameplay/BarrelSteering.hpp"

#include <algorithm>
#include <cmath>

bool LadderDecision::descends() const {
    return reason == LadderReason::OilUnlit || reason == LadderReason::Aligned ||
           reason == LadderReason::Toward || reason == LadderReason::Chance;
}

LadderDecision decideLadder(std::size_t ladderIndex, Point entrance, bool valid,
                            const SteeringInput& input, double alignmentTolerance,
                            double heightTolerance, std::mt19937& random) {
    LadderDecision result{ladderIndex, LadderReason::Invalid, input.playerFeet.x - entrance.x,
                          input.playerFeet.y - entrance.y, input.horizontal,
                          std::clamp(input.difficulty, 1, 5)};
    if (!valid) {
        return result;
    }
    if (!input.oilLit) {
        result.reason = LadderReason::OilUnlit;
        return result;
    }
    if (result.playerOffsetY <= heightTolerance) {
        result.reason = LadderReason::PlayerTooHigh;
        return result;
    }

    // Use disjoint pairs of bits from the same byte for the two conditional draws.
    result.randomByte = static_cast<int>(random() & 0xff);
    if ((result.randomByte & 3) >= 1 + result.difficulty / 2) {
        result.reason = LadderReason::GateFailed;
    } else if (std::abs(result.playerOffsetX) <= alignmentTolerance) {
        result.reason = LadderReason::Aligned;
    } else if (result.playerOffsetX * result.horizontal < 0.0) {
        result.reason = LadderReason::Toward;
    } else {
        result.reason = ((result.randomByte >> 2) & 3) == 0 ? LadderReason::Chance : LadderReason::Passed;
    }
    return result;
}

const char* ladderReasonName(LadderReason reason) {
    switch (reason) {
    case LadderReason::Invalid: return "Invalid";
    case LadderReason::OilUnlit: return "Oil unlit";
    case LadderReason::PlayerTooHigh: return "Player above/level";
    case LadderReason::GateFailed: return "Gate failed";
    case LadderReason::Aligned: return "Aligned";
    case LadderReason::Toward: return "Input toward";
    case LadderReason::Chance: return "Secondary chance";
    case LadderReason::Passed: return "Secondary failed";
    }
    return "";
}
