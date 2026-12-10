#include "levels/ElevatorBoard.hpp"
#include "levels/NewGameLevels.hpp"
#include "ui/GameSession.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
using Event = GameplayEventType;

void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

struct Attempt {
    const LevelDefinition& board = elevatorBoard();
    StageGameplay gameplay;
    ui::GameSession session;
    std::vector<GameplayEvent> events;
    std::vector<Event> history;
    bool fireballClimbed = false;
    int elapsed = 0;

    void reset() {
        events.clear();
        history.clear();
        fireballClimbed = false;
        elapsed = 0;
        board.load(gameplay, events);
        session.beginLife();
    }

    void step(int frames, PlayerInput input = {}) {
        for (int frame = 0; frame < frames; ++frame) {
            ++elapsed;
            events.clear();
            gameplay.update(board.geometry, board.barrels, input, {}, tick, events);
            input.jumpPressed = false;
            for (const auto& event : events) {
                history.push_back(event.type);
                session.consume(event);
                if (event.type == Event::StageGoalReached) {
                    check(gameplay.startSequence(board.completion, board.barrels), "goal starts departure");
                }
            }
            for (const auto& fireball : gameplay.combat().fireballs()) {
                fireballClimbed |= fireball.state() == FireballState::ClimbingUp;
            }
        }
    }

    auto count(Event event) const { return std::count(history.begin(), history.end(), event); }
    const Player& player() const { return gameplay.player(); }

    void walkTo(double x) {
        const int direction = x > player().feet().x ? 1 : -1;
        for (int i = 0; i < 80 && direction * (x - player().feet().x) > 0.5; ++i) step(1, {direction});
        check(std::abs(player().feet().x - x) <= 1 && player().grounded(), "reachable deck position");
    }

    void climbTo(double y) {
        for (int i = 0; i < 90 && (!player().grounded() || player().feet().y != y); ++i) step(1, {0, -1});
        if (!player().grounded() || player().feet().y != y) {
            std::cerr << "climb at " << elapsed << " x " << player().feet().x << " y "
                      << player().feet().y << " state " << static_cast<int>(player().state()) << '\n';
        }
    }
};

void registeredProductionBoard() {
    const auto& levels = newGameLevels();
    Attempt attempt;
    levels.front().load(attempt.gameplay, attempt.events);
    check(!attempt.gameplay.barrels().emitters().empty(), "the first board still loads its barrel thrower");
    check(attempt.session.advanceLevel(levels.size()) && levels[attempt.session.levelIndex()].name == attempt.board.name,
          "the existing New Game coordinator advances from Girder Climb to Hoist Yard");
    levels[attempt.session.levelIndex()].load(attempt.gameplay, attempt.events);
    check(attempt.gameplay.elevators().platforms().size() == 6 &&
          attempt.gameplay.geometry(attempt.board.geometry).platforms.size() == attempt.board.geometry.platforms.size() + 6,
          "the registered board initializes six live lifts and keeps authored indices stable");
    check(attempt.gameplay.barrels().emitters().empty() && attempt.gameplay.barrels().barrels().empty() &&
          attempt.gameplay.combat().oilDrums().empty() && attempt.gameplay.combat().hammer().pickups().empty(),
          "the next board clears the barrel machinery, oil and hammer pickups");
    check(attempt.board.music == Music::Elevator && attempt.gameplay.objectives().actors().size() == 1,
          "the registered board uses its own music and rescue marker");
}

void completeRoute(int initialIdleFrames) {
    Attempt attempt;
    attempt.reset();
    attempt.step(initialIdleFrames);
    const auto& player = attempt.player();
    attempt.step(28, {1, 0, true});
    check(player.supportingElevator() == 0, "opening jump lands on the rising lift");
    attempt.step(12, {1});
    const double riseStart = player.feet().y;
    attempt.step(36);
    check(player.supportingElevator() == 0 && player.feet().y == riseStart - 18,
          "the rising lift carries Mario at 30 pixels per second");
    attempt.step(27, {1, 0, true});
    check(player.grounded() && player.feet().y == 195, "first lift exit lands on the transfer deck");
    attempt.step(14, {1});
    attempt.step(60, {0, -1});
    check(player.grounded() && player.feet().y == 158, "center ladder dismounts on the switchback");
    attempt.step(23, {1});
    attempt.step(31, {1, 0, true});
    attempt.step(2, {1});
    check(player.supportingElevator() == 5, "second shaft requires a moving-platform landing");
    const double descentStart = player.feet().y;
    attempt.step(1, {1});
    check(player.feet().y == descentStart + 0.5 && player.fallDistance() == 0.0 &&
          player.deathCause() == DeathCause::None, "downward carry matches lift speed without accumulating a fall");
    attempt.step(36, {1, 0, true});
    check(player.grounded() && player.feet().y == 174, "jump from the descending lift lands on the east deck");
    attempt.walkTo(202);
    attempt.climbTo(127);
    check(player.grounded() && player.feet().y == 127 && attempt.count(Event::StageGoalReached) == 0,
          "the first east ladder ends below the goal");
    attempt.walkTo(177);
    attempt.step(437 - attempt.elapsed);  // Let the next spring clear the upper ladder before climbing.
    attempt.climbTo(89);
    check(player.grounded() && player.feet().y == 89 && attempt.count(Event::StageGoalReached) == 0,
          "the spring runway remains below the goal");
    attempt.walkTo(148);
    attempt.climbTo(53);
    check(player.grounded() && player.feet().y == 53 && attempt.count(Event::StageGoalReached) == 1,
          "final ladder dismount satisfies the supported goal exactly once");
    check(attempt.count(Event::SpringSpawned) >= 4 && attempt.count(Event::SpringRemoved) > 0 &&
          attempt.count(Event::FireballSpawned) == 1 && attempt.fireballClimbed &&
          attempt.count(Event::PlayerDeathStarted) == 0 && attempt.count(Event::BarrelSpawned) == 0,
          "live springs retire and the fireball can use its ladder without blocking the route");
    check(attempt.count(Event::ItemCollected) == 2 && attempt.session.score() == 1000 && attempt.session.lives() == 3,
          "both pickups reach the existing scoring consumer");

    const double liftPhase = attempt.gameplay.elevators().platforms().front().phaseDistance;
    attempt.step(180);
    check(attempt.count(Event::CharacterSequenceCompleted) == 1 && attempt.count(Event::StageGoalReached) == 1 &&
          attempt.gameplay.elevators().platforms().front().phaseDistance == liftPhase,
          "completion freezes apparatus and emits one completion event");
    newGameLevels().front().load(attempt.gameplay, attempt.events);
    check(attempt.gameplay.elevators().platforms().empty() && attempt.gameplay.elevators().springs().springs().empty() &&
          attempt.gameplay.combat().fireballs().empty() && !attempt.gameplay.objectives().sequence().started(),
          "loading another board clears lift, spring, enemy and departure state");
}

