#pragma once

#include <cstddef>

enum class GameplayEventType {
    BarrelSpawned, PlayerHitByBarrel, PlayerJumpedOverBarrel, PlayerReset, BlueBarrelReachedOil
};

struct GameplayEvent {
    GameplayEventType type;
    std::size_t barrelId = 0;  // Reset has no associated barrel.
};
