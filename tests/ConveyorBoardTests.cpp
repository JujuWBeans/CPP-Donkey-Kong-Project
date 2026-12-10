#include "levels/ConveyorBoard.hpp"
#include "levels/NewGameLevels.hpp"
#include "gameplay/StageValidation.hpp"
#include "ui/GameSession.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
using Event = GameplayEventType;

void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

bool near(double a, double b) { return std::abs(a - b) < 0.001; }

struct Attempt {
    const LevelDefinition& board = conveyorBoard();
    StageGameplay stage;
    HazardInput hazards;
    std::vector<GameplayEvent> events;
    std::vector<GameplayEvent> history;
    std::size_t ticks = 0;

    explicit Attempt(bool automatic = true) {
        hazards.automaticSpawn = hazards.automaticStageSpawns = automatic;
        board.load(stage, events, automatic);
    }

    const Player& player() const { return stage.player(); }
    const LevelGeometry& live() const { return stage.geometry(board.geometry); }

    void step(PlayerInput input = {}, int frames = 1, bool combat = true) {
        for (int frame = 0; frame < frames; ++frame) {
            ++ticks;
            events.clear();
            stage.update(board.geometry, board.barrels, input, hazards, tick, events, StageTickMode::Active, combat);
            input.jumpPressed = false;
            history.insert(history.end(), events.begin(), events.end());
        }
    }

    auto count(Event type) const {
        return std::count_if(history.begin(), history.end(), [type](const auto& event) { return event.type == type; });
    }

    void requireSurvival() const {
        if (player().deathCause() != DeathCause::None) {
            const auto feet = player().feet();
            std::cerr << "Death on tick " << ticks << " at " << feet.x << ", " << feet.y
                      << " cause " << static_cast<int>(player().deathCause()) << '\n';
            throw std::runtime_error("production route survives");
        }
    }

    void walk(double x) {
        const int direction = x > player().feet().x ? 1 : -1;
        for (int i = 0; i < 480 && direction * (x - player().feet().x) > 0.55; ++i) {
            step({direction});
            requireSurvival();
        }
        if (!(std::abs(player().feet().x - x) <= 1.5 && player().grounded())) {
            std::cerr << "Expected walk to " << x << " on tick " << ticks << ", got "
                      << player().feet().x << ", " << player().feet().y << '\n';
            throw std::runtime_error("walk reaches a supported launch or ladder");
        }
    }

    void climb(std::size_t index) {
        const auto& ladder = board.geometry.ladders[index];
        walk(ladder.centerX);
        for (int i = 0; i < 500 && (!player().grounded() || !near(player().feet().y, ladder.topY)); ++i) {
            step({0, -1});
            requireSurvival();
        }
        check(player().grounded() && near(player().feet().y, ladder.topY), "ladder connects to its authored deck");
    }

    void position(Point feet) {
        check(stage.movePlayerForTest(board.geometry, feet), "the developer anchor is valid and supported");
    }
};

void registryAndCoordinator() {
    const auto& levels = newGameLevels();
    ui::BoardProviders providers;
    for (std::size_t i = 0; i < levels.size(); ++i) providers[static_cast<std::size_t>(levels[i].board)] = i;
    check(std::all_of(providers.begin(), providers.end(), [](const auto& index) { return index.has_value(); }),
          "all four production IDs are registered");
    const auto& board = conveyorBoard();
    const auto issues = validateStageConfiguration(board.geometry, board.barrels, board.combat, board.markers,
                                                   board.conveyors, board.elevators, board.rivets);
    for (const auto& issue : issues) std::cerr << issue << '\n';
    check(issues.empty(), "production geometry and hazard configuration pass preflight");
    check(board.environment == StageEnvironment::MixingYard && board.music == Music::Conveyor,
          "production selects the appropriate environment and track");
    ui::GameSession session;
    session.reset(providers);
    for (int cleared = 0; cleared < 6; ++cleared) {
        check(levels[session.levelIndex()].board != BoardType::Conveyors,
              "the conveyor first appears after the cycle-three girder board");
        check(session.advanceLevel(providers), "ordinary campaign completion selects the next board");
    }
    check(session.progress().cycle == 3 && session.progress().slot == 1 &&
          levels[session.levelIndex()].name == board.name, "stable ID selects Mixing Yard");
    session.consume({Event::PlayerDeathStarted});
    session.beginLife();
    check(session.lives() == 2 && levels[session.levelIndex()].board == BoardType::Conveyors,
          "retry preserves the selected production provider");
    check(session.advanceLevel(providers) && levels[session.levelIndex()].board == BoardType::Elevators,
          "the conveyor completion hands off to Hoist Yard");
}

