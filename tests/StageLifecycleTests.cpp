#include "audio/AudioDirector.hpp"
#include "gameplay/ConveyorLab.hpp"
#include "gameplay/ElevatorLab.hpp"
#include "gameplay/MovementLab.hpp"
#include "gameplay/RivetLab.hpp"
#include "gameplay/StageValidation.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
constexpr double tick = 1.0 / 60.0;
using Event = GameplayEventType;

void check(bool condition, const char* description) {
    if (!condition) throw std::runtime_error(description);
}

void expectValid(const std::vector<std::string>& issues) {
    for (const auto& issue : issues) std::cerr << issue << '\n';
    check(issues.empty(), "a valid authored configuration failed preflight");
}

void configurationPreflight() {
    const auto& conveyor = conveyorLab();
    const auto& elevator = elevatorLab();
    const auto& rivet = rivetLab();
    expectValid(validateStageConfiguration(movementLab(), movementLabBarrelCourse(),
                                          movementLabCombatCourse(), movementLabMarkers()));
    expectValid(validateStageConfiguration(conveyor.geometry, conveyor.barrels, conveyor.combat,
                                          conveyor.markers, conveyor.conveyors));
    expectValid(validateStageConfiguration(elevator.geometry, elevator.barrels, elevator.combat,
                                          elevator.markers, {}, elevator.elevators));
    expectValid(validateStageConfiguration(rivet.geometry, rivet.barrels, rivet.combat,
                                          rivet.markers, {}, {}, rivet.course));
    expectValid(validateStageConfiguration(movementLab(), {}, {}, {}));

    auto level = conveyor.geometry;
    auto combat = conveyor.combat;
    auto markers = conveyor.markers;
    auto courses = conveyor.conveyors;
    auto lifts = elevator.elevators;
    RivetCourse broken;
    level.playerSpawn.y -= 20;
    level.ladders.front().topY -= 2;
    combat.fireballSpawns.front().feet.y -= 2;
    combat.timedFireballs.front().spawn = combat.fireballSpawns.size();
    markers.goals.front().region.x = 210;
    markers.collectibles.front().center = {8, 20};
    courses.belts.push_back(courses.belts.front());
    courses.tubRoutes.front().platforms = {0, 2};
    lifts.shafts.front().spacing = 1;
    broken.rivets = {{level.platforms.size()}};
    const auto issues = validateStageConfiguration(level, conveyor.barrels, combat, markers, courses, lifts, broken);
    for (const std::string_view field : {"playerSpawn", "ladders[0]", "goals[0]", "collectibles[0]",
                                         "fireballSpawns[0]", "timedFireballs[0]", "belts[4]",
                                         "tubRoutes[0]", "elevatorShafts[0]", "rivets"}) {
        check(std::any_of(issues.begin(), issues.end(), [field](const auto& issue) {
            return issue.compare(0, field.size(), field) == 0;
        }), field.data());
    }
    level.playfield.width = 2;
    check(!validateStageConfiguration(level, {}, {}, {}).empty(), "bad playfield is diagnosed before runtime");
}

struct RecordingAudio final : AudioOutput {
    std::vector<Music> tracks;
    Music selected = Music::Silent;
    void play(SoundEffect) override {}
    void clearEffects() override {}
    void setPaused(bool) override {}
    void selectMusic(Music music) override { selected = music; tracks.push_back(music); }
};

struct Attempt {
    StageGameplay stage;
    RecordingAudio output;
    AudioDirector audio{output};
    const LevelGeometry* level = nullptr;
    const BarrelCourse* course = nullptr;
    std::vector<GameplayEvent> batch;
    std::vector<GameplayEvent> history;
    std::uint64_t revision = 0;
    HazardInput hazards{0, 1, false, false};

    void ingest(double seconds) {
        audio.consume(++revision, seconds, AudioFrame::observe(stage), batch);
        history.insert(history.end(), batch.begin(), batch.end());
    }

