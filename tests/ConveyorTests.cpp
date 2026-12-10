#include "gameplay/ConveyorLab.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;

void check(bool passed, const char* reason) {
    if (!passed) {
        throw std::runtime_error(reason);
    }
}

bool near(double a, double b) { return std::abs(a - b) < 0.000001; }

struct Scenario {
    LevelGeometry level{{0, 0, 224, 256}, {50, 180},
                        {{{20, 180}, {112, 180}}, {{112, 180}, {200, 180}},
                         {{20, 140}, {200, 140}}}, {{50, 10, 140, 180}}};
    ConveyorCourse conveyors{{{0, 20}, {1, 20}}};
    BarrelCourse barrels;
    CombatCourse combat;
    StageMarkers markers;
    StageGameplay game;
    std::vector<GameplayEvent> events;

    explicit Scenario(CombatConfig config = {}) : game({}, {}, config) {}

    void reset() { game.reset(level, barrels, combat, markers, events, conveyors); }

    void step(int count = 1, PlayerInput input = {}, StageTickMode mode = StageTickMode::Active) {
        for (int i = 0; i < count; ++i) {
            game.update(level, barrels, input, {}, tick, events, mode);
            input.jumpPressed = false;
        }
    }

    const LevelGeometry& live() const { return game.conveyors().geometry(level); }
    Point feet() const { return game.player().feet(); }
    const auto& tubs() const { return game.conveyors().tubs(); }

    int count(GameplayEventType type) const {
        return static_cast<int>(std::count_if(events.begin(), events.end(), [type](const auto& e) {
            return e.type == type;
        }));
    }
};

void motion() {
    Scenario s;
    s.reset();
    s.step(30);
    check(near(s.feet().x, 60) && s.game.player().grounded(), "idle Mario rides the belt");
    s.step(30, {1});
    check(near(s.feet().x, 90) && s.game.player().walkingVelocity() == 40, "walking with the belt adds carry");
    s.step(30, {-1});
    check(near(s.feet().x, 80), "walking against the belt subtracts carry");
    s.step(1, {0, 0, true});
    check(near(s.feet().x, 80) && !s.game.player().grounded(), "belt does not carry airborne Mario");
    for (int i = 0; i < 33 && !s.game.player().grounded(); ++i) {
        s.step();
    }
    check(near(s.feet().x, 80) && s.game.player().grounded(), "vertical jump ignores carry and lands on belt");
    s.step();
    check(s.feet().x > 80, "carry resumes after landing");

    s.level.playerSpawn = {111.9, 180};
    s.conveyors.belts[1].active = false;
    s.reset();
    s.step(15);
    check(near(s.feet().x, 112), "belt movement ends at seam with stopped surface");
    s.step(1, {1});
    check(near(s.feet().x, 113), "walking onto the stopped section uses its own displacement");

    s.level.playerSpawn = {199.9, 180};
    s.conveyors.belts[1].active = true;
    s.reset();
    s.step(2);
    check(near(s.feet().x, 200) && !s.game.player().grounded() && s.feet().y > 180,
          "passive carry off an edge falls without picking the departing floor again");
    s.step(40);
    check(s.game.player().deathCause() == DeathCause::OutOfBounds, "belt edges respect normal death handling");

    s.level.playerSpawn = {50, 180};
    s.conveyors.belts[0].reverseEvery = 0.5;
    s.conveyors.belts[1].reverseEvery = 0.5;
    s.reset();
    s.step(30);
    s.step(30, {}, StageTickMode::Paused);
    check(near(s.feet().x, 60) && s.live().platforms[0].surfaceVelocity == 20, "pause freezes belt time and actors");
    s.step(30);
    check(near(s.feet().x, 50) && s.live().platforms[0].surfaceVelocity == -20 &&
          s.live().platforms[1].surfaceVelocity == -20, "matching periods and offsets reverse together");
    s.reset();
    check(s.live().platforms[0].surfaceVelocity == 20 && near(s.feet().x, 50), "stage reset restores belt phase");
}

void measureLabBeltSpeed() {
    const auto& authored = conveyorLab().conveyors.belts;
    for (const auto& belt : authored) check(belt.speed == 30, "all lab belt sections have a 30 px/s authored speed");
    for (const int direction : {-1, 0, 1}) {
        Scenario s;
        s.level.playerSpawn.x = 100;
        for (auto& belt : s.conveyors.belts) belt.speed = authored.front().speed;
        s.reset();
        s.step(60, {direction});
        check(near(s.feet().x, 100 + 30 + 40 * direction),
              "one measured second yields 30 passive, 70 with, and 10 against the lab belt");
    }
}

