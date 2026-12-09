#include "gameplay/StageGameplay.hpp"

StageGameplay::StageGameplay(PlayerConfig player, HazardConfig barrels, CombatConfig combat)
    : player_(player), barrels_(barrels), combat_(combat) {}

void StageGameplay::reset(const LevelGeometry& level, const BarrelCourse& barrels,
                          const CombatCourse& combat, const StageMarkers& markers,
                          std::vector<GameplayEvent>& events, const ConveyorCourse& conveyors) {
    conveyors_.reset(level, conveyors);
    player_.reset(level);
    barrels_.reset(barrels);
    barrels_.allowReleases(!conveyors.kong);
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
    }
    const auto& geometry = conveyors_.geometry(level);
    combat_.update(player_, barrels_, geometry, course, input, hazards, seconds, events, combatEnabled, &conveyors_);
    if (previous.deathCause() == DeathCause::None) {
        const bool survived = player_.deathCause() == DeathCause::None;
        conveyors_.finishJump(player_, survived, events);
        if (survived) {
            objectives_.update(geometry, previous, player_, seconds, events);
        }
    }
}

bool StageGameplay::startSequence(CharacterCue cue, const BarrelCourse& course) {
    if (player_.deathCause() != DeathCause::None) {
        return false;
    }
    if (const auto& kong = conveyors_.kong(); kong && cue.travel) {
        // Conveyor Kong occupies character slot zero in the existing sequence API.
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
