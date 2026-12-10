#include "levels/NewGameLevels.hpp"
#include "levels/RivetBoard.hpp"
#include "gameplay/StageValidation.hpp"

#include <algorithm>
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
    const LevelDefinition& level = rivetBoard();
    StageGameplay stage;
    HazardInput hazards;
    std::vector<GameplayEvent> events;
    std::vector<Event> history;
    int elapsed = 0;

    explicit Attempt(bool automatic) {
        hazards.automaticSpawn = hazards.automaticStageSpawns = automatic;
        level.load(stage, events, automatic);
    }
    void step(PlayerInput input = {}, int count = 1) {
        for (int i = 0; i < count; ++i) {
            ++elapsed;
            events.clear();
            stage.update(level.geometry, level.barrels, input, hazards, tick, events);
            input.jumpPressed = false;
            for (const auto& event : events) {
                history.push_back(event.type);
                if (event.type == Event::RequiredRivetsCleared) {
                    check(stage.startRivetDefeat(*level.defeat), "final fastener starts the shared defeat");
                }
            }
            if (player().deathCause() != DeathCause::None) {
                const auto feet = player().feet();
                std::cerr << "tick " << elapsed << " x " << feet.x << " y " << feet.y
                          << " death " << static_cast<int>(player().deathCause()) << '\n';
                for (const auto& enemy : stage.combat().fireballs()) {
                    std::cerr << "enemy " << enemy.id() << " x " << enemy.feet().x << " y " << enemy.feet().y << '\n';
                }
                throw std::runtime_error("the route must survive");
            }
        }
    }
    const Player& player() const { return stage.player(); }
    auto count(Event event) const { return std::count(history.begin(), history.end(), event); }

    void walk(double x) {
        const int direction = x > player().feet().x ? 1 : -1;
        for (int i = 0; i < 300 && direction * (x - player().feet().x) > 0.5; ++i) step({direction});
        check(std::abs(player().feet().x - x) <= 1 && player().grounded(), "reachable deck approach");
    }
    void climb(std::size_t index, int direction = -1) {
        const auto& ladder = level.geometry.ladders[index];
        walk(ladder.centerX);
        const double target = direction < 0 ? ladder.topY : ladder.bottomY;
        for (int i = 0; i < 120 && (!player().grounded() || player().feet().y != target); ++i) step({0, direction});
        if (!player().grounded() || player().feet().y != target) {
            std::cerr << "ladder " << index << " x " << player().feet().x << " y "
                      << player().feet().y << " target " << target << '\n';
        }
        check(player().grounded() && player().feet().y == target, "production ladder dismount");
    }
};

void clearBoard(bool automatic) {
    Attempt run(automatic);
    const auto& level = run.level;
    const auto& stages = newGameLevels();
    check(std::any_of(stages.begin(), stages.end(), [](const auto& stage) { return stage.board == BoardType::Rivets; }),
          "a stable rivet identity can be selected from the production registry");
    const auto issues = validateStageConfiguration(level.geometry, level.barrels, level.combat, level.markers,
                                                    level.conveyors, level.elevators, level.rivets);
    for (const auto& issue : issues) std::cerr << issue << '\n';
    check(issues.empty() && run.stage.rivets().requiredRemaining() == 8 &&
          run.stage.combat().hammer().pickups().size() == 2 && run.stage.barrels().emitters().empty(),
          "eight real segments, two hammers and no barrel thrower");

    run.climb(0);
    run.climb(2);
    run.climb(4);
    run.climb(6);
    run.climb(8, 1);
    check(run.stage.rivets().requiredRemaining() == 1, "both fasteners on the first three decks and the upper right cleared");
    run.walk(91);
    run.step({-1, 0, true}, 28);
    check(run.player().grounded() && run.player().feet().x < 77, "Mario crosses a real removed fastener gap");
    run.climb(7);
    run.walk(80);
    check(run.count(Event::RivetRemoved) == 8 && run.count(Event::RequiredRivetsCleared) == 1,
          "all eight removals drive one victory");
    for (const auto& rivet : run.stage.rivets().rivets()) {
        check(!run.stage.geometry(level.geometry).platforms[rivet.platform].active, "removed segment loses support");
    }
    check(!automatic || (run.count(Event::FirefoxSpawned) > 0 && run.stage.combat().lastFirefoxSide().has_value()),
          "the ordinary attempt has live Firefoxes");
    const auto count = run.count(Event::FirefoxSpawned);
    run.step({}, 210);
    check(run.count(Event::CharacterSequenceCompleted) == 1 && run.count(Event::FirefoxSpawned) == count &&
          run.stage.objectives().sequence().reunionHeartVisible(),
          "victory stops spawns and ends once with the reunion heart");
    for (const auto index : level.rivets.collapseSurfaces) {
        check(!run.stage.geometry(level.geometry).platforms[index].active, "the central structure collapses");
    }
    level.load(run.stage, run.events);
    check(run.stage.rivets().requiredRemaining() == 8 && !run.stage.objectives().sequence().started(),
          "normal retry restores every fastener");
}
} // namespace

int main() {
    try {
        clearBoard(false);
        clearBoard(true);
        std::cout << "Passed both Boltworks routes and the complete victory lifecycle.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
