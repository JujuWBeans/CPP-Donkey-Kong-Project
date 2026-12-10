#include "gameplay/ElevatorLab.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
using Event = GameplayEventType;

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool near(double first, double second) { return surface_collision::near(first, second); }

struct Scenario {
    LevelGeometry level{{0, 0, 224, 256}, {38, 180}, {{{15, 180}, {60, 180}}}, {}};
    ElevatorCourse elevators;
    ConveyorCourse conveyors;
    BarrelCourse barrels;
    CombatCourse combat;
    StageMarkers markers;
    StageGameplay game;
    std::vector<GameplayEvent> events;

    explicit Scenario(CombatConfig config = {}) : game({}, {}, config) {}

    void reset() { game.reset(level, barrels, combat, markers, events, conveyors, elevators); }

    void step(int ticks = 1, PlayerInput input = {}, int difficulty = 1,
              StageTickMode mode = StageTickMode::Active) {
        for (int i = 0; i < ticks; ++i) {
            game.update(level, barrels, input, {0, difficulty}, tick, events, mode);
            input.jumpPressed = false;
        }
    }

    const Player& player() const { return game.player(); }
    const LevelGeometry& live() const { return game.geometry(level); }
    const auto& springs() const { return game.elevators().springs().springs(); }
    const PlatformSurface& lift(std::size_t id) const { return *surface_collision::elevatorById(live(), id); }

    int count(Event type) const {
        return static_cast<int>(std::count_if(events.begin(), events.end(), [type](const auto& event) {
            return event.type == type;
        }));
    }
};

void ridingAndCirculation() {
    Scenario s;
    s.elevators.shafts = {{65, 30, 5, 50, 230, 60, -1, 3, 60, 20},
                          {130, 30, 5, 50, 230, 60, 1, 3, 60, 20}};
    s.level.playerSpawn = {76, 210};
    s.reset();
    check(s.player().supportingElevator() == 0 && s.game.elevators().platforms().size() == 6,
          "reset attaches the initial rider by stable ID");
    s.step(10);
    check(near(s.lift(0).left.y, 200) && near(s.lift(0).elevator->previousY, 201) &&
          near(s.lift(0).left.y - s.lift(1).left.y, 60) && near(s.lift(3).left.y, 80),
          "shafts move in opposite directions at their configured spacing");
    check(near(s.player().feet().y, 200) && near(s.player().feet().x, 76) && s.player().grounded(),
          "ascending lift moves rider vertically once");
    s.step(6, {1});
    check(near(s.player().feet().x, 81.6) && near(s.player().feet().y, 194) && s.player().supportingElevator() == 0,
          "walking preserves moving support and relative foot contact");
    s.step(24);
    check(s.lift(2).elevator->recycled && s.lift(2).elevator->id == 2 && near(s.lift(2).left.y, 230) &&
          near(s.lift(2).left.y - s.lift(0).left.y, 60), "cyclic travel preserves stable IDs and spacing");
    s.step();
    check(!s.lift(2).elevator->recycled && near(s.lift(2).left.y, 229), "new deck starts at the opposite end");

    s.level.playerSpawn = {145, 70};
    s.reset();
    s.step(62);
    check(s.player().supportingElevator() == 3 && near(s.player().feet().y, 132) &&
          s.player().fallDistance() == 0.0 && s.player().deathCause() == DeathCause::None,
          "riding downward by more than a safe fall does not cause damage");
    s.step(20, {}, 1, StageTickMode::Paused);
    check(near(s.lift(3).left.y, 132) && near(s.player().feet().y, 132), "pause freezes lifts and rider");
}