void telescopingLadders() {
    Scenario s;
    s.conveyors.ladders = {{0, 12, 56, 0.25, 1.0, 0, true}};
    s.reset();
    check(s.live().ladders[0].connected(), "initial ladder is linked");
    s.step(64, {0, -1});
    check(s.game.player().activeLadder() == 0 && !s.live().ladders[0].connected() &&
          s.feet().y > 140 && near(s.feet().x, 50), "retraction blocks top exit with no horizontal carry");
    const double waiting = s.feet().y;
    s.step(10, {0, -1});
    check(near(s.feet().y, waiting), "holding up while retracted keeps attached position");
    for (int i = 0; i < 130 && !s.game.player().grounded(); ++i) {
        s.step(1, {0, -1});
    }
    check(s.game.player().grounded() && near(s.feet().y, 140), "reconnection permits upper exit");

    s.level.playerSpawn.y = 140;
    s.conveyors.ladders[0].startsExtended = false;
    s.reset();
    s.step(10, {0, 1});
    check(s.game.player().grounded() && near(s.feet().y, 140), "upper entry is blocked by a retracted ladder");

    s.level.playerSpawn.y = 180;
    s.conveyors.ladders[0].startsExtended = true;
    s.combat.hammerCenters = {{50, 170}};
    s.reset();
    s.step();
    check(s.game.combat().hammer().active() && near(s.game.combat().hammer().remaining(), 512 * tick),
          "hammer pickup and duration on belt");
    const auto start = s.feet();
    s.step(8, {0, -1, true});
    check(s.game.player().grounded() && near(s.feet().x - start.x, 8 * tick * 20) && near(s.feet().y, start.y),
          "hammer still permits belt carry and prevents jump and ladder entry");
}

void tubRoutingAndOil() {
    using Type = GameplayEventType;
    Scenario s;
    s.level.playerSpawn = {25, 140};
    s.conveyors.tubRoutes = {{{0, 1}, {}}};
    s.conveyors.tubSpawns = {{0, 0, 110, 0, 0.1, 1}, {0, 1, 202, 0, 0.1, 0}};
    s.conveyors.maxTubs = 1;
    s.reset();
    s.step();
    check(s.count(Type::CementTubSpawned) == 1 && s.tubs().size() == 1, "spawn authorization and cap");
    s.step(12);
    check(s.tubs().front().section == 1 && near(s.tubs().front().feet.x, 114), "tub crosses connected sections");
    s.step(260);
    check(s.tubs().size() <= 1 && s.count(Type::CementTubSpawned) == 2 && s.tubs().front().id == 2,
          "open endpoint removes first tub and returns spawn capacity");

    s.conveyors.tubSpawns = {{0, 0, 80, 0, 10, 1}};
    s.conveyors.belts[0].reverseEvery = 0.5;
    s.reset();
    s.step(30);
    const double turn = s.tubs().front().feet.x;
    s.step(8);
    check(s.tubs().front().feet.x < turn, "a tub reverses with its belt");

    s.conveyors.belts[0].reverseEvery = 0;
    s.conveyors.tubRoutes[0].destinations = {{{95, 174, 9, 6}, 0}};
    s.barrels.oilDrums = {{95, 165, 9, 15}};
    s.combat.oilRules = {{true, Rect{95, 155, 9, 12}}};
    s.combat.fireballSpawns = {{{180, 180}, 1}};
    s.reset();
    s.step(40);
    check(s.tubs().empty() && s.count(Type::CementTubConsumed) == 1 && s.events.back().placementIndex == 0 &&
          s.game.combat().oilDrums()[0].consumptionFlash() > 0 && s.count(Type::FireballSpawned) == 0,
          "a burning drum consumes its tub once without a linked fireball request");
    s.combat.timedFireballs = {{0, 0.25, 0, 0}};
    s.reset();
    s.step(140);
    check(s.count(Type::FireballSpawned) == 1 && s.count(Type::CementTubConsumed) == 1,
          "stage timer spawns independently from the cement tub");

    s.level.playerSpawn = {83, 180};
    s.conveyors.tubSpawns.clear();
    s.combat.hammerCenters = {{83, 173}};
    s.reset();
    s.step(20, {1});
    check(s.count(Type::HammerCollected) == 1 && s.game.player().deathCause() == DeathCause::OilFlame &&
          s.count(Type::HazardDestroyedByHammer) == 0, "oil flame is lethal and hammer immune");
}

