#include "gameplay/StageCombat.hpp"

#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <limits>

namespace {
GameplayEvent deathEvent(GameplayEventType type, DeathCause cause, std::size_t id, Point contact) {
    const auto hazard = cause == DeathCause::Barrel ? HazardKind::Barrel :
                        cause == DeathCause::Fireball ? HazardKind::Fireball :
                        cause == DeathCause::CementTub ? HazardKind::CementTub :
                        cause == DeathCause::OilFlame ? HazardKind::OilFlame :
                        cause == DeathCause::Spring ? HazardKind::Spring :
                        cause == DeathCause::LethalRegion ? HazardKind::LethalRegion :
                        cause == DeathCause::ElevatorBoundary ? HazardKind::ElevatorBoundary : HazardKind::None;
    const bool runtimeId = hazard == HazardKind::Fireball || hazard == HazardKind::CementTub ||
                           hazard == HazardKind::Spring || hazard == HazardKind::ElevatorBoundary;
    GameplayEvent event{type, hazard == HazardKind::Barrel ? id : 0,
                        runtimeId ? id : 0,
                        hazard, cause, contact};
    if (hazard == HazardKind::OilFlame || hazard == HazardKind::LethalRegion) {
        event.placementIndex = id;
    }
    return event;
}
}  // namespace

StageCombat::StageCombat(CombatConfig config)
    : config_(config), hammer_(config.hammer), random_(config.seed) {}

void StageCombat::reset(const CombatCourse& course, const BarrelCourse& barrels) {
    course_ = course;
    oilDrums_.assign(barrels.oilDrums.size(), OilDrum(config_.oil));
    for (std::size_t i = 0; i < std::min(oilDrums_.size(), course_.oilRules.size()); ++i) {
        oilDrums_[i].setLit(course_.oilRules[i].startsBurning);
    }
    timedFireballs_.clear();
    for (const auto& spawn : course_.timedFireballs) {
        timedFireballs_.push_back(std::max(0.0, spawn.firstDelay));
    }
    hammer_.reset(course_.hammerCenters);
    random_.seed(config_.seed);
    fireballs_.clear();
    flashes_.clear();
    jumpStart_.reset();
    clearedFireballs_.clear();
    deathSource_ = 0;
}

bool StageCombat::hasFireballCapacity() const {
    return fireballs_.size() + pendingFireballs() < config_.maxFireballs;
}

std::size_t StageCombat::pendingFireballs() const {
    std::size_t total = 0;
    for (const auto& drum : oilDrums_) {
        total += drum.pending();
    }
    return total;
}

std::optional<std::size_t> StageCombat::linkedSpawn(std::size_t drum) const {
    if (drum < course_.oilFireballSpawns.size()) {
        const auto spawn = course_.oilFireballSpawns[drum];
        if (spawn && *spawn < course_.fireballSpawns.size()) {
            return spawn;
        }
    }
    return std::nullopt;
}

bool StageCombat::allowsBlueRelease() const {
    if (hasFireballCapacity()) {
        return true;
    }
    for (std::size_t i = 0; i < oilDrums_.size(); ++i) {
        if (linkedSpawn(i)) {
            return false;
        }
    }
    return true;
}

void StageCombat::setOilLit(bool lit, std::size_t index) {
    if (index < oilDrums_.size()) {
        oilDrums_[index].setLit(lit);
    }
}

bool StageCombat::spawnFireball(const LevelGeometry& level, std::vector<GameplayEvent>& events,
                                std::size_t spawnIndex) {
    return hasFireballCapacity() && spawnReadyFireball(level, events, spawnIndex);
}

bool StageCombat::spawnReadyFireball(const LevelGeometry& level, std::vector<GameplayEvent>& events,
                                     std::size_t spawnIndex) {
    if (spawnIndex >= course_.fireballSpawns.size() || fireballs_.size() >= config_.maxFireballs) {
        return false;
    }
    const auto& spawn = course_.fireballSpawns[spawnIndex];
    const auto point = spawn.feet;
    const auto* surface = surface_collision::supportAt(level, point);
    const auto& bounds = level.playfield;
    if (!surface || point.x - 4.0 < bounds.x || point.x + 4.0 > bounds.x + bounds.width ||
        point.y - 9.0 < bounds.y || point.y > bounds.y + bounds.height) {
        return false;
    }
    const Point contact{point.x, surface->heightAt(point.x)};
    fireballs_.emplace_back(nextFireballId_, contact, spawn.direction, config_.fireball);
    events.push_back({GameplayEventType::FireballSpawned, 0, nextFireballId_++, HazardKind::Fireball,
                      DeathCause::None, contact, spawnIndex});
    return true;
}

