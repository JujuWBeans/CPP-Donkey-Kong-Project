#include "gameplay/BarrelHazards.hpp"

#include "gameplay/Player.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace {
bool clearsBarrel(const LevelGeometry& level, Point takeoff, Point playerBefore, Point playerAfter,
                  const Barrel& before, const Barrel& after, const HazardConfig& config) {
    if (before.state() != BarrelState::Rolling || after.state() != BarrelState::Rolling) {
        return false;
    }
    const double tolerance = config.barrel.contactTolerance;
    return crossesAbove(playerBefore, playerAfter, before.hitbox(), after.hitbox(), config.maxJumpClearance) &&
           onTakeoffRoute(level, takeoff, before.contact(), tolerance) &&
           onTakeoffRoute(level, takeoff, after.contact(), tolerance);
}
}  // namespace

BarrelHazards::BarrelHazards(HazardConfig config) : config_(config) {
    reset();
}

void BarrelHazards::setEnabled(bool enabled) {
    if (enabled_ != enabled) {
        enabled_ = enabled;
        reset();
    }
}

void BarrelHazards::reset() {
    random_.seed(config_.seed);
    timingRandom_.seed(config_.seed ^ 0x51e341u);
    throwRandom_.seed(config_.seed ^ 0x719a2du);
    for (auto& emitter : emitters_) {
        emitter.thrower.reset(config_.thrower);
        emitter.releases = 0;
    }
    barrels_.clear();
    clearedBarrels_.clear();
    jumpStart_.reset();
    touching_ = false;
    lastDecision_.reset();
    tickDecisions_.clear();
}

void BarrelHazards::reset(const BarrelCourse& course) {
    emitters_.resize(course.throwers.size());
    reset();
}

BarrelRelease BarrelHazards::nextRelease(const BarrelCourse& course, int difficulty, bool allowBlue,
                                         std::size_t index) const {
    if (index >= course.throwers.size()) {
        return {};
    }
    const auto ordinal = index < emitters_.size() ? emitters_[index].releases + 1 : 1;
    const auto target = course.throwers[index].openingOilDrum;
    if (allowBlue && ordinal == 1 && target && *target < course.oilDrums.size()) {
        return {BarrelColor::Blue, BarrelTrajectory::Downward};
    }
    if (config_.blueEvery != 0 && ordinal % config_.blueEvery == 0) {
        return allowBlue ? BarrelRelease{BarrelColor::Blue, BarrelTrajectory::Rolling} : BarrelRelease{};
    }
    const auto period = difficulty >= 4 ? config_.wildEveryHigh :
                        difficulty >= 2 ? config_.wildEveryMid : config_.wildEveryLow;
    if (period != 0 && ordinal % period == 0) {
        return {BarrelColor::Wood, BarrelTrajectory::Downward};
    }
    return {};
}

bool BarrelHazards::spawn(const LevelGeometry& level, const BarrelCourse& course, BarrelRelease release,
                          std::vector<GameplayEvent>& events, std::size_t index) {
    if (index >= course.throwers.size()) {
        return false;
    }
    const auto& placement = course.throwers[index];
    const auto target = placement.openingOilDrum;
    const Rect* oil = target && *target < course.oilDrums.size() ? &course.oilDrums[*target] : nullptr;
    return releaseAt(level, placement.releaseContact, placement.direction, release, oil, index, events);
}

bool BarrelHazards::spawnAt(const LevelGeometry& level, Point contact, int direction, BarrelRelease release,
                            std::vector<GameplayEvent>& events) {
    return releaseAt(level, contact, direction, release, nullptr, std::nullopt, events);
}

std::size_t BarrelHazards::occupiedSlots() const {
    return barrels_.size() + std::count_if(emitters_.begin(), emitters_.end(),
        [](const BarrelEmitter& emitter) { return emitter.thrower.hasReservation(); });
}

std::optional<double> BarrelHazards::releaseEstimate() const {
    if (!enabled_ || !releasesAllowed_ || emitters_.empty()) return std::nullopt;
    const auto best = std::min_element(emitters_.begin(), emitters_.end(),
        [this](const BarrelEmitter& a, const BarrelEmitter& b) {
            return a.thrower.timeToRelease(config_.thrower) < b.thrower.timeToRelease(config_.thrower);
        });
    return best->thrower.timeToRelease(config_.thrower);
}

bool BarrelHazards::releaseAt(const LevelGeometry& level, Point contact, int direction, BarrelRelease release,
                              const Rect* oil, std::optional<std::size_t> emitter,
                              std::vector<GameplayEvent>& events) {
    if (!enabled_ || !releasesAllowed_ || occupiedSlots() >= config_.maxActive) {
        return false;
    }
    double drift = 0.0;
    if (release.trajectory == BarrelTrajectory::Downward) {
        const double targetY = oil ? oil->y + oil->height / 2.0 : 0.0;
        if (release.color == BarrelColor::Blue && oil && targetY > contact.y) {
            const double targetX = oil->x + oil->width / 2.0;
            const double duration = (targetY - contact.y) / config_.barrel.throwSpeed;
            drift = (targetX - contact.x) / duration;
        } else {
            // Choose the entire path at release. Player position cannot alter it.
            const int variation = static_cast<int>(throwRandom_() % 3) - 1;
            drift = variation * config_.barrel.wildDrift;
        }
    }
    barrels_.emplace_back(nextId_, contact, direction, level, config_.barrel, release, drift);
    events.push_back({GameplayEventType::BarrelSpawned, nextId_++, 0, HazardKind::Barrel,
                      DeathCause::None, contact, emitter});
    events.back().specialRelease = release.color == BarrelColor::Blue ||
                                   release.trajectory == BarrelTrajectory::Downward;
    return true;
}

