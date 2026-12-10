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
                        cause == DeathCause::ElevatorBoundary ? HazardKind::ElevatorBoundary :
                        cause == DeathCause::Firefox ? HazardKind::Firefox :
                        cause == DeathCause::Kong ? HazardKind::Kong : HazardKind::None;
    const bool runtimeId = hazard == HazardKind::Fireball || hazard == HazardKind::CementTub ||
                           hazard == HazardKind::Spring || hazard == HazardKind::ElevatorBoundary || hazard == HazardKind::Firefox;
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

void StageCombat::reset(const CombatCourse& course, const BarrelCourse& barrels, const FirefoxCourse& firefoxes) {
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
    nearKongDuringJump_ = false;
    firefoxCourse_ = firefoxes;
    firefoxRandom_.seed(firefoxes.seed);
    firefoxSpawnRandom_.seed(firefoxes.seed ^ 0x9e3779b9u);
    nextFirefox_ = std::max(0.0, firefoxes.firstDelay);
    initialFirefoxes_ = std::min(firefoxes.initialCount, firefoxes.maxActive);
    firefoxRespawns_.clear();
    firefoxSide_.reset();
    deathSource_ = 0;
}

bool StageCombat::hasFireballCapacity() const {
    return fireballs_.size() - firefoxCount() + pendingFireballs() < config_.maxFireballs;
}

std::size_t StageCombat::firefoxCount() const {
    return std::count_if(fireballs_.begin(), fireballs_.end(), [](const Fireball& enemy) {
        return enemy.kind() == FlameKind::Firefox;
    });
}

bool StageCombat::spawnFirefox(const LevelGeometry& level, const Player& before, const Player& after,
                              std::vector<GameplayEvent>& events) {
    if (firefoxCount() >= firefoxCourse_.maxActive) {
        return false;
    }
    const auto bounds = level.playfield;
    const double midpoint = firefoxCourse_.midpoint.value_or(bounds.x + bounds.width * 0.5);
    const auto opposite = after.feet().x < midpoint ? SpawnSide::Right : SpawnSide::Left;
    std::vector<std::size_t> choices;
    for (std::size_t i = 0; i < firefoxCourse_.spawns.size(); ++i) {
        const auto& spawn = firefoxCourse_.spawns[i];
        const Point p = spawn.feet;
        const Rect box{p.x - 4, p.y - 9, 8, 9};
        if (spawn.side == opposite && surface_collision::supportAt(level, p) && box.x >= bounds.x &&
            box.x + box.width <= bounds.x + bounds.width && box.y >= bounds.y && p.y <= bounds.y + bounds.height &&
            !sweptOverlap(before.hitbox(), after.hitbox(), box, box) &&
            std::none_of(fireballs_.begin(), fireballs_.end(), [box](const Fireball& other) {
                return overlaps(box, other.hitbox());
            })) {
            choices.push_back(i);
        }
    }
    if (choices.empty()) {
        return false;
    }
    const auto index = choices[std::uniform_int_distribution<std::size_t>(0, choices.size() - 1)(firefoxSpawnRandom_)];
    const auto& spawn = firefoxCourse_.spawns[index];
    const auto* surface = surface_collision::supportAt(level, spawn.feet);
    const Point feet{spawn.feet.x, surface->heightAt(spawn.feet.x)};
    fireballs_.emplace_back(nextFireballId_, feet, spawn.direction, firefoxCourse_.motion, FlameKind::Firefox);
    events.push_back({GameplayEventType::FirefoxSpawned, 0, nextFireballId_++, HazardKind::Firefox,
                      DeathCause::None, feet, index});
    firefoxSide_ = opposite;
    return true;
}

void StageCombat::primeFirefoxes(const LevelGeometry& level, const Player& player, std::vector<GameplayEvent>& events) {
    while (initialFirefoxes_ > 0 && spawnFirefox(level, player, player, events)) {
        --initialFirefoxes_;
    }
}

void StageCombat::clearEnemies() {
    fireballs_.clear();
    firefoxRespawns_.clear();
    flashes_.clear();
    clearedFireballs_.clear();
    jumpStart_.reset();
    nearKongDuringJump_ = false;
    for (auto& drum : oilDrums_) drum.clearPending();
}

