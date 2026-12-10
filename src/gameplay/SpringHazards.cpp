#include "gameplay/SpringHazards.hpp"

#include "gameplay/HitboxCollision.hpp"
#include "gameplay/Player.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>

namespace {
constexpr double timeTolerance = 1e-9;

int direction(const SpringPlacement& placement) { return placement.direction < 0 ? -1 : 1; }

bool pastExit(double x, const SpringPlacement& placement) {
    return direction(placement) * (x - placement.retireX) >= -surface_collision::defaultTolerance;
}

// Exact-height contacts still use the stage's existing swept hitbox logic.
bool onRoute(const LevelGeometry& level, Point takeoff, const SpringPlacement& placement, double x) {
    return onTakeoffRoute(level, takeoff, {x, placement.origin.y}, surface_collision::defaultTolerance);
}

bool advanceSpring(Spring& spring, const SpringPlacement& placement, double seconds,
                   std::vector<GameplayEvent>& events) {
    while (spring.state == SpringState::Bouncing && seconds > 0.0) {
        const double timeToBottom = (1.0 - spring.phase) * placement.bouncePeriod;
        const double elapsed = std::min(seconds, timeToBottom);
        spring.feet.x += direction(placement) * placement.speed * elapsed;
        if (elapsed + timeTolerance < timeToBottom) {
            spring.phase += elapsed / placement.bouncePeriod;
            const double t = spring.phase;
            spring.feet.y = placement.origin.y - 4.0 * placement.bounceHeight * t * (1.0 - t);
            return true;
        }
        spring.phase = 0.0;
        spring.feet.y = placement.origin.y;
        if (placement.bounceHeight > 0.0) {
            events.push_back({GameplayEventType::SpringBounced, 0, spring.id, HazardKind::Spring,
                              DeathCause::None, spring.feet, spring.placement});
        }
        seconds -= elapsed;
        if (pastExit(spring.feet.x, placement)) {
            spring.state = SpringState::Retiring;
        }
    }
    if (spring.state == SpringState::Retiring) {
        spring.feet.y = std::min(placement.removalY, spring.feet.y + placement.retireSpeed * seconds);
    }
    return spring.feet.y < placement.removalY;
}
}  // namespace

Rect Spring::hitbox() const { return {feet.x - 3.0, feet.y - 5.0, 6.0, 5.0}; }

void SpringHazards::reset(const std::vector<SpringPlacement>& spawns, std::size_t cap, std::uint32_t seed) {
    spawns_ = spawns;
    cap_ = cap;
    seed_ = seed;
    random_.seed(seed);
    timers_.clear();
    for (const auto& placement : spawns_) {
        timers_.push_back(std::max(0.0, placement.firstDelay));
    }
    nextId_ = 1;
    takeoff_.reset();
    clearances_.clear();
    springs_.clear();
}

void SpringHazards::spawn(const LevelGeometry& level, const Player& before, const Player& after,
                          int difficulty, double seconds, std::vector<GameplayEvent>& events, bool manual) {
    for (std::size_t i = 0; i < spawns_.size(); ++i) {
        const auto& placement = spawns_[i];
        auto& timer = timers_[i];
        timer = std::max(0.0, timer - seconds);
        const double interval = placement.intervals[static_cast<std::size_t>(std::clamp(difficulty, 1, 5) - 1)];
        if ((!manual && timer > 0.0) || springs_.size() >= cap_ || !(interval > 0.0 && placement.speed > 0.0 &&
            placement.bouncePeriod > 0.0 && placement.bounceHeight >= 0.0 && placement.retireSpeed > 0.0 &&
            placement.minOffset <= placement.maxOffset && placement.removalY > placement.origin.y)) {
            continue;
        }
        const double unit = static_cast<double>(random_()) / (static_cast<double>(std::mt19937::max()) + 1.0);
        const double offset = placement.minOffset + unit * (placement.maxOffset - placement.minOffset);
        const Point point{placement.origin.x + direction(placement) * offset, placement.origin.y};
        const Spring candidate{nextId_, i, point, offset};
        const auto box = candidate.hitbox();
        const auto field = level.playfield;
        if (box.y < field.y || point.y > field.y + field.height || pastExit(point.x, placement) ||
            sweptOverlap(before.hitbox(), after.hitbox(), box, box) ||
            std::any_of(springs_.begin(), springs_.end(), [box](const auto& other) { return overlaps(box, other.hitbox()); })) {
            continue;
        }
        springs_.push_back(candidate);
        events.push_back({GameplayEventType::SpringSpawned, 0, nextId_++, HazardKind::Spring,
                          DeathCause::None, point, i});
        timer = interval;
        if (manual) return;
    }
}

