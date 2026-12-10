#include "levels/GirderStage.hpp"
#include "gameplay/MovementLab.hpp"
#include "gameplay/StageValidation.hpp"
#include "ui/ArcadeUI.hpp"
#include "ui/GameSession.hpp"

#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;

void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

void menuTargets() {
    for (int row = 0; row < ui::mainMenuItems; ++row) {
        const double y = ui::mainMenuTop + row * ui::mainMenuSpacing;
        check(ui::menuRowAt({112, y + 10}) == row, "each menu button has its own mouse target");
        check(ui::menuRowAt({112, y + 23}) == -1, "button gaps do not activate a menu option");
    }
    check(ui::menuRowAt({25, 128}) == -1 && ui::menuRowAt({198, 128}) == -1,
          "outside clicks cannot activate buttons");
}

void completeClimb() {
    const auto& authored = girderStage();
    const auto& level = authored.geometry;
    const auto issues = validateStageConfiguration(level, authored.barrels, authored.combat, authored.markers);
    for (const auto& issue : issues) std::cerr << issue << '\n';
    check(issues.empty(), "new-game level passes configuration validation");
    check(level.platforms.size() == 6 && level.ladders.size() == 5,
          "new game has its own complete six-floor climb");
    check(&level != &movementLab(), "new game and the movement demo use separate level data");

    StageGameplay stage;
    ui::GameSession session;
    std::vector<GameplayEvent> events;
    stage.reset(level, authored.barrels, authored.combat, authored.markers, events);
    int goals = 0;
    int completions = 0;
    const auto step = [&](PlayerInput input = {}) {
        events.clear();
        stage.update(level, authored.barrels, input, {0, 1, false, false}, tick, events);
        for (const auto& event : events) {
            session.consume(event);
            if (event.type == GameplayEventType::StageGoalReached) {
                ++goals;
                check(stage.startSequence(authored.completion, authored.barrels), "rescue starts the completion sequence");
            }
            if (event.type == GameplayEventType::CharacterSequenceCompleted) ++completions;
        }
        check(stage.player().deathCause() == DeathCause::None, "the authored route remains supported");
    };
    const auto walkTo = [&](double x) {
        const int direction = stage.player().feet().x < x ? 1 : -1;
        for (int i = 0; i < 240 && (x - stage.player().feet().x) * direction > 0.1; ++i) step({direction});
        check(std::abs(stage.player().feet().x - x) < 1.0, "reachable walk between ladders");
    };
    for (const auto& ladder : level.ladders) {
        walkTo(ladder.centerX);
        for (int i = 0; i < 120 && stage.player().feet().y > ladder.topY + 0.00001; ++i) step({0, -1});
        check(stage.player().grounded() && std::abs(stage.player().feet().y - ladder.topY) < 0.00001,
              "each complete ladder dismounts onto the next floor");
    }
    check(session.score() == 1500 && !stage.combat().hammer().active(),
          "the main route collects all three items without forcing a hammer pickup");
    for (int i = 0; i < 30 && goals == 0; ++i) step({1});
    check(goals == 1, "the top-floor rescue goal is reachable");
    for (int i = 0; i < 120; ++i) step();
    check(completions == 1 && stage.objectives().sequence().completed(),
          "the rescue finishes once and can drive the level-clear screen");
    check(session.lives() == 3 && session.score() == 1500, "completion preserves the run totals");

    stage.reset(level, authored.barrels, authored.combat, authored.markers, events);
    session.beginLife();
    check(stage.player().feet().x == level.playerSpawn.x &&
          !stage.objectives().sequence().started() && stage.objectives().collectibles().front().available,
          "retry restores the actual stage, its pickups and its starting point");
}

void barrelsUseAllFloors() {
    const auto& stage = girderStage();
    const auto& thrower = stage.barrels.throwers.front();
    BarrelConfig config;
    Barrel barrel(1, thrower.releaseContact, thrower.direction, stage.geometry, config);
    std::mt19937 random(3150);
    std::array<bool, 6> visited{};
    for (int i = 0; i < 2400; ++i) {
        barrel.update(stage.geometry, stage.barrels.routing, config, random, tick);
        const auto feet = barrel.contact();
        for (std::size_t floor = 0; floor < visited.size(); ++floor) {
            const auto& surface = stage.geometry.platforms[floor];
            if (feet.x >= surface.left.x && feet.x <= surface.right.x &&
                std::abs(feet.y - surface.heightAt(feet.x)) < 0.00001) visited[floor] = true;
        }
    }
    for (const auto reached : visited) check(reached, "barrels reach every floor instead of falling outside the stage");
}
} // namespace

int main() {
    try {
        menuTargets();
        completeClimb();
        barrelsUseAllFloors();
        std::cout << "Passed menu targets, full girder climb, pickups, rescue, retry and barrel route.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