    void reset(Music music, const LevelGeometry& geometry, const BarrelCourse& barrels,
               const CombatCourse& combat, const StageMarkers& markers, const ConveyorCourse& conveyors = {},
               const ElevatorCourse& lifts = {}, const RivetCourse& rivets = {}) {
        level = &geometry;
        course = &barrels;
        history.clear();
        stage.reset(*level, *course, combat, markers, batch, conveyors, lifts, rivets);
        audio.beginStage(music, AudioFrame::observe(stage));
        ingest(0);
        check(count(Event::PlayerReset) == 1 && !stage.objectives().sequence().started() &&
              !stage.combat().hammer().active() && stage.player().deathCause() == DeathCause::None,
              "a load publishes one fresh reset and clears sequence, death and hammer state");
    }

    void step(int count = 1, PlayerInput input = {}, StageTickMode mode = StageTickMode::Active) {
        for (int i = 0; i < count; ++i) {
            batch.clear();
            stage.update(*level, *course, input, hazards, tick, batch, mode);
            ingest(tick);
            input.jumpPressed = false;
        }
    }

    int count(Event type) const {
        return static_cast<int>(std::count_if(history.begin(), history.end(), [type](const auto& event) {
            return event.type == type;
        }));
    }
};

void elevatorRouteWithLiveHazards() {
    const auto& layout = elevatorLab();
    Attempt attempt;
    attempt.reset(Music::Elevator, layout.geometry, layout.barrels, layout.combat,
                  layout.markers, {}, layout.elevators);
    const auto walkTo = [&](double x) {
        const int direction = x > attempt.stage.player().feet().x ? 1 : -1;
        for (int i = 0; i < 70 && direction * (x - attempt.stage.player().feet().x) > 0.5; ++i) {
            attempt.step(1, {direction});
        }
    };
    const auto climbTo = [&](double y) {
        for (int i = 0; i < 90 && (!attempt.stage.player().grounded() || attempt.stage.player().feet().y != y); ++i) {
            attempt.step(1, {0, -1});
        }
    };
    attempt.step(28, {1, 0, true});
    check(attempt.stage.player().supportingElevator() == 0, "opening jump boards the rising lift");
    attempt.step(8, {1});
    attempt.step(26, {1, 0, true});
    attempt.step(104);  // Wait on the center ledge for the first spring to drop past the ladder.
    walkTo(122);
    climbTo(137);
    check(attempt.stage.player().grounded() && attempt.stage.player().feet().y == 137,
          "center ladder dismounts above the spring retirement lane");
    walkTo(137);
    attempt.step(35, {1, 0, true});
    walkTo(181);
    climbTo(113);
    walkTo(198);
    climbTo(81);
    check(attempt.count(Event::SpringSpawned) > 0 && attempt.count(Event::FireballSpawned) == 1 &&
          attempt.count(Event::PlayerDeathStarted) == 0 && attempt.count(Event::StageGoalReached) == 1,
          "timed traversal crosses the elevator fixture with springs and fireballs active");
    check(attempt.stage.startSequence(layout.departure, layout.barrels), "elevator clears with ordinary departure");
    attempt.step(120, {}, StageTickMode::Presentation);
    check(attempt.count(Event::CharacterSequenceCompleted) == 1 && attempt.output.selected == Music::StageClear,
          "elevator departure completes without restarting the stage loop");
}