void tubEncounters() {
    using Type = GameplayEventType;
    Scenario s;
    s.conveyors.belts[0] = {0, 24, -1};
    s.conveyors.tubRoutes = {{{0}, {}}};
    s.conveyors.tubSpawns = {{0, 0, 70, 0, 10, -1}};
    s.reset();
    s.step();
    s.step(33, {1, 0, true});
    check(s.count(Type::PlayerJumpedOverCementTub) == 1 && s.game.player().grounded(), "one clearance after safe landing");
    s.step(15);
    check(s.count(Type::PlayerJumpedOverCementTub) == 1, "clearance does not repeat");

    s.reset();
    s.step(30, {1});
    check(s.game.player().deathCause() == DeathCause::CementTub && s.count(Type::PlayerDeathStarted) == 1 &&
          s.events.back().entityId == 1, "tub body sweep initiates one typed death");
    const auto frozen = s.tubs().front().feet.x;
    s.step(80);
    check(s.count(Type::PlayerDeathAnimationCompleted) == 1 && near(s.tubs().front().feet.x, frozen),
          "tubs freeze through death and death animation completes once");

    s.combat.hammerCenters = {{50, 170}};
    s.conveyors.tubSpawns.front().x = 77;
    s.reset();
    s.step(18, {1});
    check(s.count(Type::HazardDestroyedByHammer) == 1 && s.tubs().empty() && !s.game.combat().flashes().empty() &&
          s.events.back().hazard == HazardKind::CementTub && s.game.player().deathCause() == DeathCause::None,
          "forward hammer hit destroys exactly one tub and creates a flash");

    s.combat.hammerCenters.clear();
    s.conveyors.tubSpawns.front().x = s.level.playerSpawn.x;
    s.reset();
    s.step(10);
    check(s.tubs().empty(), "spawner waits while Mario overlaps its hitbox");
    s.conveyors.tubSpawns.front().x = 70;
    s.level.playerSpawn.y = 140;
    s.reset();
    s.step(20, {1, 0, true});
    s.step(30);
    check(s.count(Type::CementTubSpawned) == 1 && s.count(Type::PlayerJumpedOverCementTub) == 0,
          "a tub on another floor earns no clearance");
}

void fireballsKongAndTransition() {
    using Type = GameplayEventType;
    CombatConfig enemy;
    enemy.fireball.emergeDuration = 0;
    enemy.fireball.ladderPercent = 100;
    enemy.fireball.pursuitPercent = 0;
    Scenario s(enemy);
    s.level.playerSpawn = {180, 140};
    s.conveyors.belts.push_back({2, 15, 1, 1});
    s.conveyors.kong = ConveyorKongPlacement{2, 175, 168, 180, 1, 0.2};
    s.conveyors.ladders = {{0, 12, 56, 0.27, 0.25}};
    s.barrels.throwers = {{{90, 140}, {95, 140}, 1}};
    s.combat.fireballSpawns = {{{40, 180}, 1}};
    s.combat.fireballLadders = {0};
    s.combat.timedFireballs = {{0, 0, 0, std::nullopt}};
    s.markers.goals = {{{168, 139, 26, 3}, 2, std::nullopt}};
    s.reset();
    check(s.game.conveyors().kong()->beating && !s.game.barrels().spawn(s.live(), s.barrels, {}, s.events),
          "conveyor Kong starts chest beat and disallows barrel requests");
    s.step(16);
    const auto& fireball = s.game.combat().fireballs().front();
    check(near(s.game.conveyors().kong()->feet.x, 179) && !s.game.conveyors().kong()->beating &&
          fireball.state() == FireballState::ClimbingUp, "fireball reaches ladder while Kong is riding and harmless");
    s.step(45);
    check(!s.live().ladders[0].connected() && fireball.state() == FireballState::ClimbingUp &&
          fireball.feet().y > 140 && s.game.conveyors().kong()->feet.x <= 180,
          "fireball cannot exit a disconnected ladder and Kong stays in bounds");
    for (int i = 0; i < 150 && fireball.state() == FireballState::ClimbingUp; ++i) {
        s.step();
    }
    check(near(fireball.feet().y, 140), "fireball exits when the ladder reconnects");
    check(s.game.conveyors().kong()->feet.x >= 168 && s.game.player().deathCause() == DeathCause::None &&
          s.count(Type::BarrelSpawned) == 0 &&
          s.count(Type::StageGoalReached) == 1,
          "Kong moves harmlessly across the upper belt and its goal triggers once");
    const Point origin = s.game.conveyors().kong()->feet;
    check(s.game.startSequence({CharacterSequenceKind::KongDeparture, 1.0, std::nullopt,
                                SequenceTravel{0, {55, 95}, {10, 0}}}, s.barrels) &&
          near(s.game.objectives().sequence().throwerFeet(0)->x, origin.x), "departure starts at moving actor position");
    s.step(65);
    check(s.count(Type::CharacterSequenceCompleted) == 1 && near(s.game.conveyors().kong()->feet.x, origin.x),
          "presentation freezes apparatus and emits one completion");

    s.conveyors = {};
    s.combat = {};
    s.level.playerSpawn = {30, 140};
    s.markers = {};
    s.reset();
    check(!s.game.conveyors().kong() && s.tubs().empty() && s.game.combat().fireballs().empty() &&
          s.live().platforms[0].surfaceVelocity == 0 && !s.live().ladders[0].visibleTopY &&
          s.game.barrels().spawn(s.live(), s.barrels, {}, s.events), "transition clears live geometry and restores barrel releases");
    s.step(260);
    check(s.count(Type::BarrelSpawned) >= 2, "regular stage still releases automatic barrels");
}
}  // namespace

int main() {
    try {
        motion();
        measureLabBeltSpeed();
        telescopingLadders();
        tubRoutingAndOil();
        tubEncounters();
        fireballsKongAndTransition();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
