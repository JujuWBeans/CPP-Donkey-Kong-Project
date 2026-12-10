#include "gameplay/StageCombat.hpp"
#include "gameplay/MovementLab.hpp"
#include "levels/StageMarkers.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
const LevelGeometry floorLevel{{0, 0, 224, 256}, {50, 180}, {{{10, 180}, {210, 180}}}, {}};
const HazardInput noAuto{0, 1, false, false};

void check(bool condition, const char* reason) {
    if (!condition) {
        throw std::runtime_error(reason);
    }
}

int count(const std::vector<GameplayEvent>& events, GameplayEventType type) {
    return static_cast<int>(std::count_if(events.begin(), events.end(),
        [type](const auto& event) { return event.type == type; }));
}

void step(StageCombat& combat, Player& player, BarrelHazards& barrels, const LevelGeometry& level,
          const BarrelCourse& course, std::vector<GameplayEvent>& events, int ticks,
          PlayerInput input = {}, HazardInput options = noAuto) {
    for (int i = 0; i < ticks; ++i) {
        combat.update(player, barrels, level, course, input, options, tick, events);
        input.jumpPressed = false;
    }
}

void oilAndPopulation() {
    std::vector<GameplayEvent> events;
    OilDrum oil({0.15, 0.3, 0.1});
    check(!oil.lit() && oil.advance(1) == 0, "oil begins unlit");
    oil.acceptBlue(1, 0, 2, events);
    oil.acceptBlue(1, 0, 2, events);
    oil.acceptBlue(2, 0, 2, events);
    oil.acceptBlue(3, 0, 2, events);
    check(oil.state() == OilState::Igniting && oil.pending() == 2 &&
          count(events, GameplayEventType::OilDrumIgnited) == 1,
          "ignition, duplicate rejection and pending-capacity reservation");
    check(oil.advance(0.12) == 0 && oil.advance(0.05) == 1 && oil.state() == OilState::Burning &&
          oil.advance(0.14) == 1 && oil.advance(1) == 0, "staged requests use fixed delay and emit once");
    oil.reset();
    check(!oil.lit() && oil.pending() == 0, "oil reset clears the timer and requests");
    for (std::size_t arrival = 1; arrival <= 4096; ++arrival) {
        events.clear();
        oil.acceptBlue(arrival, 0, 2, events);
        oil.acceptBlue(arrival, 0, 2, events);
        check(oil.pending() == 1 && oil.advance(1.0) == 1,
              "successive ticks each accept one request and ignore same-batch duplicates");
    }

    const LevelGeometry level{{0, 0, 224, 256}, {25, 200},
                              {{{10, 200}, {210, 200}}, {{10, 100}, {210, 100}}}, {}};
    const BarrelCourse course{{{{70, 100}, {80, 100}, 1, 0}}, {}, {{76, 185, 8, 15}}};
    const CombatCourse placements{{{{90, 200}, 1}}, {}, {}, {0}};
    HazardConfig quick;
    quick.thrower.initialDelay = 0.0;
    quick.thrower.prepareDuration = tick;
    quick.thrower.holdDuration = tick;
    BarrelHazards barrels(quick);
    StageCombat combat;
    Player player;
    player.reset(level);
    combat.reset(placements, course);
    events.clear();
    const HazardInput autoOn{0, 1, false, true};
    step(combat, player, barrels, level, course, events, 6, {}, autoOn);
    check(barrels.barrels().front().color() == BarrelColor::Blue, "automatic opener is blue");
    step(combat, player, barrels, level, course, events, 100);
    check(combat.oilDrums().front().lit() && combat.fireballs().size() == 1 &&
          count(events, GameplayEventType::BlueBarrelReachedOil) == 1 &&
          count(events, GameplayEventType::FireballSpawned) == 1, "opener ignites and produces one fireball");

    BarrelCourse floorRelease = course;
    floorRelease.throwers.front().releaseContact = {60, 200};
    barrels.spawn(level, floorRelease, {}, events);
    step(combat, player, barrels, level, course, events, 31);
    check(barrels.barrels().empty() && count(events, GameplayEventType::FireballSpawned) == 1 &&
          combat.oilDrums().front().pending() == 0, "a wooden barrel is consumed without a fireball");
    barrels.spawn(level, floorRelease, {BarrelColor::Blue, BarrelTrajectory::Rolling}, events);
    step(combat, player, barrels, level, course, events, 65);
    check(combat.fireballs().size() == 2, "a later blue arrival creates a second fireball");

    for (int i = 0; i < 3; ++i) {
        check(combat.spawnFireball(level, events), "fill remaining fireball slots");
    }
    check(!combat.spawnFireball(level, events) && combat.fireballs().size() == 5, "default cap is five");
    barrels.reset();
    step(combat, player, barrels, level, course, events, 5, {}, autoOn);
    check(barrels.barrels().front().color() == BarrelColor::Wood, "auto blue selection defers at cap");
    barrels.reset();
    barrels.spawn(level, floorRelease, {BarrelColor::Blue, BarrelTrajectory::Rolling}, events);
    step(combat, player, barrels, level, course, events, 35);
    check(combat.oilDrums().front().pending() == 0 && combat.fireballs().size() == 5 &&
          count(events, GameplayEventType::BlueBarrelReachedOil) == 3,
          "an in-flight blue arrival is still consumed and cannot overflow the cap");
    combat.reset(placements, course);
    check(combat.fireballs().empty() && !combat.oilDrums().front().lit(), "stage reset clears fireballs and oil");
    combat.reset({{{{90, 199}, 1}}, {}, {}, {}}, {});
    check(!combat.spawnFireball(level, events), "unsupported spawn is rejected");
}

