#pragma once

#include "levels/LevelGeometry.hpp"

#include <cstddef>
#include <string>

struct StageMarker {
    std::string kind;
    Point anchor;
};

// Placement-only data for the stage coordinator and future object systems.
struct StageMarkers {
    std::vector<Point> playerStarts;
    std::vector<Point> paulineAnchors;
    std::vector<StageMarker> collectibles;
    std::vector<StageMarker> hazards;

    bool selectPlayerStart(LevelGeometry& level, std::size_t index) const {
        if (index >= playerStarts.size()) {
            return false;
        }
        level.playerSpawn = playerStarts[index];
        return true;
    }
};
