#include "gameplay/ConveyorStage.hpp"

#include "gameplay/Player.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace {
using surface_collision::near;

double phase(double time, double period) {
    const double wrapped = std::fmod(time, period);
    const double positive = wrapped < 0.0 ? wrapped + period : wrapped;
    return near(positive, period, 1e-9) ? 0.0 : positive;
}

bool includes(const PlatformSurface& surface, double x) {
    return x >= surface.left.x && x <= surface.right.x;
}

double ladderTop(const Ladder& ladder, const RetractableLadderPlacement& config, double time) {
    const double length = ladder.bottomY - ladder.topY;
    const double retracted = ladder.bottomY - std::clamp(config.retractedLength, std::min(1.0, length), length);
    const double travel = retracted - ladder.topY;
    if (travel <= 0.0 || config.travelSpeed <= 0.0) {
        return config.startsExtended ? ladder.topY : retracted;
    }
    const double moving = travel / config.travelSpeed;
    const double extended = std::max(0.0, config.extendedDwell);
    const double shortened = std::max(0.0, config.retractedDwell);
    const double start = config.startsExtended ? 0.0 : extended + moving;
    const double p = phase(time + start + config.phaseOffset, extended + shortened + 2.0 * moving);
    if (p <= extended) {
        return ladder.topY;
    }
    if (p < extended + moving) {
        return ladder.topY + (p - extended) * config.travelSpeed;
    }
    if (p <= extended + moving + shortened) {
        return retracted;
    }
    return std::max(ladder.topY, retracted - (p - extended - moving - shortened) * config.travelSpeed);
}
}  // namespace

Rect CementTub::hitbox() const {
    return {feet.x - 5.0, feet.y - 6.0, 10.0, 6.0};
}

void ConveyorStage::reset(const LevelGeometry& level, const ConveyorCourse& course) {
    course_ = course;
    level_.reset();
    kong_.reset();
    tubs_.clear();
    spawnTimers_.clear();
    beltOffsets_.assign(course.belts.size(), 0.0);
    takeoff_.reset();
    cleared_.clear();
    nextId_ = 1;
    time_ = 0.0;
    if (course.belts.empty() && course.ladders.empty() && !course.kong) {
        return;
    }
    level_ = level;
    for (const auto& spawn : course.tubSpawns) {
        spawnTimers_.push_back(std::max(0.0, spawn.firstDelay));
    }
    if (course.kong && course.kong->platform < level.platforms.size()) {
        const auto& config = *course.kong;
        const auto& surface = level.platforms[config.platform];
        if (config.minX <= config.maxX && includes(surface, config.minX) && includes(surface, config.maxX)) {
            const double x = std::clamp(config.startX, config.minX, config.maxX);
            kong_ = ConveyorKong{{x, surface.heightAt(x)}};
        }
    }
    advance(0.0);
}

void ConveyorStage::advance(double seconds) {
    if (!level_) {
        return;
    }
    const double sampleTime = time_;
    time_ += seconds;
    for (std::size_t i = 0; i < course_.belts.size(); ++i) {
        const auto& belt = course_.belts[i];
        if (belt.platform >= level_->platforms.size()) {
            continue;
        }
        auto& surface = level_->platforms[belt.platform];
        if (!near(surface.left.y, surface.right.y) || surface.left.x >= surface.right.x) {
            continue;
        }
        int direction = belt.direction < 0 ? -1 : 1;
        if (belt.reverseEvery > 0.0 &&
            phase(sampleTime + belt.phaseOffset, 2.0 * belt.reverseEvery) + 1e-9 >= belt.reverseEvery) {
            direction = -direction;
        }
        surface.surfaceVelocity = belt.active ? direction * std::max(0.0, belt.speed) : 0.0;
        beltOffsets_[i] = phase(beltOffsets_[i] + surface.surfaceVelocity * seconds, 8.0);
    }
    for (const auto& motion : course_.ladders) {
        if (motion.ladder < level_->ladders.size()) {
            auto& ladder = level_->ladders[motion.ladder];
            if (ladder.complete && ladder.topY < ladder.bottomY) {
                ladder.visibleTopY = ladderTop(ladder, motion, time_);
            }
        }
    }
    if (kong_) {
        const auto& config = *course_.kong;
        const auto& surface = level_->platforms[config.platform];
        const double x = std::clamp(kong_->feet.x + surface.surfaceVelocity * seconds, config.minX, config.maxX);
        kong_->feet = {x, surface.heightAt(x)};
        if (surface.surfaceVelocity != 0.0) {
            kong_->direction = surface.surfaceVelocity < 0.0 ? -1 : 1;
        }
        const double p = config.beatEvery > 0.0 ? phase(time_ + config.phaseOffset, config.beatEvery) : 0.0;
        kong_->beating = config.beatEvery > 0.0 && p < config.beatDuration;
        kong_->alternateFist = phase(p, 0.18) >= 0.09;
    }
}

