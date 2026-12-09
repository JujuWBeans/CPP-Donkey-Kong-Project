#include "gameplay/MovementLab.hpp"
#include "gameplay/StageGameplay.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
const LevelGeometry floors{
    {0, 0, 224, 256}, {48, 200},
    {{{12, 200}, {210, 200}}, {{12, 140}, {210, 140}}},
    {{50, 10, 140, 200}}
};
const BarrelCourse emptyCourse;
const HazardInput manual{0, 1, false, false};

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int count(const std::vector<GameplayEvent>& events, GameplayEventType type) {
    return static_cast<int>(std::count_if(events.begin(), events.end(),
        [type](const auto& event) { return event.type == type; }));
}

void objectivesAndLadderGoal() {
    StageGameplay stage;
    std::vector<GameplayEvent> events;
    auto level = floors;
    StageMarkers markers;
    markers.paulineAnchors = {{48, 200}, {150, 140}};
    markers.collectibles = {
        {CollectibleKind::Purse, {48, 192}},
        {CollectibleKind::Parasol, {80, 192}, Rect{45, 188, 6, 9}},
        {CollectibleKind::Hat, {47, 192}}
    };
    markers.goals = {{{42, 137, 20, 66}, 1, 0}};
    stage.reset(level, emptyCourse, {}, markers, events);
    events.clear();
    stage.update(level, emptyCourse, {}, manual, tick, events);
    check(events.size() == 3 && events[0].collectibleKind == CollectibleKind::Purse &&
          events[1].collectibleKind == CollectibleKind::Parasol && events[1].placementIndex == 1 &&
          events[1].location.x == 80 && events[2].collectibleKind == CollectibleKind::Hat,
          "typed pickups, independent custom hitboxes, and event order");
    check(stage.objectives().collectibles()[0].flashRemaining > 0 &&
          stage.objectives().actors()[0].feet().y == 200 &&
          count(events, GameplayEventType::StageGoalReached) == 0,
          "touching the rescue actor or a goal region on another surface cannot complete the stage");
    const PlayerInput up{0, -1, false};
    for (int i = 0; i < 125; ++i) {
        stage.update(level, emptyCourse, up, manual, tick, events);
    }
    check(stage.player().grounded() && stage.player().feet().y == 140 &&
          count(events, GameplayEventType::StageGoalReached) == 1 &&
          count(events, GameplayEventType::ItemCollected) == 3,
          "authored top exit emits one goal and standing on pickups emits nothing twice");
    stage.reset(level, emptyCourse, {}, markers, events);
    check(events.size() == 1 && events.front().type == GameplayEventType::PlayerReset &&
          stage.objectives().collectibles()[0].available, "reset restores pickups and clears stale events");

    level.playerSpawn = {50, 140};
    stage.reset(level, emptyCourse, {}, markers, events);
    stage.update(level, emptyCourse, {}, manual, tick, events);
    check(count(events, GameplayEventType::StageGoalReached) == 0,
          "standing on the correct surface cannot substitute for an authored ladder exit");

    markers.goals = {{{42, 137, 20, 6}, 1}};
    markers.collectibles = {{CollectibleKind::Hat, {50, 131}}};
    stage.reset(level, emptyCourse, {}, markers, events);
    events.clear();
    stage.update(level, emptyCourse, {}, manual, tick, events);
    check(events.size() == 2 && events[0].type == GameplayEventType::ItemCollected &&
          events[1].type == GameplayEventType::StageGoalReached, "pickup precedes goal on the same tick");
    stage.reset(level, emptyCourse, {}, markers, events);
    check(stage.killPlayer(DeathCause::Other, events),
          "fixture starts death in the goal region");
    stage.update(level, emptyCourse, {}, manual, tick, events);
    check(count(events, GameplayEventType::ItemCollected) == 0 &&
          count(events, GameplayEventType::StageGoalReached) == 0, "death blocks goal and pickup events");
}