bool StageCombat::kill(Player& player, DeathCause cause, std::vector<GameplayEvent>& events,
                       std::size_t sourceId) {
    if (!player.beginDeath(cause)) {
        return false;
    }
    deathSource_ = sourceId;
    hammer_.clearAttack();
    jumpStart_.reset();
    clearedFireballs_.clear();
    events.push_back(deathEvent(GameplayEventType::PlayerDeathStarted, cause, sourceId, player.feet()));
    return true;
}

void StageCombat::update(Player& player, BarrelHazards& barrels, const LevelGeometry& level,
                         const BarrelCourse& barrelCourse, const PlayerInput& input,
                         HazardInput hazards, double seconds, std::vector<GameplayEvent>& events,
                         bool combatEnabled, ConveyorStage* conveyors, ElevatorStage* elevators) {
    for (auto& flash : flashes_) {
        flash.remaining -= seconds;
    }
    flashes_.erase(std::remove_if(flashes_.begin(), flashes_.end(), [](const auto& flash) {
        return flash.remaining <= 0;
    }), flashes_.end());
    const Player before = player;
    if (player.state() == PlayerState::Dying || player.state() == PlayerState::Dead) {
        player.update({}, level, seconds);
        if (before.state() == PlayerState::Dying && player.state() == PlayerState::Dead) {
            events.push_back(deathEvent(GameplayEventType::PlayerDeathAnimationCompleted,
                                        player.deathCause(), deathSource_, player.feet()));
        }
        return;
    }
    if (combatEnabled) {
        const auto support = player.supportingElevator();
        if (elevators && support && elevators->riderReachedLethalBoundary(*support)) {
            kill(player, DeathCause::ElevatorBoundary, events, *support);
            return;
        }
        hammer_.advance(seconds, events);
    }
    player.update(input, level, seconds, combatEnabled && hammer_.active());
    if (!combatEnabled) {
        return;
    }
    if (player.feet().y >= level.playfield.y + level.playfield.height) {
        kill(player, DeathCause::OutOfBounds, events);
        return;
    }
    if (player.grounded() && player.fallDistance() > config_.safeFallDistance) {
        kill(player, DeathCause::Fall, events);
        return;
    }

    const bool collected = hammer_.collect(before, player, events);
    hazards.hammer.reset();
    if (hammer_.active()) {
        const auto end = hammer_.attackBox(player.feet(), player.facing());
        const auto start = collected ? end : hammer_.attackBox(before.feet(), player.facing());
        hazards.hammer = HitboxSweep{start, end};
    }
    if (before.grounded() && player.state() == PlayerState::Jumping) {
        jumpStart_ = before.feet();
        clearedFireballs_.clear();
    }

    for (std::size_t drum = 0; drum < oilDrums_.size(); ++drum) {
        const auto ready = oilDrums_[drum].advance(seconds);
        const auto spawn = linkedSpawn(drum);
        for (std::size_t i = 0; spawn && i < ready; ++i) {
            spawnReadyFireball(level, events, *spawn);
        }
    }
    for (std::size_t i = 0; i < timedFireballs_.size(); ++i) {
        auto& remaining = timedFireballs_[i];
        const auto& schedule = course_.timedFireballs[i];
        if (schedule.burningDrum && (*schedule.burningDrum >= oilDrums_.size() ||
            oilDrums_[*schedule.burningDrum].state() != OilState::Burning)) {
            continue;
        }
        remaining -= seconds;
        if (remaining <= 0.0 && spawnFireball(level, events, schedule.spawn)) {
            remaining = schedule.interval > 0.0 ? schedule.interval : std::numeric_limits<double>::infinity();
        }
    }
    if (course_.steerUsingOilState) {
        hazards.oilLit = oilDrums_.empty() || std::any_of(oilDrums_.begin(), oilDrums_.end(),
                                                        [](const OilDrum& drum) { return drum.lit(); });
    }
    hazards.allowBlue = hazards.allowBlue && allowsBlueRelease();
    const auto firstHazardEvent = events.size();
    barrels.update(level, barrelCourse, before, player, seconds, events, hazards);
    const auto endOfBarrelEvents = events.size();
    std::size_t barrelHit = 0;
    for (std::size_t i = firstHazardEvent; i < endOfBarrelEvents; ++i) {
        const auto event = events[i];
        if (event.type == GameplayEventType::BlueBarrelReachedOil && event.placementIndex &&
            *event.placementIndex < oilDrums_.size()) {
            const auto drumIndex = *event.placementIndex;
            auto& drum = oilDrums_[drumIndex];
            const auto reservedElsewhere = fireballs_.size() + pendingFireballs() - drum.pending();
            const auto limit = linkedSpawn(drumIndex) ? config_.maxFireballs : 0;
            drum.acceptBlue(event.barrelId, reservedElsewhere, limit, events, drumIndex);
        } else if (event.type == GameplayEventType::PlayerHitByBarrel) {
            barrelHit = event.barrelId;
        }
    }
    const auto fireballHit = updateFireballs(level, before, player, hazards, seconds, events);
    const auto tubHit = conveyors ? conveyors->updateTubs(before, player, hazards.hammer, oilDrums_.size(),
                                                         seconds, events) : 0;
    const auto springHit = elevators ? elevators->springs().update(level, before, player, hazards.difficulty,
                                                                   seconds, events) : 0;
    for (std::size_t i = firstHazardEvent; i < events.size(); ++i) {
        if (events[i].type == GameplayEventType::HazardDestroyedByHammer) {
            flashes_.push_back({events[i].location, config_.flashDuration});
        } else if (events[i].type == GameplayEventType::CementTubConsumed) {
            oilDrums_[*events[i].placementIndex].acceptCementTub();
        }
    }
    std::optional<std::size_t> flameHit;
    for (std::size_t i = 0; i < std::min(oilDrums_.size(), course_.oilRules.size()); ++i) {
        const auto& flame = course_.oilRules[i].lethalFlame;
        if (flame && oilDrums_[i].lit() && sweptOverlap(before.hitbox(), player.hitbox(), *flame, *flame)) {
            flameHit = i;
            break;
        }
    }
    std::optional<std::size_t> boundaryHit;
    if (elevators) {
        const auto& regions = elevators->course().lethalRegions;
        for (std::size_t i = 0; i < regions.size(); ++i) {
            if (sweptOverlap(before.hitbox(), player.hitbox(), regions[i], regions[i])) {
                boundaryHit = i;
                break;
            }
        }
    }
    const bool survived = barrelHit == 0 && fireballHit == 0 && tubHit == 0 && springHit == 0 &&
                          !flameHit && !boundaryHit;
    if (!survived) {
        events.erase(std::remove_if(events.begin() + firstHazardEvent, events.end(), [](const auto& e) {
            return e.type == GameplayEventType::PlayerJumpedOverBarrel;
        }), events.end());
        if (barrelHit != 0) {
            kill(player, DeathCause::Barrel, events, barrelHit);
        } else if (fireballHit != 0) {
            kill(player, DeathCause::Fireball, events, fireballHit);
        } else if (tubHit != 0) {
            kill(player, DeathCause::CementTub, events, tubHit);
        } else if (springHit != 0) {
            kill(player, DeathCause::Spring, events, springHit);
        } else if (flameHit) {
            kill(player, DeathCause::OilFlame, events, *flameHit);
        } else {
            kill(player, DeathCause::LethalRegion, events, *boundaryHit);
        }
    } else {
        finishJump(level, player, events);
    }
}

