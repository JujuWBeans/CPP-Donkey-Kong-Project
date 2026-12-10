#include "gameplay/StageGameplay.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <cmath>
#include <stdexcept>

StageGameplay::StageGameplay(PlayerConfig player, HazardConfig barrels, CombatConfig combat)
    : player_(player), barrels_(barrels), combat_(combat) {}

void StageGameplay::reset(const LevelGeometry& level, const BarrelCourse& barrels,
                          const CombatCourse& combat, const StageMarkers& markers,
                          std::vector<GameplayEvent>& events, const ConveyorCourse& conveyors,
                          const ElevatorCourse& elevators, const RivetCourse& rivets, RivetReset rivetReset,
                          bool primeEnemies) {
    conveyors_.reset(level, conveyors);
    elevators_.reset(conveyors_.geometry(level), elevators);
    rivets_.reset(elevators_.geometry(conveyors_.geometry(level)), rivets, rivetReset);
    player_.reset(geometry(level));
    barrels_.reset(barrels);
    barrels_.allowReleases(!conveyors.kong && !elevators.kong && elevators.springs.empty() &&
                           !rivets.kong && rivets.rivets.empty() && rivets.firefoxes.spawns.empty());
    combat_.reset(combat, barrels, rivets.firefoxes);
    objectives_.reset(markers);
    authoredPlatformCount_ = level.platforms.size();
    authoredLadderCount_ = level.ladders.size();
    nextJumpAwardId_ = 1;
    events.clear();
    events.push_back({GameplayEventType::PlayerReset});
    if (primeEnemies) combat_.primeFirefoxes(geometry(level), player_, events);
}

void StageGameplay::update(const LevelGeometry& level, const BarrelCourse& course,
                           const PlayerInput& input, HazardInput hazards, double seconds,
                           std::vector<GameplayEvent>& events, StageTickMode mode, bool combatEnabled) {
    if (mode == StageTickMode::Paused || !std::isfinite(seconds) || seconds <= 0.0) {
        return;
    }
    if (level.platforms.size() != authoredPlatformCount_ || level.ladders.size() != authoredLadderCount_) {
        throw std::invalid_argument("Stage platforms or ladders changed without a stage reset");
    }
    auto& sequence = objectives_.sequence();
    if (mode == StageTickMode::Presentation || sequence.started()) {
        sequence.advance(seconds, events);
        rivets_.advanceEffects(seconds);
        const auto defeat = sequence.defeatPhase();
        if (defeat && *defeat != KongDefeatPhase::Hold) {
            rivets_.collapse();
        }
        return;
    }
    if (rivets_.completed()) {
        return;
    }
    const auto firstEvent = events.size();
    hazards.horizontal = input.horizontal;
    const Player previous = player_;
    if (previous.deathCause() == DeathCause::None) {
        conveyors_.advance(seconds);
        elevators_.advance(conveyors_.geometry(level), seconds);
        rivets_.sync(elevators_.geometry(conveyors_.geometry(level)));
    }
    const auto& live = geometry(level);
    combat_.update(player_, barrels_, live, course, input, hazards, seconds, events, combatEnabled,
                   &conveyors_, &elevators_, rivets_.course().kong ? &*rivets_.course().kong : nullptr);
    if (previous.deathCause() == DeathCause::None) {
        const bool survived = player_.deathCause() == DeathCause::None;
        conveyors_.finishJump(player_, survived, events);
        elevators_.springs().finishJump(live, player_, survived, events);
        if (survived) {
            objectives_.update(live, previous, player_, seconds, events, rivets_.requiredRemaining() == 0);
            rivets_.update(previous, player_, seconds, events);
        }
    }
    bool hasClearance = false;
    for (std::size_t i = firstEvent; i < events.size(); ++i) {
        auto& event = events[i];
        if (isHazardClearance(event.type) || event.type == GameplayEventType::PlayerJumpedNearKong) {
            event.jumpAwardId = nextJumpAwardId_;
            hasClearance = true;
        }
    }
    if (hasClearance) ++nextJumpAwardId_;
}

