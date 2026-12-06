#pragma once

#include "levels/StageMarkers.hpp"

#include <cstddef>
#include <optional>

enum class GameplayEventType {
    BarrelSpawned, PlayerHitByBarrel, PlayerJumpedOverBarrel, PlayerReset, BlueBarrelReachedOil,
    OilDrumIgnited, FireballSpawned, HammerCollected, HammerExpired, HazardDestroyedByHammer,
    PlayerJumpedOverFireball, PlayerDeathStarted, PlayerDeathAnimationCompleted,
    ItemCollected, StageGoalReached, CharacterSequenceCompleted
};

enum class HazardKind { None, Barrel, Fireball };
enum class DeathCause { None, Barrel, Fireball, Fall, OutOfBounds, Other };
enum class CharacterSequenceKind { KongDeparture, FinalRescue };

struct GameplayEvent {
    GameplayEventType type;
    std::size_t barrelId = 0;  // Reset has no associated barrel.
    std::size_t entityId = 0;  // Fireball or hammer pickup ID, depending on the event.
    HazardKind hazard = HazardKind::None;
    DeathCause deathCause = DeathCause::None;
    Point location{};
    std::optional<std::size_t> placementIndex = std::nullopt;
    std::optional<CollectibleKind> collectibleKind = std::nullopt;
    std::optional<CharacterSequenceKind> sequenceKind = std::nullopt;
};