std::size_t StageCombat::updateFireballs(const LevelGeometry& level, const Player& before,
                                        const Player& after, const HazardInput& hazards,
                                        double seconds, std::vector<GameplayEvent>& events) {
    std::size_t hit = 0;
    auto monster = fireballs_.begin();
    while (monster != fireballs_.end()) {
        const auto old = *monster;
        monster->update(level, course_.fireballLadders, after.feet(), hazards.difficulty,
                        config_.fireball, random_, seconds);
        if (!old.interactive()) {
            ++monster;
            continue;
        }
        const auto target = monster->hitbox();
        if (hazards.hammer && sweptOverlap(hazards.hammer->before, hazards.hammer->after,
                                          old.hitbox(), target)) {
            events.push_back({GameplayEventType::HazardDestroyedByHammer, 0, monster->id(),
                              HazardKind::Fireball, DeathCause::None, monster->feet()});
            monster = fireballs_.erase(monster);
            continue;
        }
        if (sweptOverlap(before.hitbox(), after.hitbox(), old.hitbox(), target)) {
            if (hit == 0) {
                hit = monster->id();
            }
        } else if (jumpStart_ && old.state() == FireballState::Walking &&
                   monster->state() == FireballState::Walking &&
                   crossesAbove(before.feet(), after.feet(), old.hitbox(), target,
                                config_.maxFireballClearance) &&
                   onTakeoffRoute(level, *jumpStart_, old.feet(), surface_collision::defaultTolerance) &&
                   onTakeoffRoute(level, *jumpStart_, monster->feet(), surface_collision::defaultTolerance) &&
                   std::find(clearedFireballs_.begin(), clearedFireballs_.end(), monster->id()) ==
                       clearedFireballs_.end()) {
            clearedFireballs_.push_back(monster->id());
        }
        ++monster;
    }
    return hit;
}

void StageCombat::finishJump(const LevelGeometry& level, const Player& player,
                              std::vector<GameplayEvent>& events) {
    if (!jumpStart_) {
        return;
    }
    if (player.grounded() || player.state() == PlayerState::Climbing) {
        if (player.grounded() && onTakeoffRoute(level, *jumpStart_, player.feet(),
                                               surface_collision::defaultTolerance)) {
            for (const auto id : clearedFireballs_) {
                events.push_back({GameplayEventType::PlayerJumpedOverFireball, 0, id, HazardKind::Fireball});
            }
        }
        jumpStart_.reset();
        clearedFireballs_.clear();
    }
}