std::size_t SpringHazards::update(const LevelGeometry& level, const Player& before, const Player& after,
                                  int difficulty, double seconds, std::vector<GameplayEvent>& events, bool automatic) {
    if (spawns_.empty()) {
        return 0;
    }
    if (before.grounded() && after.state() == PlayerState::Jumping) {
        // An elevator can change height during a jump. Clearances use a fixed takeoff route.
        takeoff_ = before.supportingElevator() ? std::nullopt : std::optional<Point>{before.feet()};
        clearances_.clear();
    }
    std::size_t hit = 0;
    auto spring = springs_.begin();
    while (spring != springs_.end()) {
        const auto old = *spring;
        const auto& placement = spawns_[old.placement];
        const bool active = advanceSpring(*spring, placement, seconds, events);
        const auto start = old.hitbox();
        const auto end = spring->hitbox();
        if (sweptOverlap(before.hitbox(), after.hitbox(), start, end)) {
            if (hit == 0) {
                hit = old.id;
            }
        } else if (takeoff_ && old.state == SpringState::Bouncing && spring->state == SpringState::Bouncing &&
                   crossesAbove(before.feet(), after.feet(), start, end, placement.maxJumpClearance) &&
                   onRoute(level, *takeoff_, placement, old.feet.x) && onRoute(level, *takeoff_, placement, spring->feet.x) &&
                   std::none_of(clearances_.begin(), clearances_.end(), [id = old.id](const auto& event) {
                       return event.entityId == id;
                   })) {
            clearances_.push_back({GameplayEventType::PlayerJumpedOverSpring, 0, old.id, HazardKind::Spring,
                                   DeathCause::None, spring->feet, old.placement});
        }
        if (!active) {
            events.push_back({GameplayEventType::SpringRemoved, 0, old.id, HazardKind::Spring,
                              DeathCause::None, spring->feet, old.placement});
            spring = springs_.erase(spring);
        } else {
            ++spring;
        }
    }
    if (hit == 0 && automatic) {
        spawn(level, before, after, difficulty, seconds, events);
    }
    return hit;
}

bool SpringHazards::spawnNow(const LevelGeometry& level, const Player& player, int difficulty,
                             std::vector<GameplayEvent>& events) {
    const auto previous = springs_.size();
    spawn(level, player, player, difficulty, 0.0, events, true);
    return springs_.size() > previous;
}

void SpringHazards::clearActive() {
    springs_.clear();
    takeoff_.reset();
    clearances_.clear();
}

void SpringHazards::finishJump(const LevelGeometry& level, const Player& player, bool survived,
                               std::vector<GameplayEvent>& events) {
    if (!takeoff_ || (survived && !player.grounded() && player.state() != PlayerState::Climbing)) {
        return;
    }
    if (survived && player.grounded() && !player.supportingElevator() &&
        onTakeoffRoute(level, *takeoff_, player.feet(), surface_collision::defaultTolerance)) {
        events.insert(events.end(), clearances_.begin(), clearances_.end());
    }
    takeoff_.reset();
    clearances_.clear();
}