void landingsAndSeams() {
    const auto moving = [](double previous, double current) {
        return LevelGeometry{{0, 0, 224, 256}, {},
                             {{{70, current}, {100, current}, 0, ElevatorMotion{4, previous}}}, {}};
    };
    using surface_collision::firstPlayerLanding;
    const auto up = firstPlayerLanding(moving(102, 98), {85, 100}, {86, 99}, nullptr, 0.0);
    const auto down = firstPlayerLanding(moving(100, 102), {85, 99}, {86, 105}, nullptr, 0.0);
    check(up && up->elevator == 4 && near(up->feet.y, 98) && near(up->feet.x, 85 + 2.0 / 3.0),
          "ascending lift intercepts Mario even when he is moving upward more slowly");
    check(down && near(down->feet.y, 102) && near(down->impactY, 100.5),
          "descending lift separates fall impact from its remaining supported displacement");
    check(!firstPlayerLanding(moving(100, 102), {65, 99}, {69, 105}, nullptr, 0.0) &&
          !firstPlayerLanding(moving(100, 98), {85, 103}, {85, 104}, nullptr, 0.0),
          "near misses and arrivals from below remain airborne");

    Scenario s;
    s.level.platforms = {{{100, 130}, {155, 130}}};
    s.level.playerSpawn = {99.5, 129};
    s.elevators.shafts = {{70, 30, 5, 90, 210, 60, 1, 1, 0, 39}};
    s.reset();
    s.step(1, {1});
    check(s.player().grounded() && !s.player().supportingElevator() && s.player().feet().x > 100 &&
          near(s.player().feet().y, 130), "Mario walks from an aligned lift onto fixed ground");
    s.step();
    check(near(s.player().feet().y, 130), "fixed floor receives no later vertical carry");

    s.level.playerSpawn = {100.5, 130};
    s.reset();
    s.step(1, {-1});
    check(s.player().supportingElevator() == 0, "Mario can walk onto an aligned elevator");
    s.step();
    check(near(s.player().feet().y, 131), "the newly acquired support moves Mario on the next tick");
    s.step(1, {1, 0, true});
    check(s.player().state() == PlayerState::Jumping && !s.player().supportingElevator() &&
          near(s.player().velocity().y, -108), "jump releases support without inheriting platform velocity");
    s.step(36);
    check(s.player().grounded() && !s.player().supportingElevator() && near(s.player().feet().y, 130),
          "a jump from an elevator lands on a stationary platform");

    const auto& lab = elevatorLab();
    s.game.reset(lab.geometry, lab.barrels, lab.combat, lab.markers, s.events, {}, lab.elevators);
    s.game.update(lab.geometry, lab.barrels, {1, 0, true}, {}, tick, s.events);
    for (int i = 0; i < 32 && !s.player().supportingElevator(); ++i) {
        s.game.update(lab.geometry, lab.barrels, {}, {}, tick, s.events);
    }
    check(s.player().supportingElevator().has_value() && s.player().deathCause() == DeathCause::None,
          "the actual lab supports the initial jump from ground onto its ascending lift");

    s.level.platforms.clear();
    s.level.playerSpawn = {89, 160};
    s.elevators.shafts = {{70, 20, 5, 80, 220, 30, -1, 1, 0, 60},
                          {94, 27, 5, 80, 220, 15, 1, 1, 0, 77}};
    s.reset();
    s.step(1, {1, 0, true});
    for (int i = 0; i < 40 && !s.player().grounded(); ++i) {
        s.step();
    }
    check(s.player().supportingElevator() == 1 && near(s.player().feet().y, s.lift(1).left.y) &&
          s.player().deathCause() == DeathCause::None, "a jump can cross from an ascending to a descending lift");
}

void retirementAndFalls() {
    Scenario s;
    s.elevators.shafts = {{70, 30, 5, 100, 200, 60, -1, 1, 0, 99}};
    s.level.playerSpawn = {85, 101};
    s.reset();
    s.step();
    check(s.player().deathCause() == DeathCause::ElevatorBoundary && near(s.player().feet().y, 101) &&
          s.count(Event::PlayerDeathStarted) == 1 && !s.player().supportingElevator(),
          "carrying a rider to a lethal endpoint invokes the shared death sequence without teleporting");
    s.step(80);
    check(s.count(Event::PlayerDeathAnimationCompleted) == 1 && near(s.lift(0).left.y, 200),
          "death freezes the lift after circulation and emits one completion");

    s.elevators.shafts[0].lethalRetirement = false;
    s.reset();
    s.step();
    check(s.player().state() == PlayerState::Falling && s.player().feet().y > 101 && s.player().feet().y < 102,
          "safe endpoint detaches the rider before the platform is recycled");
    s.elevators.shafts[0].circulate = false;
    s.reset();
    s.step(5);
    check(!s.lift(0).elevator->active && near(s.lift(0).left.y, 100), "noncirculating lift retires at its endpoint");

    s.elevators.shafts = {{70, 30, 5, 60, 200, 30, 1, 1, 0, 20}};
    s.level.platforms = {{{104, 175}, {194, 175}}};
    s.level.playerSpawn = {99, 80};
    s.reset();
    s.step(65, {1});
    check(s.player().deathCause() == DeathCause::Fall && s.count(Event::PlayerDeathStarted) == 1,
          "walking off a lift uses unsupported fall distance and ordinary lethal landings");

    s.level.playerSpawn = {85, 80};
    s.elevators.lethalRegions = {{78, 84, 14, 26}};
    s.reset();
    s.step(30);
    check(s.player().deathCause() == DeathCause::LethalRegion && s.events.back().placementIndex == 0,
          "authored lethal region is swept against a rider and reports its placement");
}

