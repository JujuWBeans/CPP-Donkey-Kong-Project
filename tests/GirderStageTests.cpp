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
    check(level.platforms.size() == 6 && level.ladders.size() == 15,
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
    // Follow the original route; appended ladders are alternate climbs or broken stubs.
    for (std::size_t i = 0; i < 5; ++i) {
        const auto& ladder = level.ladders[i];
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

void additionalLaddersKeepChanceRouting() {
    const auto& authored = girderStage();
    StageGameplay gameplay;
    std::vector<GameplayEvent> events;
    authored.load(gameplay, events);
    check(gameplay.combat().oilDrums().front().lit(),
          "the first level starts with the oil lit so the existing random ladder gates apply");
    const auto& level = authored.geometry;
    std::mt19937 random(3150);
    int full = 0;
    int broken = 0;
    for (const auto index : authored.barrels.routing.eligibleLadders) {
        const auto& ladder = level.ladders.at(index);
        if (ladder.connected()) {
            ++full;
            continue;
        }
        ++broken;
        check(!ladder.playerClimbable && ladder.barrelPathOnIncomplete,
              "half ladders are explicitly enabled barrel routes, not complete Mario shortcuts");
        auto fixture = level;
        fixture.playerSpawn = {ladder.centerX, ladder.bottomY};
        Player player;
        player.reset(fixture);
        player.update({0, -1}, fixture, tick);
        check(player.state() != PlayerState::Climbing, "Mario cannot climb an authored upper stub from the floor");
        int descents = 0;
        int passes = 0;
        for (int trial = 0; trial < 512; ++trial) {
            const double x = ladder.centerX - 1;
            double top = ladder.topY;
            for (const auto& surface : level.platforms) {
                if (ladder.centerX >= surface.left.x && ladder.centerX <= surface.right.x &&
                    std::abs(surface.heightAt(ladder.centerX) - ladder.topY) < 0.00001) top = surface.heightAt(x);
            }
            Barrel barrel(1, {x, top}, 1, level, {});
            const auto decision = barrel.update(level, authored.barrels.routing, {}, random, 0.05,
                {{ladder.centerX + 20, ladder.bottomY}, 0, 1, true});
            check(decision && decision->ladderIndex == index, "the added half ladder uses the existing center-crossing decision");
            if (barrel.state() == BarrelState::DescendingLadder) ++descents;
            else if (barrel.state() == BarrelState::Rolling) ++passes;
        }
        check(descents > 0 && passes > descents, "broken ladder descents are possible but never forced for every barrel");
    }
    check(full == 10 && broken == 5, "the first level has ten full ladders and five half ladders");
}
} // namespace

int main() {
    try {
        menuTargets();
        completeClimb();
        barrelsUseAllFloors();
        additionalLaddersKeepChanceRouting();
        std::cout << "Passed menu targets, full girder climb, pickups, rescue, retry and barrel route.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