void lethalBoundariesAndRetry() {
    Attempt attempt;
    attempt.reset();
    attempt.step(130, {-1});
    check(attempt.player().deathCause() == DeathCause::LethalRegion &&
          attempt.count(Event::PlayerDeathStarted) == 1 && attempt.session.lives() == 2,
          "walking into the pit costs exactly one life");
    attempt.reset();
    check(attempt.player().feet().x == attempt.board.geometry.playerSpawn.x &&
          attempt.player().grounded() && attempt.session.lives() == 2 &&
          attempt.gameplay.objectives().collectibles().front().available,
          "retry restores authored state while keeping the remaining lives");
    attempt.step(28, {1, 0, true});
    attempt.step(170);
    check(attempt.player().deathCause() == DeathCause::ElevatorBoundary && attempt.player().feet().y < 145 &&
          !attempt.player().supportingElevator() && attempt.session.lives() == 1,
          "riding past the top kills Mario in place instead of teleporting with the lift");
}

void springCadence() {
    Attempt attempt;
    attempt.reset();
    attempt.step(90);
    const auto& springs = attempt.gameplay.elevators().springs().springs();
    check(springs.size() == 1 && springs.front().offset >= 0 && springs.front().offset <= 12,
          "the first spring uses a bounded seeded offset");
    const Point origin = springs.front().feet;
    attempt.step(21);
    check(std::abs(springs.front().feet.x - (origin.x - 42)) < 0.0001 &&
          std::abs(springs.front().feet.y - origin.y) < 0.0001,
          "one full bounce covers 42 pixels in 0.35 seconds");
    for (int frame = 0; frame < 60 && springs.front().state == SpringState::Bouncing; ++frame) {
        attempt.step(1);
    }
    check(springs.front().state == SpringState::Retiring, "spring switches to falling at the end of its route");
    const Point drop = springs.front().feet;
    attempt.step(10);
    check(springs.front().feet.x == drop.x && springs.front().feet.y == drop.y + 30,
          "the spring drops vertically at 180 pixels per second");
    attempt.step(120);
    check(attempt.count(Event::SpringRemoved) == 1 && attempt.count(Event::SpringSpawned) == 2,
          "the first spring drops and is removed while the scheduler continues");
}

void liftCirculation() {
    const auto& board = elevatorBoard();
    ElevatorStage stage;
    stage.reset(board.geometry, board.elevators);
    std::array<int, 2> previousWrap{};
    std::array<int, 2> period{};
    for (int frame = 1; frame <= 600; ++frame) {
        stage.advance(board.geometry, tick);
        const auto& live = stage.geometry(board.geometry);
        for (const auto slot : {std::size_t{0}, std::size_t{3}}) {
            const auto& platform = stage.platforms()[slot];
            const auto& surface = live.platforms[platform.surfaceIndex];
            if (!surface.elevator->recycled) continue;
            const auto shaft = platform.shaft;
            if (previousWrap[shaft]) period[shaft] = frame - previousWrap[shaft];
            previousWrap[shaft] = frame;
        }
    }
    check(period[0] == 210 && period[1] == 300, "the same lifts recirculate in 3.5 and 5 seconds");
}
} // namespace

int main() {
    try {
        registeredProductionBoard();
        completeRoute(0);
        completeRoute(1);
        lethalBoundariesAndRetry();
        springCadence();
        liftCirculation();
        std::cout << "Passed Hoist Yard production load, complete route, hazards, scoring and retry.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