void fireballTraversal() {
    LevelGeometry level{{0, 0, 224, 256}, {12, 200},
                        {{{12, 200}, {45, 200}}, {{45, 200}, {90, 182}}, {{12, 145}, {120, 145}}},
                        {{60, 10, 145, 194}}};
    FireballConfig config;
    config.emergeDuration = tick;
    config.ladderPercent = 100;
    config.pursuitPercent = 0;
    config.difficultyStep = 0;
    std::mt19937 random(3153);
    Fireball up(1, {30, 200}, 1, config);
    bool sawUp = false;
    for (int i = 0; i < 200; ++i) {
        up.update(level, {0}, sawUp ? Point{60, 220} : Point{60, 145}, 1, config, random, tick);
        sawUp = sawUp || up.state() == FireballState::ClimbingUp;
        if (sawUp && up.state() == FireballState::Walking) {
            break;
        }
    }
    check(sawUp && up.feet().x == 60 && up.feet().y == 145, "slope crossing and committed up traversal");
    Fireball down(2, {50, 145}, 1, config);
    bool sawDown = false;
    bool sawEdge = false;
    for (int i = 0; i < 280; ++i) {
        down.update(level, {0}, {60, 200}, 1, config, random, tick);
        sawDown = sawDown || down.state() == FireballState::ClimbingDown;
        sawEdge = sawEdge || down.lastDecision() == FireballDecision::EdgeTurn;
        check(down.feet().x >= 12 && down.feet().x <= 120, "enemy stays on traversable bounds");
    }
    check(sawDown && sawEdge && down.feet().y >= 182, "down traversal and edge turn resume walking");
    level.ladders[0].complete = false;
    Fireball broken(3, {50, 145}, 1, config);
    for (int i = 0; i < 100; ++i) {
        broken.update(level, {0, 900}, {60, 200}, 1, config, random, tick);
    }
    check(broken.feet().y == 145, "incomplete and unknown ladders are rejected");

    config = {};
    config.decisionInterval = tick;
    config.emergeDuration = tick;
    int low = 0, high = 0;
    for (unsigned int seed = 0; seed < 600; ++seed) {
        std::mt19937 a(seed), b(seed), replay(seed);
        Fireball easy(4, {50, 180}, 1, config), hard = easy, repeated = easy;
        for (int i = 0; i < 2; ++i) {
            easy.update(floorLevel, {}, {20, 180}, 1, config, a, tick);
            hard.update(floorLevel, {}, {20, 180}, 5, config, b, tick);
            repeated.update(floorLevel, {}, {20, 180}, 5, config, replay, tick);
        }
        check(hard.state() == repeated.state() && hard.feet().x == repeated.feet().x, "seeded enemy replay");
        low += easy.lastDecision() == FireballDecision::PursuitTurn;
        high += hard.lastDecision() == FireballDecision::PursuitTurn;
    }
    check(low > 0 && high > low + 75 && high < 600, "difficulty raises pursuit without forcing it");
}

