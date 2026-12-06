#include "gameplay/StageGameplay.hpp"

StageGameplay::StageGameplay(PlayerConfig player, HazardConfig barrels, CombatConfig combat)
    : player_(player), barrels_(barrels), combat_(combat) {}

void StageGameplay::reset(const LevelGeometry& level, const BarrelCourse& barrels,
                          const CombatCourse& combat, const StageMarkers& markers,
                          std::vector<GameplayEvent>& events) {
    player_.reset(level);
    barrels_.reset(barrels);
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
    combat_.update(player_, barrels_, level, course, input, hazards, seconds, events, combatEnabled);
    if (previous.deathCause() == DeathCause::None && player_.deathCause() == DeathCause::None) {
        objectives_.update(level, previous, player_, seconds, events);
    }
}

bool StageGameplay::startSequence(CharacterCue cue, const BarrelCourse& course) {
    return player_.deathCause() == DeathCause::None &&
           objectives_.sequence().start(cue, course, objectives_.actors());
}

bool StageGameplay::killPlayer(DeathCause cause, std::vector<GameplayEvent>& events, std::size_t sourceId) {
    return !objectives_.sequence().started() && combat_.kill(player_, cause, events, sourceId);
}