void topologyAndClockGuards() {
    const auto& elevator = elevatorLab();
    ElevatorStage lifts;
    lifts.reset(elevator.geometry, elevator.elevators);
    auto shorter = elevator.geometry;
    shorter.platforms.pop_back();
    bool liftRejected = false;
    try { lifts.advance(shorter, tick); }
    catch (const std::invalid_argument&) { liftRejected = true; }
    check(liftRejected, "a shorter base geometry cannot overread the lift input");

    const auto& rivet = rivetLab();
    RivetStage bridges;
    bridges.reset(rivet.geometry, rivet.course, RivetReset::RestoreAll);
    auto longer = rivet.geometry;
    longer.platforms.push_back(longer.platforms.front());
    bool rivetRejected = false;
    try { bridges.sync(longer); }
    catch (const std::invalid_argument&) { rivetRejected = true; }
    check(rivetRejected, "a longer base geometry cannot overwrite the live rivet geometry");
    bridges.sync(rivet.geometry);
    lifts.advance(elevator.geometry, tick);

    StageGameplay stage;
    std::vector<GameplayEvent> events;
    stage.reset(elevator.geometry, elevator.barrels, elevator.combat, elevator.markers, events, {}, elevator.elevators);
    const auto phase = stage.elevators().platforms().front().phaseDistance;
    events.clear();
    for (double invalid : {0.0, -tick, std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()}) {
        stage.update(elevator.geometry, elevator.barrels, {1, 0, true}, {}, invalid, events);
    }
    check(stage.player().grounded() && stage.elevators().platforms().front().phaseDistance == phase && events.empty(),
          "invalid clock values leave the attempt unchanged");

    auto ladderLevel = movementLab();
    ladderLevel.playerSpawn.x = ladderLevel.ladders.front().centerX;
    stage.reset(ladderLevel, {}, {}, {}, events);
    stage.update(ladderLevel, {}, {0, -1}, {}, tick, events);
    check(stage.player().activeLadder().has_value(), "the player holds a live ladder index");
    ladderLevel.ladders.clear();
    try {
        stage.update(ladderLevel, {}, {0, -1}, {}, tick, events);
        check(false, "a removed ladder must be rejected before the rider dereferences its index");
    } catch (const std::invalid_argument&) {
        check(stage.player().activeLadder().has_value(), "rejected geometry leaves the rider unchanged");
    }
}