bool StageGameplay::startSequence(CharacterCue cue, const BarrelCourse& course) {
    if (player_.deathCause() != DeathCause::None || rivets_.completed()) {
        return false;
    }
    const auto& kong = elevators_.kong() ? elevators_.kong() : conveyors_.kong();
    if (kong && cue.travel) {
        // Stage-specific Kong occupies character slot zero in the existing sequence API.
        const BarrelCourse actor{{{kong->feet, kong->feet, kong->direction}}};
        return objectives_.sequence().start(cue, actor, objectives_.actors(), player_.feet());
    }
    return objectives_.sequence().start(cue, course, objectives_.actors(), player_.feet());
}

bool StageGameplay::startRivetDefeat(KongDefeatCue cue, bool preview) {
    return (preview || rivets_.completed()) && rivets_.kong() && player_.deathCause() == DeathCause::None &&
           objectives_.sequence().startDefeat(cue, rivets_.kong()->feet, player_.feet(), objectives_.actors());
}

bool StageGameplay::movePlayerForTest(const LevelGeometry& level, Point anchor) {
    if (objectives_.sequence().started() || rivets_.completed()) return false;
    const auto& live = geometry(level);
    if (!surface_collision::playerSupportAt(live, anchor) ||
        anchor.x <= live.playfield.x + 6 || anchor.x >= live.playfield.x + live.playfield.width - 6 ||
        anchor.y < live.playfield.y + 16 || anchor.y >= live.playfield.y + live.playfield.height) return false;
    auto start = live;
    start.playerSpawn = anchor;
    player_.reset(start);
    return player_.grounded();
}

void StageGameplay::clearTestHazards() {
    barrels_.reset();
    combat_.clearEnemies();
    conveyors_.clearTubs();
    elevators_.springs().clearActive();
}

bool StageGameplay::placeTestObject(const LevelGeometry& level, const BarrelCourse& barrels,
                                    const CombatCourse& combat, TestObject kind, std::optional<Point> anchor,
                                    int facing, int difficulty, std::vector<GameplayEvent>& events) {
    if (player_.deathCause() != DeathCause::None || objectives_.sequence().started() || rivets_.completed()) return false;
    const auto& live = geometry(level);
    if (kind == TestObject::Firefox) return combat_.spawnFirefox(live, player_, events);
    if (kind == TestObject::Tub) return conveyors_.spawnTubNow(player_, events, difficulty);
    if (kind == TestObject::Spring) return elevators_.springs().spawnNow(live, player_, difficulty, events);
    const auto usable = [&](Point point) {
        return surface_collision::supportAt(live, point) &&
               !overlaps(player_.hitbox(), {point.x - 6, point.y - 16, 12, 16});
    };
    if (kind == TestObject::Fireball) {
        for (std::size_t i = 0; i < combat.fireballSpawns.size(); ++i) {
            if (usable(combat.fireballSpawns[i].feet) && combat_.spawnFireball(live, events, i)) return true;
        }
        return false;
    }
    if (kind == TestObject::WoodBarrel || kind == TestObject::BlueBarrel || kind == TestObject::WildBarrel) {
        const BarrelRelease release{kind == TestObject::BlueBarrel ? BarrelColor::Blue : BarrelColor::Wood,
            kind == TestObject::WoodBarrel ? BarrelTrajectory::Rolling : BarrelTrajectory::Downward};
        if (anchor) return usable(*anchor) && barrels_.spawnAt(live, *anchor, facing, release, events);
        return !barrels.throwers.empty() && usable(barrels.throwers.front().releaseContact) &&
               barrels_.spawn(live, barrels, release, events);
    }
    if (!anchor || !usable(*anchor)) return false;
    const Point center{anchor->x, anchor->y - 8};
    if (kind == TestObject::Hammer) {
        if (combat_.hammer().pickups().size() >= 24) return false;
        combat_.placeHammer(center);
    } else {
        if (objectives_.collectibles().size() >= 24) return false;
        const auto item = kind == TestObject::Purse ? CollectibleKind::Purse :
                          kind == TestObject::Hat ? CollectibleKind::Hat : CollectibleKind::Parasol;
        objectives_.addCollectible({item, center});
    }
    return true;
}

bool StageGameplay::killPlayer(DeathCause cause, std::vector<GameplayEvent>& events, std::size_t sourceId) {
    if (objectives_.sequence().started() || rivets_.completed() || !combat_.kill(player_, cause, events, sourceId)) {
        return false;
    }
    conveyors_.finishJump(player_, false, events);
    return true;
}