void velocitiesAndDirections() {
    constexpr std::array inputs{-1, 0, 1};
    constexpr std::array displacement{-10.0, 30.0, 70.0};
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        Attempt run(false);
        run.position({42, 203});
        run.step({inputs[i]}, 60, false);
        const auto& belts = run.stage.conveyors();
        check(near(run.player().feet().x - 42, displacement[i]), "a second of movement applies belt velocity exactly once");
        check(run.live().platforms[1].surfaceVelocity == 30.0 &&
              run.live().platforms[6].surfaceVelocity == -30.0 &&
              near(belts.kong()->feet.x, 152) && belts.kong()->direction == -1,
              "the lower, sorting and Kong belts have distinct signed motion");
    }
    Attempt run(false);
    run.step({}, 361, false);
    check(run.live().platforms[1].surfaceVelocity == -30.0 && run.live().platforms[2].surfaceVelocity == -30.0 &&
          run.live().platforms[4].surfaceVelocity == 30.0, "linked sections reverse together and the feed remains fixed");
    const auto& kong = *run.stage.conveyors().kong();
    check(kong.feet.x >= 116 && kong.feet.x <= 183 && kong.feet.y == 87,
          "Kong stays on the upper belt within the placement limits");
}

void liveHazardsAndDeveloperReset() {
    Attempt run;
    const auto& board = run.board;
    double previousX = 0.0;
    std::size_t previousId = 0;
    bool measured = false;
    for (int i = 0; i < 1920; ++i) {
        run.step();
        check(run.stage.conveyors().tubs().size() <= board.conveyors.maxTubs &&
              run.stage.combat().fireballs().size() <= 5, "automatic hazard populations stay bounded");
        for (const auto& tub : run.stage.conveyors().tubs()) {
            const auto& surface = run.live().platforms[board.conveyors.tubRoutes[tub.route].platforms[tub.section]];
            check(tub.feet.x >= surface.left.x && tub.feet.x <= surface.right.x && near(tub.feet.y, surface.left.y),
                  "tubs remain on their actual supporting belt");
            if (tub.route == 1) {
                if (previousId == tub.id) measured |= near(tub.feet.x - previousX, 0.5);
                previousId = tub.id;
                previousX = tub.feet.x;
            }
        }
    }
    check(measured && run.count(Event::CementTubConsumed) >= 2 && run.count(Event::FireballSpawned) >= 3 &&
          run.count(Event::BarrelSpawned) == 0 && run.stage.combat().oilDrums().front().lit(),
          "the feed runs at 30 px/s, feeds a lit drum, and fireballs have independent timers");
    std::set<std::size_t> consumed;
    for (const auto& event : run.history) {
        if (event.type == Event::CementTubConsumed) {
            check(event.placementIndex == 0 && consumed.insert(event.entityId).second,
                  "one consumption fact per delivered tub");
        }
    }

    const auto place = [&run, &board](TestObject kind) {
        return run.stage.placeTestObject(board.geometry, board.barrels, board.combat, kind,
                                         std::nullopt, 1, 1, run.events);
    };
    board.load(run.stage, run.events, false);
    run.hazards.automaticStageSpawns = false;
    check(run.stage.conveyors().tubs().empty() && run.stage.combat().fireballs().empty() &&
          !run.live().ladders[3].connected() && run.stage.conveyors().kong()->feet.x == 182,
          "reset clears hazards and restores authored starting phases");
    check(place(TestObject::Tub) && place(TestObject::Fireball) && !place(TestObject::WoodBarrel),
          "Demo shares the real tub and fireball spawn routes without enabling barrels");
    check(!place(TestObject::Spring) && !place(TestObject::Firefox), "invalid hazard requests reject cleanly");
    const LevelDefinition& other = newGameLevels().front();
    other.load(run.stage, run.events);
    check(!run.stage.conveyors().kong() && run.stage.conveyors().tubs().empty(),
          "switching boards clears conveyor attempt state");
}

void retractableClimbWaitsForTheDeck() {
    Attempt run(false);
    const auto index = 3u;
    const auto& authored = run.board.geometry.ladders[index];
    run.position({authored.centerX, authored.bottomY});
    check(!run.live().ladders[index].connected(), "the feed ladder starts withdrawn");
    double heldAt = authored.bottomY;
    bool waited = false;
    for (int i = 0; i < 60; ++i) {
        const auto before = run.player().feet();
        run.step({0, -1}, 1, false);
        if (run.player().activeLadder() == index && near(before.y, run.player().feet().y)) {
            heldAt = before.y;
            waited = true;
        }
    }
    check(waited && heldAt > authored.topY && run.player().activeLadder() == index &&
          !run.player().grounded(), "the player remains attached below the disconnected upper landing");
    for (int i = 0; i < 260 && !run.player().grounded(); ++i) run.step({0, -1}, 1, false);
    check(run.player().grounded() && near(run.player().feet().y, authored.topY),
          "extension lets the rider dismount in movement-only testing");
}