void repeatedLifecycle(int cycles) {
    Attempt attempt;
    const auto& conveyor = conveyorLab();
    const auto& elevator = elevatorLab();
    const auto& rivet = rivetLab();
    const auto& barrels = movementLabBarrelCourse();
    auto hammerStart = movementLab();
    hammerStart.playerSpawn = {122, 224};  // Isolate collection before forcing a lethal outcome.
    const BarrelCourse emptyBarrels;
    for (int cycle = 0; cycle < cycles; ++cycle) {
        attempt.reset(Music::Girders, hammerStart, barrels, movementLabCombatCourse(), movementLabMarkers());
        attempt.step();
        check(attempt.count(Event::HammerCollected) == 1 && attempt.output.selected == Music::Hammer,
              "one confirmed hammer pickup replaces the stage loop");
        const auto remaining = attempt.stage.combat().hammer().remaining();
        attempt.audio.setPaused(true);
        attempt.step(90, {1, -1, true}, StageTickMode::Paused);
        attempt.audio.setPaused(false);
        check(attempt.stage.combat().hammer().remaining() == remaining &&
              attempt.stage.player().feet().x == 122 && attempt.output.selected == Music::Hammer,
              "pause freezes hammer, movement and music selection");
        attempt.batch.clear();
        check(attempt.stage.killPlayer(DeathCause::Other, attempt.batch) &&
              !attempt.stage.killPlayer(DeathCause::Other, attempt.batch), "external death uses the one-shot guard");
        attempt.ingest(0);
        attempt.step(120, {1, 0, true});
        check(attempt.count(Event::PlayerDeathStarted) == 1 &&
              attempt.count(Event::PlayerDeathAnimationCompleted) == 1 &&
              attempt.stage.player().feet().x == 122 && attempt.output.selected == Music::Death,
              "death reaches completion once, freezes input and interrupts the hammer loop");

        attempt.reset(Music::Girders, movementLab(), barrels, movementLabCombatCourse(), movementLabMarkers());
        check(attempt.output.selected == Music::Girders && attempt.stage.barrels().barrels().empty() &&
              !attempt.stage.combat().oilDrums().front().lit(), "same-stage retry restores the barrel attempt");
        check(attempt.stage.barrels().spawn(*attempt.level, barrels, {BarrelColor::Blue, BarrelTrajectory::Downward},
                                            attempt.batch), "barrel stage accepts the opening special");
        attempt.step(140);
        check(attempt.count(Event::OilDrumIgnited) == 1 && attempt.count(Event::FireballSpawned) == 1,
              "one opening ignition schedules one confirmed fireball");

        attempt.reset(Music::Conveyor, conveyor.geometry, conveyor.barrels, conveyor.combat,
                      conveyor.markers, conveyor.conveyors);
        attempt.step(135, {-1});
        check(attempt.stage.combat().oilDrums().front().lit() && attempt.stage.combat().fireballs().empty() &&
              attempt.stage.barrels().barrels().empty() && attempt.count(Event::CementTubSpawned) > 0 &&
              attempt.output.selected == Music::Conveyor, "conveyor owns its oil and hazard configuration");

        attempt.reset(Music::Elevator, elevator.geometry, elevator.barrels, elevator.combat,
                      elevator.markers, {}, elevator.elevators);
        attempt.step(28, {1, 0, true});
        check(attempt.stage.player().supportingElevator() == 0 &&
              attempt.stage.conveyors().tubs().empty() && attempt.stage.combat().oilDrums().empty() &&
              attempt.stage.combat().hammer().pickups().empty(), "lift ride uses a fresh 75m configuration");
        attempt.step(80);
        check(attempt.count(Event::SpringSpawned) == 1 && attempt.output.selected == Music::Elevator,
              "the first spring is confirmed in the elevator attempt");

        attempt.reset(Music::Rivets, rivet.geometry, rivet.barrels, rivet.combat, rivet.markers, {}, {}, rivet.course);
        check(attempt.stage.rivets().requiredRemaining() == 2 && !attempt.stage.player().supportingElevator() &&
              attempt.stage.elevators().platforms().empty() && attempt.stage.elevators().springs().springs().empty(),
              "rivet load restores bridges and clears lift references");
        // Separate the bridge and presentation lifecycle from the live-enemy production test.
        attempt.hazards.automaticStageSpawns = false;
        attempt.step(156, {1});
        attempt.step(100, {0, -1});
        attempt.step(94, {-1});
        check(attempt.count(Event::RivetRemoved) == 2 && attempt.count(Event::RequiredRivetsCleared) == 1,
              "two actual fixture bridges yield distinct removals and one final objective");
        check(attempt.stage.startRivetDefeat(rivet.defeat) && !attempt.stage.startRivetDefeat(rivet.defeat),
              "the final objective starts one defeat cue");
        attempt.step(240, {1, 0, true}, StageTickMode::Presentation);
        attempt.hazards.automaticStageSpawns = true;
        check(attempt.count(Event::CharacterSequenceCompleted) == 1 &&
              attempt.stage.objectives().sequence().reunionHeartVisible() &&
              attempt.output.selected == Music::Reunion, "a presentation tick completes exactly one reunion");

        attempt.audio.showScreen(AudioScreen::GameOver);
        check(attempt.output.selected == Music::Silent, "the inactive screen hook clears reunion music");
        attempt.reset(Music::Silent, movementLab(), emptyBarrels, {}, {});
        check(attempt.stage.objectives().actors().empty() && attempt.stage.objectives().collectibles().empty() &&
              attempt.stage.rivets().rivets().empty() && attempt.stage.combat().fireballs().empty() &&
              attempt.batch.size() == 1, "a fresh optional-empty load carries no prior objects or events");
    }
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--soak") {
            constexpr int cycles = 500;
            const auto start = std::chrono::steady_clock::now();
            repeatedLifecycle(cycles);
            const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
            std::cout << cycles << " lifecycle cycles in " << elapsed.count() << " seconds\n";
            return 0;
        }
        configurationPreflight();
        topologyAndClockGuards();
        repeatedLifecycle(3);
        elevatorRouteWithLiveHazards();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