void defaultHammerSwing() {
    Hammer hammer;
    Player player;
    player.reset(floorLevel);
    hammer.reset({{50, 170}});
    std::vector<GameplayEvent> events;
    check(hammer.collect(player, player, events), "collect the default hammer");

    for (int frame = 0; frame < 512; ++frame) {
        const bool forward = (frame / 8) % 2 != 0;
        check(hammer.active() && (hammer.pose() == HammerPose::Forward) == forward,
              "the default swing changes on every eighth fixed tick");
        if (forward) {
            check(hammer.attackBox(player.feet(), Facing::Right).x > player.feet().x &&
                  hammer.attackBox(player.feet(), Facing::Left).x < player.feet().x,
                  "the live forward swing uses mirrored attack boxes");
        }
        hammer.advance(1.0 / 60.0, events);
    }
    hammer.advance(1.0 / 60.0, events);
    check(!hammer.active() && count(events, GameplayEventType::HammerExpired) == 1,
          "the power-up expires once after exactly 512 ticks");
}

void hammerAndDeath() {
    const LevelGeometry level{{0, 0, 224, 256}, {50, 180},
                              {{{10, 180}, {210, 180}}, {{10, 138}, {210, 138}}},
                              {{50, 10, 138, 180}}};
    const CombatCourse course{{{{59, 180}, -1}}, {}, {{50, 170}, {175, 170}}, {}};
    const BarrelCourse release{{{{80, 180}, {59, 180}, -1}}, {}};
    CombatConfig config;
    config.hammer = {0.25, 0.05};
    config.fireball.emergeDuration = 2 * tick;
    StageCombat combat(config);
    Player player;
    BarrelHazards barrels;
    std::vector<GameplayEvent> events;
    combat.reset(course, release);
    player.reset(level);
    step(combat, player, barrels, level, release, events, 1);
    check(combat.hammer().active() && combat.hammer().pose() == HammerPose::Raised &&
          !combat.hammer().pickups()[0].available && combat.hammer().pickups()[1].available,
          "contact collects a single independent pickup");
    step(combat, player, barrels, level, release, events, 4, {0, -1, true});
    check(player.grounded() && combat.hammer().pose() == HammerPose::Forward &&
          combat.hammer().attackBox(player.feet(), Facing::Right).x > player.feet().x &&
          combat.hammer().attackBox(player.feet(), Facing::Left).x < player.feet().x,
          "hammer blocks new jumps and climbs and mirrors the live pose");
    step(combat, player, barrels, level, release, events, 18);
    check(!combat.hammer().active() && count(events, GameplayEventType::HammerExpired) == 1 &&
          count(events, GameplayEventType::HammerCollected) == 1, "one pickup and one expiration");
    step(combat, player, barrels, level, release, events, 1, {0, 0, true});
    check(player.state() == PlayerState::Jumping, "jump restored after expiry");

    combat.reset({{}, {}, {{50, 153}}, {}}, release);
    player.reset(level);
    events.clear();
    step(combat, player, barrels, level, release, events, 7, {0, 0, true});
    check(player.state() == PlayerState::Jumping && !combat.hammer().active() &&
          !combat.hammer().pickups().front().available &&
          count(events, GameplayEventType::HammerCollected) == 0,
          "airborne contact reserves the pickup without starting a swing");
    for (int i = 0; i < 60 && !player.grounded(); ++i) {
        step(combat, player, barrels, level, release, events, 1);
    }
    check(player.grounded() && combat.hammer().active() &&
          combat.hammer().remaining() == config.hammer.duration &&
          count(events, GameplayEventType::HammerCollected) == 1, "safe landing starts the full hammer timer once");

    combat.reset({{}, {}, {{50, 153}}, {}}, release);
    player.reset(level);
    events.clear();
    step(combat, player, barrels, level, release, events, 7, {0, 0, true});
    check(combat.kill(player, DeathCause::Other, events), "the player can die with a pending pickup");
    step(combat, player, barrels, level, release, events, 75);
    check(!combat.hammer().active() && count(events, GameplayEventType::HammerCollected) == 0,
          "death cancels the pending hammer without activation");

    for (const auto barrel : {BarrelRelease{}, BarrelRelease{BarrelColor::Blue, BarrelTrajectory::Rolling},
                            BarrelRelease{BarrelColor::Wood, BarrelTrajectory::Downward}}) {
        player.reset(level);
        combat.reset(course, release);
        barrels.reset();
        events.clear();
        step(combat, player, barrels, level, release, events, 5);
        check(barrels.spawn(level, release, barrel, events), "place barrel inside forward phase");
        step(combat, player, barrels, level, release, events, 3);
        check(count(events, GameplayEventType::HazardDestroyedByHammer) == 1 && barrels.barrels().empty() &&
              player.grounded() && !combat.flashes().empty(), "forward strike beats body contact for each barrel");
    }

    combat.reset(course, release);
    player.reset(level);
    barrels.reset();
    events.clear();
    // Start emergence early enough for the first interactive frame to meet the forward pose.
    step(combat, player, barrels, level, release, events, 3);
    check(combat.spawnFireball(level, events), "add a fireball for the strike test");
    step(combat, player, barrels, level, release, events, 4);
    check(combat.fireballs().empty() && count(events, GameplayEventType::HazardDestroyedByHammer) == 1 &&
          events.back().hazard == HazardKind::Fireball && player.grounded(),
          "fireball strike removes the enemy and reports its type");

    combat.reset(course, release);
    player.reset(level);
    barrels.reset();
    events.clear();
    step(combat, player, barrels, level, release, events, 1);
    barrels.spawn(level, release, {}, events);
    step(combat, player, barrels, level, release, events, 1);
    check(player.state() == PlayerState::Dying && player.deathCause() == DeathCause::Barrel &&
          !combat.hammer().active(), "a raised hammer leaves a rolling barrel's lane vulnerable");
    const auto frozen = player.feet();
    check(!combat.kill(player, DeathCause::Other, events), "death cannot start twice");
    step(combat, player, barrels, level, release, events, 100, {1, -1, true});
    check(player.state() == PlayerState::Dead && player.feet().x == frozen.x &&
          count(events, GameplayEventType::PlayerDeathStarted) == 1 &&
          count(events, GameplayEventType::PlayerDeathAnimationCompleted) == 1,
          "death locks movement and reports completion once");
    player.reset(level);
    combat.reset({{{{59, 180}, -1}}, {}, {}, {}}, release);
    barrels.reset();
    barrels.setEnabled(false);
    events.clear();
    combat.spawnFireball(level, events);
    step(combat, player, barrels, level, release, events, 6);
    check(player.deathCause() == DeathCause::Fireball,
          "unprotected fireball contact works in a stage with barrels disabled");
}

