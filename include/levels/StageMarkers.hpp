#pragma once

#include "levels/LevelGeometry.hpp"

#include <cstddef>
#include <optional>
#include <string>

struct StageMarker {
    std::string kind;
    Point anchor;
};

enum class CollectibleKind { Purse, Parasol, Hat };

struct CollectiblePlacement {
    CollectibleKind kind;
    Point center;
    std::optional<Rect> pickupRegion = std::nullopt;
};

struct StageGoal {
    Rect region;
    std::optional<std::size_t> supportSurface = std::nullopt;
    std::optional<std::size_t> topExitLadder = std::nullopt;
};

// Stage-authored placement data. Visual character anchors do not define goals.
struct StageMarkers {
    std::vector<Point> playerStarts;
    std::vector<Point> paulineAnchors;
    std::vector<CollectiblePlacement> collectibles;
    std::vector<StageMarker> hazards;
    std::vector<StageGoal> goals{};

    bool selectPlayerStart(LevelGeometry& level, std::size_t index) const {
        if (index >= playerStarts.size()) {
            return false;
        }
        level.playerSpawn = playerStarts[index];
        return true;
    }
};