void BarrelHazards::update(const LevelGeometry& level, const BarrelCourse& course,
                           const Player& before, const Player& after, double seconds,
                           std::vector<GameplayEvent>& events, const HazardInput& input) {
    tickDecisions_.clear();
    if (!enabled_) {
        return;
    }
    // First use is allowed without a reset for callers simulating a single course.
    const auto previouslyPlaced = emitters_.size();
    emitters_.resize(course.throwers.size());
    for (std::size_t i = previouslyPlaced; i < emitters_.size(); ++i) {
        emitters_[i].thrower.reset(config_.thrower);
    }
    if (before.grounded() && after.state() == PlayerState::Jumping) {
        jumpStart_ = before.feet();
        clearedBarrels_.clear();
    }

    bool overlapsAtEnd = false;
    std::size_t hitId = 0;
    const SteeringInput steering{after.feet(), input.horizontal, input.difficulty, input.oilLit};
    for (auto& barrel : barrels_) {
        const Barrel old = barrel;
        if (const auto decision = barrel.update(level, course.routing, config_.barrel, random_,
                                                seconds, steering)) {
            lastDecision_ = BarrelDecisionTrace{barrel.id(), *decision};
            tickDecisions_.push_back(*lastDecision_);
        }
        const auto drum = std::find_if(course.oilDrums.begin(), course.oilDrums.end(), [&](Rect box) {
            return sweptOverlap(old.hitbox(), barrel.hitbox(), box, box);
        });
        if (drum != course.oilDrums.end()) {
            if (barrel.color() == BarrelColor::Blue) {
                events.push_back({GameplayEventType::BlueBarrelReachedOil, barrel.id(), 0, HazardKind::Barrel,
                                  DeathCause::None, barrel.contact(),
                                  static_cast<std::size_t>(drum - course.oilDrums.begin())});
            } else {
                events.push_back({GameplayEventType::BarrelConsumedByOil, barrel.id(), 0, HazardKind::Barrel,
                                  DeathCause::None, barrel.contact(),
                                  static_cast<std::size_t>(drum - course.oilDrums.begin())});
            }
            barrel.consume();
            clearedBarrels_.erase(std::remove(clearedBarrels_.begin(), clearedBarrels_.end(), barrel.id()),
                                  clearedBarrels_.end());
            continue;
        }
        if (input.hammer && sweptOverlap(input.hammer->before, input.hammer->after,
                                         old.hitbox(), barrel.hitbox())) {
            events.push_back({GameplayEventType::HazardDestroyedByHammer, barrel.id(), 0,
                              HazardKind::Barrel, DeathCause::None, barrel.contact()});
            events.back().blueBarrel = barrel.color() == BarrelColor::Blue;
            barrel.consume();
            clearedBarrels_.erase(std::remove(clearedBarrels_.begin(), clearedBarrels_.end(), barrel.id()),
                                  clearedBarrels_.end());
            continue;
        }
        const bool endContact = overlaps(after.hitbox(), barrel.hitbox());
        overlapsAtEnd = overlapsAtEnd || endContact;
        if (endContact || sweptOverlap(before.hitbox(), after.hitbox(), old.hitbox(), barrel.hitbox())) {
            if (hitId == 0) {
                hitId = barrel.id();
            }
        } else if (jumpStart_ && clearsBarrel(level, *jumpStart_, before.feet(), after.feet(),
                                              old, barrel, config_) &&
                   std::find(clearedBarrels_.begin(), clearedBarrels_.end(), barrel.id()) ==
                       clearedBarrels_.end()) {
            clearedBarrels_.push_back(barrel.id());
        }
    }
    if (hitId != 0 && !touching_) {
        events.push_back({GameplayEventType::PlayerHitByBarrel, hitId});
    }
    touching_ = overlapsAtEnd;
    if (hitId != 0 || after.state() == PlayerState::Climbing) {
        jumpStart_.reset();
        clearedBarrels_.clear();
    } else if (jumpStart_ && after.grounded()) {
        if (onTakeoffRoute(level, *jumpStart_, after.feet(), config_.barrel.contactTolerance)) {
            for (const auto id : clearedBarrels_) {
                events.push_back({GameplayEventType::PlayerJumpedOverBarrel, id});
            }
        }
        jumpStart_.reset();
        clearedBarrels_.clear();
    }

    barrels_.erase(std::remove_if(barrels_.begin(), barrels_.end(), [](const Barrel& barrel) {
        return barrel.state() == BarrelState::Inactive;
    }), barrels_.end());

    if (input.automaticSpawn && releasesAllowed_) {
        const double suppliedBonus = input.remainingBonusFraction.value_or(1.0);
        const double bonus = std::isfinite(suppliedBonus) ? std::clamp(suppliedBonus, 0.0, 1.0) : 1.0;
        // Approximate pacing until the coordinator supplies its authoritative bonus.
        const double intervalScale = 1.0 - 0.075 * (std::clamp(input.difficulty, 1, 5) - 1) +
            0.7 * std::max(0.0, 0.5 - bonus);
        for (std::size_t i = 0; i < emitters_.size(); ++i) {
            auto& emitter = emitters_[i];
            const bool capacity = emitter.thrower.hasReservation() || (bonus > 0 && occupiedSlots() < config_.maxActive);
            if (emitter.thrower.update(capacity, config_.thrower, timingRandom_, seconds, intervalScale) &&
                spawn(level, course, nextRelease(course, input.difficulty, input.allowBlue, i), events, i)) {
                ++emitter.releases;
            }
        }
    }
}
