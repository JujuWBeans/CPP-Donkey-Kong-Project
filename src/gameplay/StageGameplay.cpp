#include "gameplay/StageGameplay.hpp"

StageGameplay::StageGameplay(PlayerConfig player, HazardConfig barrels, CombatConfig combat)
    : player_(player), barrels_(barrels), combat_(combat) {}

void StageGameplay::reset(const LevelGeometry& level, const BarrelCourse& barrels,
                          const CombatCourse& combat, const StageMarkers& markers,
                          std::vector<GameplayEvent>& events, const ConveyorCourse& conveyors,
                          const ElevatorCourse& elevators) {
    conveyors_.reset(level, conveyors);
    elevators_.reset(conveyors_.geometry(level), elevators);
    player_.reset(geometry(level));
    barrels_.reset(barrels);
    barrels_.allowReleases(!conveyors.kong && !elevators.kong && elevators.springs.empty());
    combat_.reset(combat, barrels);
    objectives_.reset(markers);
    events.clear();
    events.push_back({GameplayEventType::PlayerReset});
}

void StageGameplay::update(const LevelGeometry& level, const BarrelCourse& course,
                           const PlayerInput& input, HazardInput hazards, double seconds,
                           std::vector<GameplayEvent>& events, StageTickMode mode, bool combatEnabled) {
    if (mode == StageTickMode::Paused) {
        return;
    }
    auto& sequence = objectives_.sequence();
    if (mode == StageTickMode::Presentation || sequence.started()) {
        sequence.advance(seconds, events);
        return;
    }
    hazards.horizontal = input.horizontal;
    const Player previous = player_;
    if (previous.deathCause() == DeathCause::None) {
        conveyors_.advance(seconds);
        elevators_.advance(conveyors_.geometry(level), seconds);
    }
    const auto& live = geometry(level);
    combat_.update(player_, barrels_, live, course, input, hazards, seconds, events, combatEnabled,
                   &conveyors_, &elevators_);
    if (previous.deathCause() == DeathCause::None) {
        const bool survived = player_.deathCause() == DeathCause::None;
        conveyors_.finishJump(player_, survived, events);
        elevators_.springs().finishJump(live, player_, survived, events);
        if (survived) {
            objectives_.update(live, previous, player_, seconds, events);
        }
    }
}

bool StageGameplay::startSequence(CharacterCue cue, const BarrelCourse& course) {
    if (player_.deathCause() != DeathCause::None) {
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

bool StageGameplay::killPlayer(DeathCause cause, std::vector<GameplayEvent>& events, std::size_t sourceId) {
    if (objectives_.sequence().started() || !combat_.kill(player_, cause, events, sourceId)) {
        return false;
    }
    conveyors_.finishJump(player_, false, events);
    return true;
}
