#include "gameplay/RivetStage.hpp"

#include "gameplay/HitboxCollision.hpp"
#include "gameplay/Player.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
constexpr double tolerance = surface_collision::defaultTolerance;

bool inside(Rect box, Point point) {
    return point.x >= box.x && point.x <= box.x + box.width &&
           point.y >= box.y && point.y <= box.y + box.height;
}

bool over(const PlatformSurface& surface, double x) { return x >= surface.left.x && x <= surface.right.x; }
}  // namespace

void RivetStage::reset(const LevelGeometry& level, const RivetCourse& course, RivetReset resetMode) {
    auto previous = resetMode == RivetReset::PreserveRemoved && !completed_ ? rivets_ : std::vector<Rivet>{};
    course_ = course;
    if (!course_.rivets.empty() || !course_.collapseSurfaces.empty()) {
        live_.emplace(level);
    } else {
        live_.reset();
    }
    rivets_.clear();
    for (std::size_t i = 0; i < course_.rivets.size(); ++i) {
        const auto& placement = course_.rivets[i];
        if (placement.platform >= level.platforms.size()) {
            throw std::invalid_argument("A rivet names a missing platform");
        }
        const auto& surface = level.platforms[placement.platform];
        if (!surface.active || surface.elevator || surface.right.x <= surface.left.x ||
            !surface_collision::near(surface.left.y, surface.right.y) ||
            std::any_of(rivets_.begin(), rivets_.end(), [&](const Rivet& r) { return r.platform == placement.platform; })) {
            throw std::invalid_argument("Each rivet needs its own active, flat platform segment");
        }
        const Rect region = placement.interaction.value_or(
            Rect{surface.left.x, surface.left.y - 2, surface.right.x - surface.left.x, 4});
        if (!(region.width > 0 && region.height > 0 && region.x < surface.right.x &&
              region.x + region.width > surface.left.x && region.y <= surface.left.y &&
              region.y + region.height >= surface.left.y)) {
            throw std::invalid_argument("A rivet interaction region must reach its platform top");
        }
        for (const auto& other : level.platforms) {
            if (&other != &surface && other.active && !other.elevator &&
                other.left.x < surface.right.x && other.right.x > surface.left.x &&
                surface_collision::near(other.left.y, surface.left.y) &&
                surface_collision::near(other.right.y, surface.left.y)) {
                throw std::invalid_argument("Another platform covers a rivet gap");
            }
        }
        const bool present = i >= previous.size() || previous[i].platform != placement.platform || previous[i].present;
        rivets_.push_back({i, placement.platform, region, placement.required, present});
    }
    armed_.reset();
    jumpStart_.reset();
    completed_ = false;
    collapsed_ = false;
    age_ = 0.0;
    kong_.reset();
    if (course_.kong) {
        kong_ = StageKong{course_.kong->feet, course_.kong->direction};
    }
    sync(level);
}

void RivetStage::sync(const LevelGeometry& level) {
    if (!live_) {
        return;
    }
    if (level.platforms.size() != live_->platforms.size()) {
        throw std::invalid_argument("Rivet platform count changed without a stage reset");
    }
    // Stage placement order and count stay fixed during the attempt.
    std::copy(level.platforms.begin(), level.platforms.end(), live_->platforms.begin());
    live_->ladders = level.ladders;
    for (const auto& rivet : rivets_) {
        if (!rivet.present) {
            live_->platforms[rivet.platform].active = false;
        }
    }
    if (collapsed_) {
        collapse();
    }
}

std::size_t RivetStage::removed() const {
    return std::count_if(rivets_.begin(), rivets_.end(), [](const auto& rivet) { return !rivet.present; });
}

std::size_t RivetStage::requiredRemaining() const {
    return std::count_if(rivets_.begin(), rivets_.end(), [](const auto& rivet) { return rivet.required && rivet.present; });
}

void RivetStage::remove(Rivet& rivet, std::vector<GameplayEvent>& events) {
    auto& surface = live_->platforms[rivet.platform];
    const Point center{(surface.left.x + surface.right.x) * 0.5, surface.left.y};
    rivet.present = false;
    rivet.flash = 0.22;
    surface.active = false;
    armed_.reset();
    events.push_back({GameplayEventType::RivetRemoved, 0, rivet.id, HazardKind::None,
                      DeathCause::None, center, rivet.id});
    if (rivet.required && requiredRemaining() == 0) {
        completed_ = true;
        events.push_back({GameplayEventType::RequiredRivetsCleared, 0, rivet.id, HazardKind::None,
                          DeathCause::None, center, rivet.id});
    }
}

void RivetStage::update(const Player& before, const Player& after, double seconds, std::vector<GameplayEvent>& events) {
    if (completed_) {
        return;
    }
    age_ += seconds;
    if (kong_) {
        const double phase = std::fmod(age_, 3.5);
        kong_->beating = phase < 0.55;
        kong_->alternateFist = std::fmod(phase, 0.18) >= 0.09;
    }
    advanceEffects(seconds);
    if (rivets_.empty()) {
        return;
    }
    if (before.grounded() && after.state() == PlayerState::Jumping && !before.supportingElevator()) {
        jumpStart_ = before.feet();
    }
    const bool grounded = after.grounded() && !after.supportingElevator();
    const bool landed = grounded && jumpStart_.has_value();
    const Point from = landed ? *jumpStart_ : before.feet();
    const Point to = after.feet();
    if (grounded || after.state() == PlayerState::Climbing) {
        jumpStart_.reset();
    }
    if (!grounded) {
        if (!jumpStart_) {
            armed_.reset();
        }
        return;
    }
    if (armed_) {
        auto& rivet = rivets_[*armed_];
        const auto& surface = live_->platforms[rivet.platform];
        if (over(surface, to.x) && surface_collision::near(to.y, surface.left.y)) {
            return;
        }
        if (onTakeoffRoute(*live_, from, to, tolerance) && from.x != to.x) {
            remove(rivet, events);
            return;
        }
        armed_.reset();
    }
    for (const auto& rivet : rivets_) {
        const auto& surface = live_->platforms[rivet.platform];
        if (rivet.present && over(surface, to.x) && inside(rivet.interaction, to) &&
            surface_collision::near(to.y, surface.left.y)) {
            armed_ = rivet.id;
            return;
        }
    }
    if ((!before.grounded() && !landed) || !onTakeoffRoute(*live_, from, to, tolerance)) {
        return;
    }
    // A complete crossing in one tick or jump can consume only the first encountered rivet.
    Rivet* first = nullptr;
    for (auto& rivet : rivets_) {
        const auto& surface = live_->platforms[rivet.platform];
        if (rivet.present && std::min(from.x, to.x) <= surface.left.x && std::max(from.x, to.x) >= surface.right.x &&
            onTakeoffRoute(*live_, from, {surface.left.x, surface.left.y}, tolerance) &&
            (!first || std::abs(from.x - surface.left.x) < std::abs(from.x - live_->platforms[first->platform].left.x))) {
            first = &rivet;
        }
    }
    if (first) {
        remove(*first, events);
    }
}

void RivetStage::advanceEffects(double seconds) {
    for (auto& rivet : rivets_) {
        rivet.flash = std::max(0.0, rivet.flash - seconds);
    }
}

void RivetStage::collapse() {
    if (live_) {
        collapsed_ = true;
        for (const auto index : course_.collapseSurfaces) {
            if (index < live_->platforms.size() && !live_->platforms[index].elevator) {
                live_->platforms[index].active = false;
            }
        }
    }
}