void fallsAndClearance() {
    const BarrelCourse noRelease{};
    StageCombat combat;
    Player player;
    BarrelHazards barrels;
    std::vector<GameplayEvent> events;
    for (const bool safe : {true, false}) {
        const double floor = safe ? 120 : 180;
        const LevelGeometry level{{0, 0, 224, 256}, {50, 100},
                                  {{{10, 100}, {50, 100}}, {{10, floor}, {200, floor}}}, {}};
        player.reset(level);
        combat.reset({}, noRelease);
        step(combat, player, barrels, level, noRelease, events, 50, {1});
        check(safe ? player.grounded() : player.deathCause() == DeathCause::Fall,
              "short landing is safe and excessive drop is fatal");
    }
    auto noFloor = floorLevel;
    noFloor.platforms.clear();
    player.reset(noFloor);
    combat.reset({}, noRelease);
    step(combat, player, barrels, noFloor, noRelease, events, 100);
    check(player.deathCause() == DeathCause::OutOfBounds, "leaving the playfield has its own cause");

    PlayerConfig jump;
    jump.jumpSpeed = 135;
    jump.jumpHeightScale = 1.0;
    Player jumper(jump);
    auto level = floorLevel;
    level.playerSpawn = {80, 180};
    CombatConfig config;
    config.fireball.emergeDuration = tick;
    config.fireball.decisionInterval = 5;
    StageCombat arena(config);
    arena.reset({{{{105, 180}, -1}}, {}, {}, {}}, noRelease);
    jumper.reset(level);
    events.clear();
    arena.spawnFireball(level, events);
    step(arena, jumper, barrels, level, noRelease, events, 1);
    step(arena, jumper, barrels, level, noRelease, events, 42, {1, 0, true});
    check(jumper.grounded() && jumper.deathCause() == DeathCause::None &&
          count(events, GameplayEventType::PlayerJumpedOverFireball) == 1,
          "eligible fireball clearance scores once on safe landing");
}

