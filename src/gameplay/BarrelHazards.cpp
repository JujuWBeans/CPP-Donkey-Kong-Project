#include "gameplay/BarrelHazards.hpp"

#include "gameplay/Player.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>

namespace {
bool overlaps(Rect a, Rect b) {
    return a.x < b.x + b.width && a.x + a.width > b.x &&
           a.y < b.y + b.height && a.y + a.height > b.y;
}

bool sweepAxis(double start, double end, double low, double high, double& entry, double& exit) {
    const double change = end - start;
    if (change == 0.0) {
        return low < start && start < high;
    }
    const double t1 = (low - start) / change;
    const double t2 = (high - start) / change;
    entry = std::max(entry, std::min(t1, t2));
    exit = std::min(exit, std::max(t1, t2));
    return entry < exit;
}

bool sweptOverlap(Rect a, Rect nextA, Rect b, Rect nextB) {
    // Work in the barrel's frame. Both axes must overlap during the same time interval.
    double entry = 0.0;
    double exit = 1.0;
    return sweepAxis(a.x - b.x, nextA.x - nextB.x, -a.width, b.width, entry, exit) &&
           sweepAxis(a.y - b.y, nextA.y - nextB.y, -a.height, b.height, entry, exit);
}

bool onTakeoffRoute(const LevelGeometry& level, Point takeoff, Point contact, double tolerance) {
    const auto reached = surface_collision::followSurface(level, takeoff, contact.x, tolerance);
    return reached.x == contact.x && surface_collision::near(reached.y, contact.y, tolerance);
}

bool clearsBarrel(const LevelGeometry& level, Point takeoff, Point playerBefore, Point playerAfter,
                  const Barrel& before, const Barrel& after, const HazardConfig& config) {
    if (before.state() != BarrelState::Rolling || after.state() != BarrelState::Rolling) {
        return false;
    }
    const double start = playerBefore.x - before.contact().x;
    const double end = playerAfter.x - after.contact().x;
    if (!((start < 0 && end >= 0) || (start > 0 && end <= 0))) {
        return false;
    }
    const double t = -start / (end - start);
    const double oldClearance = before.hitbox().y - playerBefore.y;
    const double newClearance = after.hitbox().y - playerAfter.y;
    const double clearance = oldClearance + t * (newClearance - oldClearance);
    const double tolerance = config.barrel.contactTolerance;
    return clearance >= 0.0 && clearance <= config.maxJumpClearance &&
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
    thrower_.reset(config_.thrower);
    barrels_.clear();
    clearedBarrels_.clear();
    jumpStart_.reset();
    touching_ = false;
    automaticReleases_ = 0;
    lastDecision_.reset();
}

BarrelRelease BarrelHazards::nextRelease(const BarrelCourse& course, int difficulty) const {
    const auto ordinal = automaticReleases_ + 1;
    if (ordinal == 1 && course.oilDrum) {
        return {BarrelColor::Blue, BarrelTrajectory::Downward};
    }
    if (config_.blueEvery != 0 && ordinal % config_.blueEvery == 0) {
        return {BarrelColor::Blue, BarrelTrajectory::Rolling};
    }
    const auto period = difficulty >= 4 ? config_.wildEveryHigh :
                        difficulty >= 2 ? config_.wildEveryMid : config_.wildEveryLow;
    if (period != 0 && ordinal % period == 0) {
        return {BarrelColor::Wood, BarrelTrajectory::Downward};
    }
    return {};
}

bool BarrelHazards::spawn(const LevelGeometry& level, const BarrelCourse& course, BarrelRelease release,
                          std::vector<GameplayEvent>& events) {
    if (!enabled_ || barrels_.size() >= config_.maxActive) {
        return false;
    }
    const auto& placement = course.thrower;
    double drift = 0.0;
    if (release.trajectory == BarrelTrajectory::Downward) {
        const double targetY = course.oilDrum ? course.oilDrum->y + course.oilDrum->height / 2.0 : 0.0;
        if (release.color == BarrelColor::Blue && course.oilDrum && targetY > placement.releaseContact.y) {
            const double targetX = course.oilDrum->x + course.oilDrum->width / 2.0;
            const double duration = (targetY - placement.releaseContact.y) / config_.barrel.throwSpeed;
            drift = (targetX - placement.releaseContact.x) / duration;
        } else {
            // Choose the entire path at release. Player position cannot alter it.
            const int variation = static_cast<int>(throwRandom_() % 3) - 1;
            drift = variation * config_.barrel.wildDrift;
        }
    }
    barrels_.emplace_back(nextId_, placement.releaseContact, placement.direction, level,
                          config_.barrel, release, drift);
    events.push_back({GameplayEventType::BarrelSpawned, nextId_++});
    return true;
}

void BarrelHazards::update(const LevelGeometry& level, const BarrelCourse& course,
                           const Player& before, const Player& after, double seconds,
                           std::vector<GameplayEvent>& events, const HazardInput& input) {
    if (!enabled_) {
        return;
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
        }
        if (course.oilDrum && sweptOverlap(old.hitbox(), barrel.hitbox(), *course.oilDrum, *course.oilDrum)) {
            if (barrel.color() == BarrelColor::Blue) {
                events.push_back({GameplayEventType::BlueBarrelReachedOil, barrel.id()});
            }
            barrel.consume();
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

    if (input.automaticSpawn &&
        thrower_.update(barrels_.size() < config_.maxActive, config_.thrower, timingRandom_, seconds)) {
        if (spawn(level, course, nextRelease(course, input.difficulty), events)) {
            ++automaticReleases_;
        }
    }
}