SpringPlacement testSpring(Point origin) {
    SpringPlacement spring;
    spring.origin = origin;
    spring.minOffset = spring.maxOffset = 0;
    spring.firstDelay = 0;
    spring.retireX = 170;
    spring.removalY = 254;
    spring.intervals = {10, 10, 10, 10, 10};
    return spring;
}

void springPatterns() {
    Scenario s;
    auto spring = testSpring({25, 100});
    spring.minOffset = 2;
    spring.maxOffset = 17;
    spring.bouncePeriod = 0.3;
    spring.retireX = 92;
    spring.removalY = 128;
    spring.intervals = {0.6, 0.5, 0.45, 0.4, 0.3};
    s.elevators.springs = {spring};
    s.elevators.maxSprings = 1;
    s.reset();
    s.step();
    const auto first = s.springs().front();
    check(first.offset >= 2 && first.offset < 17 && near(first.feet.x, 25 + first.offset), "seed offsets the spawn within authored bounds");
    s.step(9);
    check(near(s.springs().front().feet.x, first.feet.x + 18) && near(s.springs().front().feet.y, 87),
          "spring advances at a fixed speed and follows the same analytic apex");
    s.step(9);
    check(near(s.springs().front().feet.y, 100) && near(s.springs().front().feet.x, first.feet.x + 36),
          "bounce cycle returns to its start height with constant stride");
    s.step(5, {}, 1, StageTickMode::Paused);
    check(near(s.springs().front().feet.x, first.feet.x + 36), "pause freezes spring trajectory and scheduler");
    s.step(90);
    check(s.count(Event::SpringRemoved) == 2 && s.springs().size() == 1 && s.springs().front().id == 3,
          "retirement consumes each spring once and releases capacity without reusing IDs");

    s.reset();
    s.step();
    check(near(s.springs().front().offset, first.offset), "same seed and inputs replay an attempt");
    ++s.elevators.seed;
    s.reset();
    s.step();
    check(!near(s.springs().front().offset, first.offset), "an authored attempt seed changes the horizontal pattern");

    s.elevators.maxSprings = 7;
    s.elevators.springs[0].retireX = 192;
    s.reset();
    s.step(27);
    check(s.count(Event::SpringSpawned) == 1, "low difficulty uses its authored release interval");
    s.reset();
    s.step(27, {}, 5);
    check(s.count(Event::SpringSpawned) == 2, "harder difficulty changes cadence without changing trajectory");
}

void springCollisions() {
    Scenario s;
    s.level.platforms = {{{20, 180}, {200, 180}}, {{20, 140}, {200, 140}}};
    s.level.playerSpawn = {50, 180};
    auto spring = testSpring({70, 180});
    spring.direction = -1;
    spring.speed = 24;
    spring.bounceHeight = 0;
    spring.retireX = 20;
    s.elevators.springs = {spring};
    s.reset();
    s.step();
    s.step(34, {1, 0, true});
    check(s.count(Event::PlayerJumpedOverSpring) == 1 && s.player().grounded() &&
          s.player().deathCause() == DeathCause::None, "one spring clearance is awarded after a safe landing");
    s.step(15);
    check(s.count(Event::PlayerJumpedOverSpring) == 1, "the clearance does not repeat after landing");

    s.reset();
    s.step(20, {1});
    check(s.player().deathCause() == DeathCause::Spring && s.count(Event::PlayerDeathStarted) == 1,
          "a walking body collision is lethal");

    s.level.playerSpawn.y = 140;
    s.reset();
    s.step(35, {1, 0, true});
    check(s.count(Event::PlayerJumpedOverSpring) == 0 && s.player().deathCause() == DeathCause::None,
          "jumping on another floor does not score");

    s.level.playerSpawn = {50, 180};
    s.level.ladders = {{50, 10, 140, 180}};
    s.elevators.springs[0].origin = {70, 164};
    s.elevators.springs[0].speed = 60;
    s.reset();
    s.step(3, {0, -1});
    check(s.player().state() == PlayerState::Climbing, "Mario is attached before the spring arrives");
    s.step(20, {0, -1});
    check(s.player().deathCause() == DeathCause::Spring && s.count(Event::PlayerDeathStarted) == 1,
          "spring sweep kills a climbing Mario with matching head and body position");

    s.elevators.shafts = {{68, 25, 5, 90, 210, 30, -1, 1, 0, 80}};
    s.level.playerSpawn = {80, 130};
    s.elevators.springs[0].origin = {105, 115};
    s.reset();
    s.step(6);
    check(s.player().supportingElevator() == 0, "Mario rides the lift before spring contact");
    s.step(20);
    check(s.player().deathCause() == DeathCause::Spring && s.count(Event::PlayerDeathStarted) == 1,
          "vertical rider displacement is included in the spring body sweep");

    s.level.playerSpawn = {50, 180};
    s.elevators.springs[0].origin = {100, 180};
    s.elevators.springs[0].speed = 6600;
    s.reset();
    s.step(2);
    check(s.player().deathCause() == DeathCause::Spring, "fast spring collision sweeps through the body between frames");

    s.level.playerSpawn = {50, 165};
    s.elevators.springs[0].speed = 72;
    s.elevators.springs[0].origin = {66, 172};
    s.reset();
    check(s.player().state() == PlayerState::Falling, "Mario starts above the spring route");
    s.step(12);
    check(s.player().deathCause() == DeathCause::Spring, "falling Mario can collide with the approaching spring");
}