void pickupsAndHammerEvents() {
    Attempt run(false);
    const auto& board = run.board;
    ui::GameSession session;
    run.position({75, 203});
    run.step({-1});
    check(run.stage.combat().hammer().active() && run.count(Event::HammerCollected) == 1,
          "Mario can reach the lower hammer");
    check(run.stage.placeTestObject(board.geometry, board.barrels, board.combat, TestObject::Tub,
                                   std::nullopt, 1, 1, run.events), "a manual tub approaches the hammer from its feed");
    for (int i = 0; i < 120 && run.count(Event::HazardDestroyedByHammer) == 0; ++i) {
        run.step({-1});
        run.requireSurvival();
    }
    const auto hit = std::find_if(run.history.begin(), run.history.end(), [](const auto& event) {
        return event.type == Event::HazardDestroyedByHammer && event.hazard == HazardKind::CementTub;
    });
    check(hit != run.history.end() && run.stage.conveyors().tubs().empty(),
          "the hammer produces a real tub destruction event");
    const auto smashPoints = session.consume(*hit);
    check(smashPoints == 300 || smashPoints == 500 || smashPoints == 800,
          "one tub smash passes the standard event to the existing scorer");
    const std::array pickupFeet{Point{101, 236}, Point{195, 174}, Point{103, 123}};
    for (const auto feet : pickupFeet) {
        run.position(feet);
        run.step({}, 2);
    }
    for (const auto& event : run.history) {
        if (event.type == Event::ItemCollected) session.consume(event);
    }
    check(run.count(Event::ItemCollected) == 3 && session.score() == 900 + smashPoints && session.lives() == 3,
          "all three collectible placements are reachable and scored once by the coordinator");
}

void tubClearanceAndFireballContact() {
    Attempt run(false);
    const auto& board = run.board;
    check(run.stage.placeTestObject(board.geometry, board.barrels, board.combat, TestObject::Tub,
                                   std::nullopt, 1, 1, run.events), "a production tub starts behind Mario");
    run.step({}, 18);
    run.position({52, 203});
    run.step({-1, 0, true}, 30);
    run.requireSurvival();
    check(run.player().grounded() && run.count(Event::PlayerJumpedOverCementTub) == 1,
          "a landing reports one production tub clearance");
    run.step({}, 10);
    check(run.count(Event::PlayerJumpedOverCementTub) == 1, "settling on the belt does not repeat clearance");

    board.load(run.stage, run.events, false);
    check(run.stage.placeTestObject(board.geometry, board.barrels, board.combat, TestObject::Fireball,
                                   std::nullopt, 1, 1, run.events), "production feed exposes a valid fireball start");
    run.step({}, 24);
    run.position(run.stage.combat().fireballs().front().feet());
    run.step({}, 8);
    check(run.player().deathCause() == DeathCause::Fireball && run.count(Event::PlayerDeathStarted) == 1,
          "fireball contact reports exactly one ordinary death");
}

void clearRoute(bool automatic, bool east = false, int difficulty = 1) {
    Attempt run(automatic);
    run.hazards.difficulty = difficulty;
    if (east) {
        run.climb(1);
        run.climb(4);
        run.climb(6);
    } else {
        run.climb(0);
        run.climb(2);
        run.climb(5);
        run.walk(118);
        run.step({1, 0, true}, 30);
        run.requireSurvival();
        check(run.player().grounded() && near(run.player().feet().y, 124),
              "the normal jump clears the asymmetrical transfer gap");
    }
    run.climb(7);
    run.climb(8);
    run.walk(191);
    check(run.count(Event::StageGoalReached) == 1 && (!automatic || run.count(Event::CementTubSpawned) > 0),
          "the production rescue is reachable with the conveyor mechanisms active");

    const auto kong = run.stage.conveyors().kong()->feet;
    check(run.stage.startSequence(run.board.completion, run.board.barrels), "the real goal can start the shared departure");
    const auto& seq = run.stage.objectives().sequence();
    check(seq.throwerFeet(0) && near(seq.throwerFeet(0)->x, kong.x) && near(seq.throwerFeet(0)->y, kong.y),
          "the first cinematic frame uses live kong coordinates");
    const auto feet = run.player().feet();
    run.step({-1, 1, true}, 40);
    check(seq.rescueSignal() == RescueSignal::Joined, "Pauline and Mario share the first rescue signal");
    run.step({1, 0, true}, 200);
    check(seq.completed() && run.count(Event::CharacterSequenceCompleted) == 1 &&
          near(run.stage.conveyors().kong()->feet.x, kong.x) && near(run.player().feet().x, feet.x),
          "the cinematic freezes gameplay and emits one completion");
}
}

int main() {
    try {
        registryAndCoordinator();
        velocitiesAndDirections();
        liveHazardsAndDeveloperReset();
        retractableClimbWaitsForTheDeck();
        pickupsAndHammerEvents();
        tubClearanceAndFireballContact();
        clearRoute(false);
        clearRoute(true);
        clearRoute(true, false, 3);
        clearRoute(false, true);
        std::cout << "Mixing Yard production registration, movement, hazards and rescue validated.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