void stagePlacements() {
    LevelGeometry level = floorLevel;
    const StageMarkers markers{{{20, 180}, {40, 180}}, {{70, 180}, {90, 180}}, {}, {}};
    check(!StageMarkers{}.selectPlayerStart(level, 0) && markers.selectPlayerStart(level, 1) &&
          level.playerSpawn.x == 40, "stage chooses a player start and can omit active placements");
    Player player;
    player.reset(level);
    BarrelHazards barrels;
    StageCombat combat;
    const BarrelCourse noObjects{};
    combat.reset({}, noObjects);
    std::vector<GameplayEvent> events;
    step(combat, player, barrels, level, noObjects, events, 250, {}, {});
    check(barrels.emitters().empty() && barrels.barrels().empty() && combat.oilDrums().empty() &&
          combat.hammer().pickups().empty() && !combat.spawnFireball(level, events) && events.empty(),
          "omitted objects stay absent with the automatic scheduler on");
    check(barrels.spawnAt(level, {200, 180}, -1, {}, events) && !events.back().placementIndex,
          "the stage can place a barrel without a thrower");

    level.platforms.push_back({{10, 100}, {210, 100}});
    const BarrelCourse paired{{{{70, 100}, {70, 100}, 1, 0}, {{150, 100}, {150, 100}, -1, 1}},
                              {}, {{67, 165, 6, 15}, {147, 165, 6, 15}}};
    const CombatCourse assigned{{{{85, 180}, 1}, {{165, 180}, -1}}, {}, {}, {0, 1}};
    HazardConfig quick;
    quick.thrower = {0, 4, 4, tick, tick, tick, tick};
    barrels = BarrelHazards(quick);
    CombatConfig caps;
    caps.maxFireballs = 1;
    caps.oil = {0.05, 0.10, 0.05};
    combat = StageCombat(caps);
    barrels.reset(paired);
    combat.reset(assigned, paired);
    events.clear();
    step(combat, player, barrels, level, paired, events, 5, {}, {});
    check(barrels.emitters().size() == 2 && barrels.barrels().size() == 2 &&
          events[0].placementIndex == 0 && events[1].placementIndex == 1,
          "both stage-authored emitters release independently and identify their placements");
    step(combat, player, barrels, level, paired, events, 70);
    check(combat.oilDrums()[0].lit() && combat.oilDrums()[1].lit() && combat.fireballs().size() == 1 &&
          count(events, GameplayEventType::BlueBarrelReachedOil) == 2,
          "drums ignite independently and share one reserved population slot");

    auto secondOnly = assigned;
    secondOnly.oilFireballSpawns[0] = std::nullopt;
    barrels.reset(paired);
    combat.reset(secondOnly, paired);
    events.clear();
    step(combat, player, barrels, level, paired, events, 5, {}, {});
    step(combat, player, barrels, level, paired, events, 70);
    const auto fireballEvent = std::find_if(events.begin(), events.end(),
        [](const auto& event) { return event.type == GameplayEventType::FireballSpawned; });
    check(combat.oilDrums()[0].lit() && fireballEvent != events.end() &&
          fireballEvent->placementIndex == 1 && fireballEvent->location.x == 165,
          "an unlinked drum only ignites, and a linked drum uses its selected spawn");
}

void actualBrokenLabLadder() {
    auto level = movementLab();
    const auto& routing = movementLabBarrelCourse().routing;
    const auto& ladder = level.ladders.at(2);
    Player player;
    for (const bool fromTop : {true, false}) {
        level.playerSpawn = {ladder.centerX, fromTop ? ladder.topY : ladder.bottomY};
        player.reset(level);
        player.update({0, fromTop ? 1 : -1}, level, tick);
        check(player.grounded(), "Mario cannot enter the lab's incomplete ladder from either end");
    }
    const Point top{159, level.platforms.at(8).heightAt(159)};
    const BarrelConfig options;
    std::mt19937 random(2);
    Barrel barrel(1, top, 1, level, options);
    bool entered = false;
    for (int i = 0; i < 125; ++i) {
        barrel.update(level, routing, options, random, tick);
        entered = entered || barrel.state() == BarrelState::DescendingLadder;
        if (entered && barrel.state() == BarrelState::Rolling) {
            break;
        }
    }
    check(!ladder.complete && ladder.barrelPathOnIncomplete && entered &&
          barrel.state() == BarrelState::Rolling && barrel.contact().y == ladder.bottomY &&
          barrel.direction() == -1, "approved actual lab ladder descends to its authored lower route");
}
}  // namespace

int main() {
    try {
        oilAndPopulation();
        fireballTraversal();
        defaultHammerSwing();
        hammerAndDeath();
        fallsAndClearance();
        stagePlacements();
        actualBrokenLabLadder();
        std::cout << "Passed oil, population, fireball traversal, hammer, and death cases.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