void springContactTicks() {
    Scenario s;
    auto spring = testSpring({70, 100});
    spring.speed = 110;
    spring.bouncePeriod = 0.40;
    spring.retireX = 158;
    s.elevators.springs = {spring};
    s.reset();
    s.step();
    s.step(23);
    check(s.count(Event::SpringBounced) == 0, "a spring impact cannot occur before the bottom");
    s.step();
    check(s.count(Event::SpringBounced) == 1 && near(s.springs().front().feet.x, 114) &&
          near(s.springs().front().phase, 0), "first impact happens on the 24th tick");
    s.step(24);
    check(s.count(Event::SpringBounced) == 2 && near(s.springs().front().feet.x, 158) &&
          s.springs().front().state == SpringState::Retiring, "second impact retires exactly at the route limit");
    s.step();
    check(s.count(Event::SpringBounced) == 2 && near(s.springs().front().feet.x, 158) &&
          near(s.springs().front().feet.y, 103), "retirement drops without more horizontal travel");
}

void integrationAndReset() {
    Scenario s;
    s.elevators.shafts = {{60, 28, 5, 110, 230, 60, -1, 1, 0, 50}};
    s.level.playerSpawn = {76, 180};
    s.elevators.kong = ElevatorKongPlacement{{38, 180}, -1};
    s.barrels.throwers = {{{25, 180}, {31, 180}, 1}};
    s.combat.fireballSpawns = {{{76, 180}, 1}, {{45, 180}, 1}};
    s.combat.timedFireballs = {{1, 0.08, 0}};
    s.markers.collectibles = {{CollectibleKind::Purse, {76, 153}}};
    s.reset();
    check(!s.game.barrels().spawn(s.live(), s.barrels, {}, s.events) && s.game.combat().hammer().pickups().empty(),
          "elevator Kong disables ordinary releases and empty hammer configuration has no fallback");
    check(!s.game.combat().spawnFireball(s.live(), s.events, 0), "fireball cannot spawn on the moving floor");
    s.step(54);
    check(s.count(Event::ItemCollected) == 1 && s.count(Event::FireballSpawned) == 1 &&
          near(s.game.combat().fireballs()[0].feet().y, 180) && s.game.combat().fireballs()[0].feet().x <= 60.0,
          "the rider collects an item and a timed fireball stays on its stationary route");
    check(near(s.game.elevators().kong()->feet.x, 38) && !s.game.elevators().kong()->beating &&
          s.game.startSequence({CharacterSequenceKind::KongDeparture, 0.2, std::nullopt,
                                SequenceTravel{0, {30, 102}}}, s.barrels),
          "stationary Kong holds an authored anchor and starts existing departure cue");
    const double before = s.lift(0).left.y;
    s.step(25);
    check(near(s.lift(0).left.y, before) && s.count(Event::CharacterSequenceCompleted) == 1,
          "presentation freezes elevator gameplay and completes once");

    s.elevators = {};
    s.level.playerSpawn = {38, 180};
    s.combat = {};
    s.combat.hammerCenters = {{38, 172}};
    s.conveyors.belts = {{0, 18}};
    s.reset();
    const double x = s.player().feet().x;
    s.step(6);
    check(s.game.elevators().platforms().empty() && s.springs().empty() && s.live().platforms.size() == 1 &&
          !s.player().supportingElevator() && near(s.player().feet().x - x, 1.8) && s.game.combat().hammer().active(),
          "transition clears elevators and spring state and restores conveyor and hammer behavior");
    s.conveyors = {};
    s.combat = {};
    s.reset();
    check(!s.game.combat().hammer().active() && s.game.barrels().spawn(s.live(), s.barrels, {}, s.events),
          "a normal stage resets the hammer and restores barrel release permission");
}
}  // namespace

int main() {
    try {
        ridingAndCirculation();
        landingsAndSeams();
        retirementAndFalls();
        springPatterns();
        springCollisions();
        springContactTicks();
        integrationAndReset();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
