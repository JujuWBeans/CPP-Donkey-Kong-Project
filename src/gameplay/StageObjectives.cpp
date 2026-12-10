#include "gameplay/StageObjectives.hpp"

#include "gameplay/BarrelHazards.hpp"
#include "gameplay/HitboxCollision.hpp"
#include "gameplay/Player.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr double reactionEnd = 0.18;
constexpr double pickupTime = 0.52;

Point lerp(Point a, Point b, double t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

bool meetsGoal(const StageGoal& goal, const LevelGeometry& level, const Player& before,
               const Player& after) {
    const Point feet = after.feet();
    const auto box = goal.region;
    if (!after.grounded() || feet.x < box.x || feet.x >= box.x + box.width ||
        feet.y < box.y || feet.y >= box.y + box.height) {
        return false;
    }
    if (goal.supportSurface) {
        if (*goal.supportSurface >= level.platforms.size()) {
            return false;
        }
        const auto& surface = level.platforms[*goal.supportSurface];
        if (!surface.active || feet.x < surface.left.x || feet.x > surface.right.x ||
            !surface_collision::near(feet.y, surface.heightAt(feet.x))) {
            return false;
        }
    }
    if (!goal.topExitLadder) {
        return true;
    }
    const auto index = *goal.topExitLadder;
    return index < level.ladders.size() && before.activeLadder() == goal.topExitLadder &&
           surface_collision::near(feet.y, level.ladders[index].topY) &&
           before.feet().y > feet.y;
}
}  // namespace

RescuePose RescueActor::pose() const {
    return std::fmod(age_, 3.2) < 2.25 ? RescuePose::Idle : RescuePose::Help;
}

bool RescueActor::alternateHelp() const {
    return std::fmod(age_, 3.2) >= 2.92;
}

Rect Collectible::hitbox() const {
    return placement.pickupRegion.value_or(
        Rect{placement.center.x - 4, placement.center.y - 4, 8, 8});
}

bool CharacterSequence::start(CharacterCue cue, const BarrelCourse& course,
                              const std::vector<RescueActor>& actors, Point player) {
    if (started() || cue.kind == CharacterSequenceKind::KongDefeat || !(cue.duration > 0.0) || !std::isfinite(cue.duration) ||
        (cue.rescueActorIndex && *cue.rescueActorIndex >= actors.size()) ||
        (cue.travel && cue.travel->throwerIndex >= course.throwers.size())) {
        return false;
    }
    playerOrigin_ = player;
    if (cue.rescueActorIndex) actorOrigin_ = actors[*cue.rescueActorIndex].feet();
    if (cue.travel) {
        origin_ = course.throwers[cue.travel->throwerIndex].feet;
        if (cue.kind == CharacterSequenceKind::KongDeparture && cue.rescueActorIndex) {
            pickup_ = cue.travel->pickupFeet.value_or(
                Point{actorOrigin_.x - cue.travel->carryOffset.x, actorOrigin_.y - cue.travel->carryOffset.y});
        }
    }
    cue_ = cue;
    return true;
}

bool CharacterSequence::startDefeat(KongDefeatCue cue, Point kong, Point player,
                                    const std::vector<RescueActor>& actors) {
    const double duration = cue.hold + cue.fall + cue.impactHold + cue.reunion;
    if (started() || cue.rescueActorIndex >= actors.size() || !std::isfinite(duration) ||
        cue.hold < 0 || cue.fall <= 0 || cue.impactHold < 0 || cue.reunion <= 0 || cue.kongLanding.y < kong.y) {
        return false;
    }
    cue_ = CharacterCue{CharacterSequenceKind::KongDefeat, duration, cue.rescueActorIndex};
    defeat_ = cue;
    origin_ = kong;
    playerOrigin_ = player;
    actorOrigin_ = actors[cue.rescueActorIndex].feet();
    return true;
}

std::optional<KongDefeatPhase> CharacterSequence::defeatPhase() const {
    if (!defeat_) return std::nullopt;
    if (elapsed_ < defeat_->hold) return KongDefeatPhase::Hold;
    if (elapsed_ < defeat_->hold + defeat_->fall) return KongDefeatPhase::Falling;
    if (elapsed_ < defeat_->hold + defeat_->fall + defeat_->impactHold) return KongDefeatPhase::Defeated;
    return KongDefeatPhase::Reunion;
}

double CharacterSequence::reunionProgress() const {
    const double elapsed = elapsed_ - defeat_->hold - defeat_->fall - defeat_->impactHold;
    return std::clamp(elapsed / (defeat_->reunion * 0.46), 0.0, 1.0);
}

std::optional<Point> CharacterSequence::reunionPlayerFeet() const {
    if (defeatPhase() == KongDefeatPhase::Reunion) {
        return lerp(playerOrigin_, defeat_->reunionMario, reunionProgress());
    }
    return std::nullopt;
}

std::optional<Point> CharacterSequence::reunionActorFeet(std::size_t index) const {
    if (defeatPhase() == KongDefeatPhase::Reunion && index == defeat_->rescueActorIndex) {
        return lerp(actorOrigin_, defeat_->reunionPauline, reunionProgress());
    }
    return std::nullopt;
}

bool CharacterSequence::reunionHeartVisible() const {
    return defeatPhase() == KongDefeatPhase::Reunion && reunionProgress() >= 1.0;
}

