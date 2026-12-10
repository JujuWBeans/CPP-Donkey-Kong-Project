#include "gameplay/StageGameplay.hpp"

#include <cmath>
#include <stdexcept>

StageGameplay::StageGameplay(PlayerConfig player, HazardConfig barrels, CombatConfig combat)
    : player_(player), barrels_(barrels), combat_(combat) {}

void StageGameplay::reset(const LevelGeometry& level, const BarrelCourse& barrels,
                          const CombatCourse& combat, const StageMarkers& markers,
                          std::vector<GameplayEvent>& events, const ConveyorCourse& conveyors,
                          const ElevatorCourse& elevators, const RivetCourse& rivets, RivetReset rivetReset) {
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
    events.clear();
    events.push_back({GameplayEventType::PlayerReset});
    combat_.primeFirefoxes(geometry(level), player_, events);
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
}

bool StageGameplay::startSequence(CharacterCue cue, const BarrelCourse& course) {
    if (player_.deathCause() != DeathCause::None || rivets_.completed()) {
        return false;
    }
    const auto& kong = elevators_.kong() ? elevators_.kong() : conveyors_.kong();
    if (kong && cue.travel) {
        // Stage-specific Kong occupies character slot zero in the existing sequence API.
        const BarrelCourse actor{{{kong->feet, kong->feet, kong->direction}}};
        return objectives_.sequence().start(cue, actor, objectives_.actors());
    }
    return objectives_.sequence().start(cue, course, objectives_.actors());
}

bool StageGameplay::startRivetDefeat(KongDefeatCue cue) {
    return rivets_.completed() && rivets_.kong() && player_.deathCause() == DeathCause::None &&
           objectives_.sequence().startDefeat(cue, rivets_.kong()->feet, player_.feet(), objectives_.actors());
}

bool StageGameplay::killPlayer(DeathCause cause, std::vector<GameplayEvent>& events, std::size_t sourceId) {
    if (objectives_.sequence().started() || rivets_.completed() || !combat_.kill(player_, cause, events, sourceId)) {
        return false;
    }
    conveyors_.finishJump(player_, false, events);
    return true;
}