bool ConveyorStage::validTubRoute(std::size_t index) const {
    if (!level_ || index >= course_.tubRoutes.size()) {
        return false;
    }
    const auto& route = course_.tubRoutes[index].platforms;
    const PlatformSurface* previous = nullptr;
    for (const auto platform : route) {
        if (platform >= level_->platforms.size() ||
            std::none_of(course_.belts.begin(), course_.belts.end(), [platform](const auto& belt) {
                return belt.platform == platform;
            })) {
            return false;
        }
        const auto& surface = level_->platforms[platform];
        if (surface.left.x >= surface.right.x || !near(surface.left.y, surface.right.y) ||
            (previous && (previous->right.x != surface.left.x || !near(previous->right.y, surface.left.y)))) {
            return false;
        }
        previous = &surface;
    }
    return previous != nullptr;
}

bool ConveyorStage::moveTub(CementTub& tub, double seconds) const {
    const auto& route = course_.tubRoutes[tub.route].platforms;
    while (seconds > 0.0) {
        const auto& surface = level_->platforms[route[tub.section]];
        const double velocity = surface.surfaceVelocity;
        if (velocity == 0.0) {
            return true;
        }
        const bool right = velocity > 0.0;
        const double edge = right ? surface.right.x : surface.left.x;
        const double timeToEdge = (edge - tub.feet.x) / velocity;
        if (seconds < timeToEdge) {
            tub.feet.x += velocity * seconds;
            return true;
        }
        tub.feet = {edge, surface.heightAt(edge)};
        if (right ? tub.section + 1 == route.size() : tub.section == 0) {
            return false;
        }
        const auto next = right ? tub.section + 1 : tub.section - 1;
        const auto& nextSurface = level_->platforms[route[next]];
        if (nextSurface.surfaceVelocity * velocity <= 0.0) {
            return true;
        }
        tub.section = next;
        seconds -= timeToEdge;
    }
    return true;
}

void ConveyorStage::spawnTubs(const Player& before, const Player& after, double seconds,
                              std::vector<GameplayEvent>& events, int difficulty, bool manual) {
    for (std::size_t i = 0; i < spawnTimers_.size(); ++i) {
        auto& remaining = spawnTimers_[i];
        remaining -= seconds;
        const auto& spawn = course_.tubSpawns[i];
        if ((!manual && remaining > 0.0) || spawn.interval <= 0.0 || tubs_.size() >= course_.maxTubs ||
            !validTubRoute(spawn.route)) {
            continue;
        }
        const auto& route = course_.tubRoutes[spawn.route].platforms;
        const auto section = std::find(route.begin(), route.end(), spawn.platform);
        if (section == route.end()) {
            continue;
        }
        const auto& surface = level_->platforms[*section];
        if (!includes(surface, spawn.x) || surface.surfaceVelocity == 0.0 ||
            (spawn.requiredDirection != 0 && spawn.requiredDirection * surface.surfaceVelocity <= 0.0) ||
            (spawn.x == surface.left.x && surface.surfaceVelocity < 0.0) ||
            (spawn.x == surface.right.x && surface.surfaceVelocity > 0.0)) {
            continue;
        }
        const CementTub tub{nextId_, spawn.route, static_cast<std::size_t>(section - route.begin()),
                            {spawn.x, surface.heightAt(spawn.x)}};
        const auto box = tub.hitbox();
        const auto& bounds = level_->playfield;
        if (box.x < bounds.x || box.x + box.width > bounds.x + bounds.width || box.y < bounds.y ||
            box.y + box.height > bounds.y + bounds.height ||
            sweptOverlap(before.hitbox(), after.hitbox(), box, box) ||
            std::any_of(tubs_.begin(), tubs_.end(), [box](const auto& other) { return overlaps(box, other.hitbox()); })) {
            continue;
        }
        tubs_.push_back(tub);
        events.push_back({GameplayEventType::CementTubSpawned, 0, nextId_++, HazardKind::CementTub,
                          DeathCause::None, tub.feet, i});
        const auto band = std::clamp(difficulty, 1, 5) - 1;
        remaining = std::max(spawn.interval * 0.25, spawn.interval - band * spawn.difficultyIntervalReduction);
        if (manual) return;
    }
}

