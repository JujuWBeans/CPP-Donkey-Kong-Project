#include "levels/GirderStage.hpp"
#include "gameplay/MovementLab.hpp"
#include "gameplay/StageValidation.hpp"
#include "ui/ArcadeUI.hpp"
#include "ui/GameSession.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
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
    check(level.platforms.size() == 6 && level.ladders.size() == 19,
          "new game has its own complete six-floor climb");
    check(&level != &movementLab(), "new game and the movement demo use separate level data");

    StageGameplay stage;
    ui::GameSession session;
    std::vector<GameplayEvent> events;
    stage.reset(level, authored.barrels, authored.combat, authored.markers, events);
    session.beginBoard(authored.board);
    int goals = 0;
    int completions = 0;
    const auto step = [&](PlayerInput input = {}) {
        events.clear();
        stage.update(level, authored.barrels, input, {0, 1, false, false}, tick, events);
        session.advanceBoardClock(events, stage.player().grounded());
        session.consumeTick(events);
        for (const auto& event : events) {
            if (event.type == GameplayEventType::StageGoalReached) {
                ++goals;
                check(session.awardCompletionBonus() == 5000, "the rescue awards the remaining bonus");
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
    check(session.score() == 900 && !stage.combat().hammer().active(),
          "the main route collects all three items without forcing a hammer pickup");
    walkTo(184);
    check(goals == 1, "the top-floor rescue goal is reachable");
    for (int i = 0; i < authored.completion.duration * 60 + 30; ++i) step();
    check(completions == 1 && stage.objectives().sequence().completed(),
          "the rescue finishes once and can advance the campaign");
    check(session.lives() == 3 && session.score() == 5900 && session.awardCompletionBonus() == 0,
          "the cinematic preserves the run totals and cannot award the bonus again");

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
    const auto& level = authored.geometry;
    check(authored.barrels.routing.eligibleLadders.size() == level.ladders.size(),
          "all authored ladders are registered with barrel steering");
    std::mt19937 random(3150);
    int full = 0;
    int broken = 0;
    int climbableStubs = 0;
    std::size_t expectedIndex = 0;
    for (const auto index : authored.barrels.routing.eligibleLadders) {
        check(index == expectedIndex++, "barrel ladder indices are unique and follow the authored list");
        const auto& ladder = level.ladders.at(index);
        for (std::size_t row = 0; row + 1 < level.platforms.size(); ++row) {
            const auto& lower = level.platforms[row];
            const auto& upper = level.platforms[row + 1];
            if (lower.heightAt(ladder.centerX) != ladder.bottomY || upper.heightAt(ladder.centerX) != ladder.topY) continue;
            for (std::size_t next = index + 1; next < level.ladders.size(); ++next) {
                const auto& other = level.ladders[next];
                if (lower.heightAt(other.centerX) != other.bottomY || upper.heightAt(other.centerX) != other.topY) continue;
                check(std::abs(ladder.centerX - other.centerX) >= (ladder.width + other.width) / 2,
                      "ladders connecting the same decks have separate interaction columns");
            }
        }
        if (ladder.connected()) {
            ++full;
            continue;
        }
        ++broken;
        check(ladder.barrelPathOnIncomplete, "half ladders are explicitly enabled barrel routes");
        if (ladder.playerClimbable) ++climbableStubs;
        auto fixture = level;
        fixture.playerSpawn = {ladder.centerX, ladder.bottomY};
        Player player;
        player.reset(fixture);
        player.update({0, -1}, fixture, tick);
        check((player.state() == PlayerState::Climbing) == ladder.playerClimbable,
              "only climbable lower stubs accept Mario from the floor");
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
    check(full == 11 && broken == 8 && climbableStubs == 2,
          "the combined board has alternate full climbs, upper stubs, and climbable lower stubs");
}

void newLadderConnections() {
    const auto& board = girderStage();
    auto geometry = board.geometry;
    const auto& lower = geometry.platforms.front();
    const auto& stub = geometry.ladders[15];
    Player player;
    geometry.playerSpawn = {stub.centerX, lower.heightAt(stub.centerX)};
    player.reset(geometry);
    for (int frame = 0; frame < 150; ++frame) player.update({0, -1}, geometry, tick);
    check(player.activeLadder() == 15 && player.feet().y == stub.accessibleTopY() &&
          player.feet().y > stub.topY && stub.barrelPathOnIncomplete,
          "the production lower stub stops Mario below its supported barrel entrance");
    geometry.playerSpawn = {stub.centerX, stub.topY};
    player.reset(geometry);
    player.update({0, 1}, geometry, tick);
    check(!player.activeLadder() && player.grounded(), "Mario cannot enter the incomplete link from above");

    const auto& alternate = geometry.ladders[7];
    geometry.playerSpawn = {alternate.centerX, alternate.bottomY};
    player.reset(geometry);
    for (int frame = 0; frame < 150; ++frame) player.update({0, -1}, geometry, tick);
    check(alternate.connected() && player.grounded() && player.feet().y == alternate.topY,
          "the added complete route connects two real production girders");
    for (const auto index : board.combat.fireballLadders) {
        check(geometry.ladders[index].connected(), "the oil fireball is limited to complete routes");
    }
}

struct Pressure {
    double lowerThree = 0;
    double bottom = 0;
    int encounters = 0;
    int descents = 0;
    std::size_t released = 0;
    std::size_t peak = 0;
    double average = 0;
    int oil = 0;
    std::set<std::size_t> shortcutBarrels;
};

Pressure measurePressure(int seed, int difficulty, bool originalLadders, bool originalTuning) {
    auto stage = girderStage();
    HazardConfig config;
    config.seed = seed;
    if (originalLadders) {
        stage.geometry.ladders.resize(5);
        stage.barrels.routing.eligibleLadders.resize(5);
    }
    if (originalTuning) {
        config.maxActive = 4;
        config.barrel.rollingSpeed = 43;
        config.barrel.slopeSpeedFactor = 28;
        const double scale = 1.0 - 0.075 * (difficulty - 1);
        config.thrower.minReleaseInterval /= scale;
        config.thrower.maxReleaseInterval /= scale;
    }
    BarrelHazards barrels(config);
    barrels.reset(stage.barrels);
    Player player;
    HazardInput input;
    input.difficulty = difficulty;
    std::vector<GameplayEvent> events;
    Pressure result;
    constexpr int frames = 3600;
    for (int frame = 1; frame <= frames; ++frame) {
        constexpr std::array anchors{89.0, 145.0, 76.0, 152.0};
        const auto i = (frame / 150) % anchors.size();
        auto geometry = stage.geometry;
        const double x = anchors[i];
        geometry.playerSpawn = {x, geometry.platforms.front().heightAt(x)};
        player.reset(geometry);
        input.horizontal = i % 2 ? 1 : -1;
        events.clear();
        barrels.update(stage.geometry, stage.barrels, player, player, tick, events, input);
        for (const auto& event : events) {
            if (event.type == GameplayEventType::BlueBarrelReachedOil) input.oilLit = true;
            if (event.type == GameplayEventType::BlueBarrelReachedOil ||
                event.type == GameplayEventType::BarrelConsumedByOil) ++result.oil;
            if (event.type == GameplayEventType::BarrelSpawned) ++result.released;
        }
        for (const auto& trace : barrels.tickDecisions()) {
            const auto& decision = trace.decision;
            if (decision.reason != LadderReason::Invalid) ++result.encounters;
            if (!decision.descends()) continue;
            ++result.descents;
            if (decision.ladderIndex >= 5) result.shortcutBarrels.insert(trace.barrelId);
        }
        for (const auto& barrel : barrels.barrels()) {
            if (barrel.color() != BarrelColor::Wood || barrel.trajectory() != BarrelTrajectory::Rolling) continue;
            const auto feet = barrel.contact();
            for (std::size_t row = 0; row < 3; ++row) {
                const auto& deck = stage.geometry.platforms[row];
                if (feet.x < deck.left.x || feet.x > deck.right.x ||
                    std::abs(feet.y - deck.heightAt(feet.x)) > 0.000001) continue;
                if (result.lowerThree == 0) result.lowerThree = frame * tick;
                if (result.bottom == 0 && row == 0) result.bottom = frame * tick;
            }
        }
        result.peak = std::max(result.peak, barrels.occupiedSlots());
        result.average += barrels.barrels().size();
    }
    result.average /= frames;
    return result;
}

void pressureAndOil() {
    const auto& authored = girderStage();
    for (const int difficulty : {1, 4}) {
        for (const int seed : {17, 902, 3150}) {
            const auto old = measurePressure(seed, difficulty, true, true);
            const auto control = measurePressure(seed, difficulty, true, false);
            const auto updated = measurePressure(seed, difficulty, false, false);
            check(updated.peak <= 10 && updated.oil > 0 && updated.bottom > 0 && updated.lowerThree > 0,
                  "updated hazard pressure reaches the lower stage and respects occupied capacity");
            check(old.bottom > updated.bottom && old.lowerThree > updated.lowerThree,
                  "ordinary barrels reach the lower floors sooner than the baseline");
            check(!updated.shortcutBarrels.empty() && updated.descents > 0,
                  "the new routes can induce real shortcuts");
            const auto row = [](const Pressure& p) {
                std::cout << p.lowerThree << '/' << p.bottom << ' ' << p.encounters << '/' << p.descents
                          << ' ' << p.average << '/' << p.peak << ' ' << p.oil << ' '
                          << p.shortcutBarrels.size() << '/' << p.released;
            };
            std::cout << "D" << difficulty << " seed " << seed << " baseline ";
            row(old);
            std::cout << " tuning only ";
            row(control);
            std::cout << " expanded ";
            row(updated);
            std::cout << '\n';
        }
    }

    StageGameplay gameplay;
    std::vector<GameplayEvent> events;
    authored.load(gameplay, events);
    check(gameplay.movePlayerForTest(authored.geometry, {96, authored.geometry.platforms[0].heightAt(96)}),
          "test observer starts away from the oil");
    bool ignited = false;
    bool fireball = false;
    for (int frame = 0; frame < 370; ++frame) {
        events.clear();
        gameplay.update(authored.geometry, authored.barrels, {}, {}, tick, events);
        for (const auto& event : events) {
            ignited |= event.type == GameplayEventType::OilDrumIgnited;
            fireball |= event.type == GameplayEventType::FireballSpawned;
        }
    }
    check(ignited && fireball, "the production blue opener both ignites the drum and emits a fireball");
}
} // namespace

int main() {
    try {
        menuTargets();
        completeClimb();
        barrelsUseAllFloors();
        additionalLaddersKeepChanceRouting();
        newLadderConnections();
        pressureAndOil();
        std::cout << "Passed menu targets, full girder climb, pickups, rescue, retry and barrel route.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