void StageCombat::advanceFirefoxSpawns(const LevelGeometry& level, const Player& before, const Player& after,
                                      int difficulty, double seconds, std::vector<GameplayEvent>& events) {
    if (firefoxCourse_.spawns.empty()) {
        return;
    }
    nextFirefox_ = std::max(0.0, nextFirefox_ - seconds);
    for (auto& remaining : firefoxRespawns_) {
        remaining = std::max(0.0, remaining - seconds);
    }
    const auto ready = std::find(firefoxRespawns_.begin(), firefoxRespawns_.end(), 0.0);
    if (ready != firefoxRespawns_.end()) {
        if (spawnFirefox(level, before, after, events)) {
            firefoxRespawns_.erase(ready);
        }
    } else if (initialFirefoxes_ > 0 && firefoxCount() + firefoxRespawns_.size() < firefoxCourse_.maxActive) {
        if (spawnFirefox(level, before, after, events)) {
            --initialFirefoxes_;
        }
    } else if (nextFirefox_ == 0.0 && firefoxCourse_.interval > 0.0 &&
               firefoxCount() + firefoxRespawns_.size() < firefoxCourse_.maxActive &&
               spawnFirefox(level, before, after, events)) {
        nextFirefox_ = std::max(0.25, firefoxCourse_.interval -
            (std::clamp(difficulty, 1, 5) - 1) * firefoxCourse_.difficultyIntervalReduction);
    }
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
    if (spawnIndex >= course_.fireballSpawns.size() || fireballs_.size() - firefoxCount() >= config_.maxFireballs) {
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
    nearKongDuringJump_ = false;
    events.push_back(deathEvent(GameplayEventType::PlayerDeathStarted, cause, sourceId, player.feet()));
    return true;
}

void StageCombat::update(Player& player, BarrelHazards& barrels, const LevelGeometry& level,
                         const BarrelCourse& barrelCourse, const PlayerInput& input,
                         HazardInput hazards, double seconds, std::vector<GameplayEvent>& events,
                         bool combatEnabled, ConveyorStage* conveyors, ElevatorStage* elevators,
                         const RivetKongPlacement* kong) {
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
        nearKongDuringJump_ = false;
    }

    for (std::size_t drum = 0; drum < oilDrums_.size(); ++drum) {
        const auto ready = oilDrums_[drum].advance(seconds, hazards.automaticStageSpawns);
        const auto spawn = linkedSpawn(drum);
        for (std::size_t i = 0; spawn && i < ready; ++i) {
            spawnReadyFireball(level, events, *spawn);
        }
    }
    for (std::size_t i = 0; hazards.automaticStageSpawns && i < timedFireballs_.size(); ++i) {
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
            const auto reservedElsewhere = fireballs_.size() - firefoxCount() + pendingFireballs() - drum.pending();
            const auto limit = linkedSpawn(drumIndex) ? config_.maxFireballs : 0;
            drum.acceptBlue(event.barrelId, reservedElsewhere, limit, events, drumIndex);
        } else if (event.type == GameplayEventType::PlayerHitByBarrel) {
            barrelHit = event.barrelId;
        }
    }
    const auto fireballHit = updateFireballs(level, before, player, hazards, seconds, events);
    const auto tubHit = conveyors ? conveyors->updateTubs(before, player, hazards.hammer, oilDrums_.size(),
                                                         seconds, events, hazards.automaticStageSpawns,
                                                         hazards.difficulty) : 0;
    const auto springHit = elevators ? elevators->springs().update(level, before, player, hazards.difficulty,
                                                                   seconds, events, hazards.automaticStageSpawns) : 0;
    for (std::size_t i = firstHazardEvent; i < events.size(); ++i) {
        if (events[i].type == GameplayEventType::HazardDestroyedByHammer) {
            flashes_.push_back({events[i].location, config_.flashDuration, events[i].hazard});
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
    const bool kongHit = kong && kong->contact &&
        sweptOverlap(before.hitbox(), player.hitbox(), *kong->contact, *kong->contact);
    const bool survived = barrelHit == 0 && !fireballHit && tubHit == 0 && springHit == 0 &&
                          !flameHit && !boundaryHit && !kongHit;
    if (!survived) {
        events.erase(std::remove_if(events.begin() + firstHazardEvent, events.end(), [](const auto& e) {
            return e.type == GameplayEventType::PlayerJumpedOverBarrel;
        }), events.end());
        if (barrelHit != 0) {
            kill(player, DeathCause::Barrel, events, barrelHit);
        } else if (fireballHit) {
            kill(player, fireballHit->cause, events, fireballHit->id);
        } else if (tubHit != 0) {
            kill(player, DeathCause::CementTub, events, tubHit);
        } else if (springHit != 0) {
            kill(player, DeathCause::Spring, events, springHit);
        } else if (flameHit) {
            kill(player, DeathCause::OilFlame, events, *flameHit);
        } else if (boundaryHit) {
            kill(player, DeathCause::LethalRegion, events, *boundaryHit);
        } else {
            kill(player, DeathCause::Kong, events);
        }
    } else {
        if (kong && kong->jumpProximity && jumpStart_ && !player.grounded() &&
            sweptOverlap(before.hitbox(), player.hitbox(), *kong->jumpProximity, *kong->jumpProximity) &&
            onTakeoffRoute(level, *jumpStart_, kong->feet, surface_collision::defaultTolerance)) {
            nearKongDuringJump_ = true;
        }
        finishJump(level, player, events);
        if (hazards.automaticStageSpawns) advanceFirefoxSpawns(level, before, player, hazards.difficulty, seconds, events);
    }
}

std::optional<StageCombat::FlameHit> StageCombat::updateFireballs(const LevelGeometry& level, const Player& before,
                                        const Player& after, const HazardInput& hazards,
                                        double seconds, std::vector<GameplayEvent>& events) {
    std::optional<FlameHit> hit;
    auto monster = fireballs_.begin();
    while (monster != fireballs_.end()) {
        const auto old = *monster;
        const bool firefox = old.kind() == FlameKind::Firefox;
        const auto kind = firefox ? HazardKind::Firefox : HazardKind::Fireball;
        monster->update(level, firefox ? firefoxCourse_.ladders : course_.fireballLadders,
                        after.feet(), hazards.difficulty, firefox ? firefoxCourse_.motion : config_.fireball,
                        firefox ? firefoxRandom_ : random_, seconds);
        if (monster->state() == FireballState::Retired) {
            firefoxRespawns_.push_back(std::max(0.0, firefoxCourse_.respawnDelay) + seconds);
            monster = fireballs_.erase(monster);
            continue;
        }
        if (!old.interactive()) {
            ++monster;
            continue;
        }
        const auto target = monster->hitbox();
        if (hazards.hammer && sweptOverlap(hazards.hammer->before, hazards.hammer->after,
                                          old.hitbox(), target)) {
            events.push_back({GameplayEventType::HazardDestroyedByHammer, 0, monster->id(),
                              kind, DeathCause::None, monster->feet()});
            if (firefox) {
                firefoxRespawns_.push_back(std::max(0.0, firefoxCourse_.respawnDelay) + seconds);
            }
            clearedFireballs_.erase(std::remove_if(clearedFireballs_.begin(), clearedFireballs_.end(),
                [id = monster->id()](const auto& pending) { return pending.entityId == id; }), clearedFireballs_.end());
            monster = fireballs_.erase(monster);
            continue;
        }
        if (sweptOverlap(before.hitbox(), after.hitbox(), old.hitbox(), target)) {
            if (!hit) {
                hit = FlameHit{firefox ? DeathCause::Firefox : DeathCause::Fireball, monster->id()};
            }
        } else if (jumpStart_ && old.state() == FireballState::Walking &&
                   monster->state() == FireballState::Walking &&
                   crossesAbove(before.feet(), after.feet(), old.hitbox(), target,
                                config_.maxFireballClearance) &&
                   onTakeoffRoute(level, *jumpStart_, old.feet(), surface_collision::defaultTolerance) &&
                   onTakeoffRoute(level, *jumpStart_, monster->feet(), surface_collision::defaultTolerance) &&
                   std::none_of(clearedFireballs_.begin(), clearedFireballs_.end(), [id = monster->id()](const auto& e) {
                       return e.entityId == id;
                   })) {
            clearedFireballs_.push_back({firefox ? GameplayEventType::PlayerJumpedOverFirefox :
                GameplayEventType::PlayerJumpedOverFireball, 0, monster->id(), kind, DeathCause::None, monster->feet()});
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
            events.insert(events.end(), clearedFireballs_.begin(), clearedFireballs_.end());
            if (nearKongDuringJump_) {
                events.push_back({GameplayEventType::PlayerJumpedNearKong, 0, 0, HazardKind::Kong,
                                  DeathCause::None, player.feet()});
            }
        }
        jumpStart_.reset();
        clearedFireballs_.clear();
        nearKongDuringJump_ = false;
    }
}