std::optional<RescueSignal> CharacterSequence::rescueSignal() const {
    if (!cue_ || !cue_->rescueActorIndex || cue_->kind == CharacterSequenceKind::KongDefeat) return std::nullopt;
    const double progress = elapsed_ / cue_->duration;
    if (progress < 0.12) return std::nullopt;
    if (cue_->kind == CharacterSequenceKind::FinalRescue || progress < pickupTime) return RescueSignal::Joined;
    if (progress < 0.78) return RescueSignal::Parted;
    return std::nullopt;
}

Point CharacterSequence::rescueSignalPosition() const {
    return {(actorOrigin_.x + playerOrigin_.x) * 0.5, std::min(actorOrigin_.y, playerOrigin_.y) - 21};
}

void CharacterSequence::advance(double seconds, std::vector<GameplayEvent>& events) {
    if (!cue_ || completed_) {
        return;
    }
    // Clamp the held final pose even if a caller advances by several ticks.
    elapsed_ += seconds;
    if (elapsed_ + 1e-9 >= cue_->duration) {
        elapsed_ = cue_->duration;
        completed_ = true;
        GameplayEvent event{GameplayEventType::CharacterSequenceCompleted};
        event.sequenceKind = cue_->kind;
        events.push_back(event);
    }
}

std::optional<Point> CharacterSequence::throwerFeet(std::size_t index) const {
    if (defeat_ && index == 0) {
        const double t = std::clamp((elapsed_ - defeat_->hold) / defeat_->fall, 0.0, 1.0);
        return lerp(origin_, defeat_->kongLanding, t * t);
    }
    if (!cue_ || !cue_->travel || cue_->travel->throwerIndex != index) {
        return std::nullopt;
    }
    const double progress = elapsed_ / cue_->duration;
    if (pickup_ && progress < pickupTime) {
        const double t = std::clamp((progress - reactionEnd) / (pickupTime - reactionEnd), 0.0, 1.0);
        return lerp(origin_, *pickup_, t);
    }
    const double travelStart = pickup_ ? pickupTime : reactionEnd;
    const double t = std::clamp((progress - travelStart) / (1.0 - travelStart), 0.0, 1.0);
    if (cue_->travel->exitVia) {
        const auto via = *cue_->travel->exitVia;
        if (t < 0.6) return lerp(pickup_.value_or(origin_), via, t / 0.6);
        return lerp(via, cue_->travel->destination, (t - 0.6) / 0.4);
    }
    return lerp(pickup_.value_or(origin_), cue_->travel->destination, t);
}

std::optional<Point> CharacterSequence::carriedFeet(std::size_t index) const {
    if (!cue_ || !cue_->travel || cue_->kind != CharacterSequenceKind::KongDeparture ||
        !cue_->rescueActorIndex || *cue_->rescueActorIndex != index || elapsed_ < cue_->duration * pickupTime) {
        return std::nullopt;
    }
    const auto contact = *throwerFeet(cue_->travel->throwerIndex);
    const auto offset = cue_->travel->carryOffset;
    if (cue_->travel->pickupFeet) {
        const double t = std::clamp((elapsed_ / cue_->duration - pickupTime) / 0.10, 0.0, 1.0);
        const Point initial{actorOrigin_.x - pickup_->x, actorOrigin_.y - pickup_->y};
        const auto adjusted = lerp(initial, offset, t);
        return Point{contact.x + adjusted.x, contact.y + adjusted.y};
    }
    return Point{contact.x + offset.x, contact.y + offset.y};
}

void StageObjectives::reset(const StageMarkers& markers) {
    actors_.clear();
    collectibles_.clear();
    for (const auto feet : markers.paulineAnchors) {
        actors_.emplace_back(feet);
    }
    for (const auto& placement : markers.collectibles) {
        collectibles_.push_back({placement});
    }
    goals_ = markers.goals;
    sequence_ = {};
    goalReported_ = false;
}

void StageObjectives::update(const LevelGeometry& level, const Player& before, const Player& after,
                              double seconds, std::vector<GameplayEvent>& events, bool checkGoals) {
    if (before.deathCause() != DeathCause::None || after.deathCause() != DeathCause::None) {
        return;
    }
    for (auto& actor : actors_) {
        actor.advance(seconds);
    }
    for (std::size_t i = 0; i < collectibles_.size(); ++i) {
        auto& item = collectibles_[i];
        item.flashRemaining = std::max(0.0, item.flashRemaining - seconds);
        const auto box = item.hitbox();
        if (item.available && sweptOverlap(before.hitbox(), after.hitbox(), box, box)) {
            item.available = false;
            item.flashRemaining = 0.24;
            GameplayEvent event{GameplayEventType::ItemCollected};
            event.placementIndex = i;
            event.collectibleKind = item.placement.kind;
            event.location = item.placement.center;
            events.push_back(event);
        }
    }
    if (checkGoals && !goalReported_) {
        for (std::size_t i = 0; i < goals_.size(); ++i) {
            if (meetsGoal(goals_[i], level, before, after)) {
                GameplayEvent event{GameplayEventType::StageGoalReached};
                event.placementIndex = i;
                event.location = after.feet();
                events.push_back(event);
                goalReported_ = true;
                break;
            }
        }
    }
}
