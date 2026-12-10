#pragma once

#include "levels/StageMarkers.hpp"

#include <cstddef>
#include <optional>

enum class GameplayEventType {
    BarrelSpawned, PlayerHitByBarrel, PlayerJumpedOverBarrel, PlayerReset, BlueBarrelReachedOil,
    OilDrumIgnited, FireballSpawned, HammerCollected, HammerExpired, HazardDestroyedByHammer,
    PlayerJumpedOverFireball, PlayerDeathStarted, PlayerDeathAnimationCompleted,
    ItemCollected, StageGoalReached, CharacterSequenceCompleted,
    CementTubSpawned, CementTubConsumed, PlayerJumpedOverCementTub,
    SpringSpawned, SpringRemoved, PlayerJumpedOverSpring,
    RivetRemoved, RequiredRivetsCleared, FirefoxSpawned, PlayerJumpedOverFirefox, PlayerJumpedNearKong,
    BarrelConsumedByOil, SpringBounced
};

enum class HazardKind { None, Barrel, Fireball, CementTub, OilFlame, Spring, LethalRegion, ElevatorBoundary, Firefox, Kong };
enum class DeathCause { None, Barrel, Fireball, Fall, OutOfBounds, Other, CementTub, OilFlame,
                        Spring, LethalRegion, ElevatorBoundary, Firefox, Kong };
enum class CharacterSequenceKind { KongDeparture, FinalRescue, KongDefeat };

struct GameplayEvent {
    GameplayEventType type;
    std::size_t barrelId = 0;  // Reset has no associated barrel.
    std::size_t entityId = 0;  // Runtime ID, interpreted with type and hazard.
    HazardKind hazard = HazardKind::None;
    DeathCause deathCause = DeathCause::None;
    Point location{};
    std::optional<std::size_t> placementIndex = std::nullopt;
    std::optional<CollectibleKind> collectibleKind = std::nullopt;
    std::optional<CharacterSequenceKind> sequenceKind = std::nullopt;
    bool specialRelease = false;  // BarrelSpawned only: blue or downward.
};