void pauseSequenceAndRespawn() {
    const BarrelCourse course{{{{65, 200}, {78, 200}, 1}}, {}, {}};
    const CombatCourse combat{{}, {}, {{48, 192}}, {}};
    StageMarkers markers;
    markers.paulineAnchors = {{90, 200}};
    StageGameplay stage;
    std::vector<GameplayEvent> events;
    stage.reset(floors, course, combat, markers, events);
    stage.update(floors, course, {}, manual, tick, events);
    const auto timer = stage.combat().hammer().remaining();
    const auto throwerTime = stage.barrels().emitters().front().thrower.timeRemaining();
    stage.update(floors, course, {1}, {}, 10.0, events, StageTickMode::Paused);
    check(stage.player().feet().x == 48 && stage.combat().hammer().remaining() == timer &&
          stage.barrels().emitters().front().thrower.timeRemaining() == throwerTime &&
          stage.objectives().actors()[0].pose() == RescuePose::Idle,
          "pause freezes movement, hammer, spawning, and rescue actor pose");
    for (int i = 0; i < 150; ++i) {
        stage.update(floors, course, {}, manual, tick, events);
    }
    check(stage.objectives().actors()[0].pose() == RescuePose::Help, "rescue actor calls for help on a timer");
    check(!stage.startSequence({CharacterSequenceKind::KongDeparture, 1.0, 8, {}}, course),
          "invalid rescue actor index cannot start a sequence");
    check(stage.startSequence({CharacterSequenceKind::KongDeparture, 1.0, 0,
          SequenceTravel{0, {80, 80}, {10, -5}}}, course), "coordinator starts departure");
    const auto& seq = stage.objectives().sequence();
    check(!seq.carriedFeet(0) && seq.throwerFeet(0)->x == 65, "approach begins at the authored origin");
    stage.update(floors, course, {}, {}, 0.52, events, StageTickMode::Presentation);
    const auto pickup = seq.carriedFeet(0);
    check(pickup && pickup->x == 90 && pickup->y == 200,
          "carry starts at the rescue actor anchor without teleporting");
    stage.update(floors, course, {}, {}, 2.0, events, StageTickMode::Paused);
    check(!seq.completed(), "pause also freezes presentation");
    stage.update(floors, course, {1}, {}, 0.48, events, StageTickMode::Presentation);
    stage.update(floors, course, {1}, {}, tick, events);
    const auto departure = seq.carriedFeet(0);
    check(seq.completed() && departure && departure->x == 90 && departure->y == 75 &&
          count(events, GameplayEventType::CharacterSequenceCompleted) == 1 &&
          events.back().sequenceKind == CharacterSequenceKind::KongDeparture &&
          stage.player().feet().x == 48 && stage.barrels().barrels().empty(),
          "presentation reports one completion and neither moves the player nor releases barrels");

    stage.reset(floors, emptyCourse, {}, {}, events);
    check(stage.objectives().actors().empty() && stage.objectives().collectibles().empty() &&
          !stage.objectives().sequence().started() && !stage.combat().hammer().active(),
          "a reset can replace all optional objects with an empty course");
    check(stage.startSequence({CharacterSequenceKind::FinalRescue, 0.6, {}, {}}, emptyCourse),
          "final cue can run independently of goals, emitters, and optional actors");
    stage.update(floors, emptyCourse, {}, manual, 0.6, events, StageTickMode::Presentation);
    check(events.back().sequenceKind == CharacterSequenceKind::FinalRescue, "final rescue has its own event");
}

void labRouteAndDeath() {
    const auto& level = movementLab();
    const auto& course = movementLabBarrelCourse();
    StageGameplay stage;
    std::vector<GameplayEvent> events;
    stage.reset(level, course, movementLabCombatCourse(), movementLabMarkers(), events);
    const auto walkTo = [&](double target, int direction) {
        for (int i = 0; i < 160 && (target - stage.player().feet().x) * direction > 0; ++i) {
            stage.update(level, course, {direction}, manual, tick, events, StageTickMode::Active, false);
        }
        check(std::abs(stage.player().feet().x - target) < 1.0, "reached the intended lab X position");
    };
    const auto climbTo = [&](double target) {
        for (int i = 0; i < 110 && stage.player().feet().y > target + 0.00001; ++i) {
            stage.update(level, course, {0, -1}, manual, tick, events, StageTickMode::Active, false);
        }
        check(stage.player().grounded() && std::abs(stage.player().feet().y - target) < 0.00001,
              "confirmed ladder dismount on the declared lab surface");
    };
    walkTo(44, 1);
    climbTo(level.ladders[0].topY);
    walkTo(105, 1);
    climbTo(level.ladders[1].topY);
    walkTo(62, -1);
    check(count(events, GameplayEventType::StageGoalReached) == 1 &&
          stage.startSequence(movementLabDeparture(), course), "lab can be completed by walking and climbing");
    stage.update(level, course, {}, manual, 1.5, events);
    check(count(events, GameplayEventType::CharacterSequenceCompleted) == 1, "lab departure can finish");

    stage.reset(level, course, movementLabCombatCourse(), movementLabMarkers(), events);
    for (int i = 0; i < 170; ++i) {
        stage.update(level, course, {-1}, manual, tick, events);
    }
    check(stage.player().deathCause() == DeathCause::OutOfBounds &&
          count(events, GameplayEventType::PlayerDeathStarted) == 1 &&
          count(events, GameplayEventType::PlayerDeathAnimationCompleted) == 1,
          "continuous input does not restart play after death completes");
    stage.reset(level, course, movementLabCombatCourse(), movementLabMarkers(), events);
    check(stage.player().grounded() && stage.player().feet().x == level.playerSpawn.x &&
          stage.barrels().barrels().empty() && stage.combat().fireballs().empty() &&
          !stage.combat().oilDrums().front().lit() && events.size() == 1 &&
          events.front().type == GameplayEventType::PlayerReset, "coordinator reset clears the death and hazards");
}

void steeringUsesStageInput() {
    auto level = floors;
    level.playerSpawn = {42, 200};
    const BarrelCourse course{{{{30, 140}, {49.5, 140}, 1}}, {{0}, {}}, {}};
    HazardConfig config;
    config.seed = 1;
    StageGameplay stage({}, config, {});
    std::vector<GameplayEvent> events;
    stage.reset(level, course, {}, {}, events);
    stage.update(level, course, {-1, 0, true}, manual, tick, events);
    check(stage.barrels().spawn(level, course, {}, events), "place a rolling barrel for the steering test");
    stage.update(level, course, {1}, {0, 5, true, false}, tick, events);
    const auto& decision = stage.barrels().lastDecision();
    check(stage.player().velocity().x < 0 && decision &&
          decision->decision.reason == LadderReason::Toward,
          "stage forwards current input toward the ladder during an opposite-direction jump");
}
}  // namespace

int main() {
    try {
        objectivesAndLadderGoal();
        pauseSequenceAndRespawn();
        labRouteAndDeath();
        steeringUsesStageInput();
        std::cout << "Passed pickups, goals, pause, sequences, and lab integration.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