std::size_t ConveyorStage::updateTubs(const Player& before, const Player& after,
                                     const std::optional<HitboxSweep>& hammer, std::size_t drumCount,
                                     double seconds, std::vector<GameplayEvent>& events, bool automatic,
                                     int difficulty) {
    if (!level_) {
        return 0;
    }
    if (before.grounded() && after.state() == PlayerState::Jumping) {
        takeoff_ = before.feet();
        cleared_.clear();
    }
    std::size_t hit = 0;
    auto tub = tubs_.begin();
    while (tub != tubs_.end()) {
        const auto old = *tub;
        const bool onRoute = moveTub(*tub, seconds);
        const auto oldBox = old.hitbox();
        const auto box = tub->hitbox();
        if (hammer && sweptOverlap(hammer->before, hammer->after, oldBox, box)) {
            events.push_back({GameplayEventType::HazardDestroyedByHammer, 0, tub->id, HazardKind::CementTub,
                              DeathCause::None, tub->feet});
            cleared_.erase(std::remove(cleared_.begin(), cleared_.end(), tub->id), cleared_.end());
            tub = tubs_.erase(tub);
            continue;
        }
        if (sweptOverlap(before.hitbox(), after.hitbox(), oldBox, box)) {
            if (hit == 0) {
                hit = tub->id;
            }
        } else if (takeoff_ && crossesAbove(before.feet(), after.feet(), oldBox, box, 10.0) &&
                   onTakeoffRoute(*level_, *takeoff_, old.feet, surface_collision::defaultTolerance) &&
                   onTakeoffRoute(*level_, *takeoff_, tub->feet, surface_collision::defaultTolerance) &&
                   std::find(cleared_.begin(), cleared_.end(), tub->id) == cleared_.end()) {
            cleared_.push_back(tub->id);
        }
        const auto& destinations = course_.tubRoutes[tub->route].destinations;
        const auto terminal = std::find_if(destinations.begin(), destinations.end(), [&](const auto& destination) {
            return (!destination.oilDrum || *destination.oilDrum < drumCount) &&
                   sweptOverlap(oldBox, box, destination.region, destination.region);
        });
        if (terminal != destinations.end() && terminal->oilDrum) {
            events.push_back({GameplayEventType::CementTubConsumed, 0, tub->id, HazardKind::CementTub,
                              DeathCause::None, tub->feet, terminal->oilDrum});
            cleared_.erase(std::remove(cleared_.begin(), cleared_.end(), tub->id), cleared_.end());
        }
        if (!onRoute || terminal != destinations.end()) {
            tub = tubs_.erase(tub);
        } else {
            ++tub;
        }
    }
    if (hit == 0 && automatic) {
        spawnTubs(before, after, seconds, events, difficulty);
    }
    return hit;
}

bool ConveyorStage::spawnTubNow(const Player& player, std::vector<GameplayEvent>& events, int difficulty) {
    const auto previous = tubs_.size();
    spawnTubs(player, player, 0.0, events, difficulty, true);
    return tubs_.size() > previous;
}

void ConveyorStage::clearTubs() {
    tubs_.clear();
    takeoff_.reset();
    cleared_.clear();
}

void ConveyorStage::finishJump(const Player& player, bool survived, std::vector<GameplayEvent>& events) {
    if (!takeoff_ || (survived && !player.grounded() && player.state() != PlayerState::Climbing)) {
        return;
    }
    if (survived && player.grounded() &&
        onTakeoffRoute(*level_, *takeoff_, player.feet(), surface_collision::defaultTolerance)) {
        for (const auto id : cleared_) {
            events.push_back({GameplayEventType::PlayerJumpedOverCementTub, 0, id, HazardKind::CementTub});
        }
    }
    takeoff_.reset();
    cleared_.clear();
}
