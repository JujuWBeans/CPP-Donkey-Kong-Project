#include "gameplay/BarrelHazards.hpp"
#include "gameplay/Player.hpp"
#include "gameplay/StageGameplay.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;

void check(bool condition, const char* reason) {
    if (!condition) {
        throw std::runtime_error(reason);
    }
}

bool near(double a, double b) {
    return std::abs(a - b) < 0.00001;
}

int count(const std::vector<GameplayEvent>& events, GameplayEventType type) {
    return static_cast<int>(std::count_if(events.begin(), events.end(), [type](const auto& event) {
        return event.type == type;
    }));
}

void throwerTiming() {
    const ThrowerConfig config;
    BarrelThrower thrower;
    std::mt19937 random(3150);
    thrower.reset(config);
    bool sawVariation = false;
    for (int i = 0; i < 300; ++i) {
        check(!thrower.update(false, config, random, tick), "full capacity prevents spawning");
        sawVariation = sawVariation || thrower.pose() == ThrowerPose::IdleVariation;
    }
    check(sawVariation, "idle variation appears while waiting");
    thrower.reset(config);
    int releases = 0;
    double lastRelease = 0.0;
    bool sawPreparation = false;
    bool sawHold = false;
    bool sawRecovery = false;
    std::vector<double> schedule;
    for (int i = 1; i <= 1250; ++i) {
        const bool released = thrower.update(true, config, random, tick);
        sawPreparation = sawPreparation || thrower.pose() == ThrowerPose::Preparing;
        sawHold = sawHold || thrower.pose() == ThrowerPose::Holding;
        sawRecovery = sawRecovery || thrower.pose() == ThrowerPose::Recovering;
        if (released) {
            const double time = i * tick;
            schedule.push_back(time);
            check(thrower.pose() == ThrowerPose::Releasing, "spawn coincides with release pose");
            if (releases++ == 0) {
                check(time >= config.initialDelay && time <= config.initialDelay + 3 * tick,
                      "initial delay includes preparation and hold");
            } else {
                check(time - lastRelease >= config.minReleaseInterval &&
                      time - lastRelease <= config.maxReleaseInterval + 5 * tick,
                      "release spacing stays within range plus fixed-tick rounding");
            }
            lastRelease = time;
        }
    }
    check(releases >= 4 && sawPreparation && sawHold && sawRecovery, "all release poses occur");
    check(!near(schedule[1] - schedule[0], schedule[2] - schedule[1]), "seeded intervals vary");
    thrower.reset(config);
    random.seed(3150);
    std::vector<double> replay;
    for (int i = 1; i <= 1250; ++i) {
        if (thrower.update(true, config, random, tick)) {
            replay.push_back(i * tick);
        }
    }
    check(replay == schedule, "the same seed replays the full release schedule");
}

void rollingAndFalling() {
    const LevelGeometry level{
        {0, 0, 224, 256}, {50, 200},
        {{{10, 200}, {210, 200}}, {{20, 140}, {45, 140}}, {{45, 140}, {75, 151}},
         {{75, 151}, {100, 142}}}, {}
    };
    BarrelConfig config;
    std::mt19937 random(1);
    Barrel barrel(1, {20, 140}, 1, level, config);
    bool sawDownhill = false;
    bool sawUphill = false;
    bool sawFall = false;
    bool landed = false;
    for (int i = 0; i < 500; ++i) {
        barrel.update(level, {}, config, random, tick);
        const auto contact = barrel.contact();
        if (!sawFall) {
            if (barrel.state() == BarrelState::Falling) {
                check(contact.x > 100 && contact.y >= 142, "fall begins after leaving the edge");
                sawFall = true;
            } else {
                const auto& rightSurface = contact.x <= 45 ? level.platforms[1] :
                                           contact.x <= 75 ? level.platforms[2] : level.platforms[3];
                check(barrel.state() == BarrelState::Rolling &&
                      near(contact.y, rightSurface.heightAt(contact.x)),
                      "barrel remains flush on each joined surface");
                sawDownhill = sawDownhill || contact.y > 141;
                sawUphill = sawUphill || (contact.x > 76 && contact.y < 150);
            }
        } else if (!landed && barrel.state() == BarrelState::Rolling) {
            check(near(contact.y, 200) && barrel.direction() == -1, "reverse on lower landing");
            landed = true;
        }
        if (barrel.state() == BarrelState::Inactive) {
            break;
        }
    }
    check(sawDownhill && sawUphill && sawFall && landed && barrel.state() == BarrelState::Inactive,
          "full roll, fall, reverse, and exit route");

    config.reverseAfterEdgeFall = false;
    Barrel oneWay(2, {100, 142}, 1, level, config);
    for (int i = 0; i < 55; ++i) {
        oneWay.update(level, {}, config, random, tick);
    }
    check(oneWay.state() == BarrelState::Rolling && oneWay.direction() == 1 &&
          near(oneWay.contact().y, 200), "course can retain direction after a fall");

    const LevelGeometry nearEdge{{0, 0, 224, 256}, {30, 224},
                                 {{{12, 224}, {212, 224}}, {{18, 177}, {65, 177}}}, {}};
    Barrel leftDrop(3, {18, 177}, -1, nearEdge, BarrelConfig{});
    for (int i = 0; i < 39; ++i) {
        leftDrop.update(nearEdge, {}, BarrelConfig{}, random, tick);
    }
    check(leftDrop.state() == BarrelState::Rolling && near(leftDrop.contact().y, 224) &&
          leftDrop.direction() == 1, "default edge drift reaches the lab floor on a tight left drop");

    Barrel authored(4, {100, 142}, 1, level, BarrelConfig{});
    for (int i = 0; i < 55; ++i) {
        authored.update(level, {{}, {1}}, BarrelConfig{}, random, tick);
    }
    check(authored.state() == BarrelState::Rolling && authored.direction() == 1 &&
          near(authored.contact().y, 200), "authored girder direction takes priority at landing");
}

void ladderRoutes() {
    LevelGeometry level{{0, 0, 224, 256}, {100, 200},
                        {{{8, 120}, {200, 120}}, {{8, 200}, {212, 200}}},
                        {{50, 10, 120, 200}, {70, 10, 120, 180}}};
    BarrelConfig config;
    std::mt19937 random(123);
    Barrel barrel(1, {45, 120}, 1, level, config);
    for (int i = 0; i < 10; ++i) {
        barrel.update(level, {{0}, {}}, config, random, tick);
    }
    check(barrel.state() == BarrelState::DescendingLadder && near(barrel.contact().x, 50),
          "eligible ladder catches a barrel at the center");
    for (int i = 0; i < 98; ++i) {
        barrel.update(level, {{0}, {}}, config, random, tick, {{20, 40}, -1, 1, true});
    }
    check(barrel.state() == BarrelState::Rolling && barrel.contact().x > 50 &&
          near(barrel.contact().y, 200), "barrel dismounts a valid lower platform");

    Barrel broken(2, {65, 120}, 1, level, config);
    config.ladderSpeed = 200;
    for (int i = 0; i < 20; ++i) {
        broken.update(level, {{1, 999}, {}}, config, random, tick);
    }
    check(broken.state() == BarrelState::Rolling && broken.contact().x > 70 &&
          near(broken.contact().y, 120), "an unsupported or invalid ladder is ignored");

    Barrel skipping(3, {49, 120}, 1, level, config);
    random.seed(1);
    auto expected = random;
    (void)expected();
    int encounters = 0;
    for (int i = 0; i < 20; ++i) {
        if (skipping.update(level, {{0}, {}}, config, random, tick, {{42, 200}, 1, 1, true})) {
            ++encounters;
        }
    }
    check(encounters == 1 && skipping.state() == BarrelState::Rolling && near(skipping.contact().y, 120) &&
          skipping.contact().x > 50 && random == expected, "passing the ladder makes exactly one decision");

    level.ladders[0].complete = false;
    level.ladders[0].playerClimbable = false;
    Barrel bypass(4, {49, 120}, 1, level, config);
    for (int i = 0; i < 8; ++i) {
        bypass.update(level, {{0}, {}}, config, random, tick);
    }
    check(bypass.state() == BarrelState::Rolling, "an incomplete ladder requires explicit permission");
    level.ladders[0].barrelPathOnIncomplete = true;
    level.playerSpawn = {50, 200};
    Player player;
    player.reset(level);
    player.update({0, -1}, level, tick);
    check(player.grounded(), "player restriction is independent of barrel permission");
    Barrel allowed(5, {49, 120}, 1, level, config);
    for (int i = 0; i < 8; ++i) {
        allowed.update(level, {{0}, {}}, config, random, tick);
    }
    check(allowed.state() == BarrelState::DescendingLadder, "an approved incomplete path is usable");
}

HazardConfig quickHazards(std::size_t maxActive = 1) {
    HazardConfig config;
    config.maxActive = maxActive;
    config.thrower = {0, 0.05, 0.05, 0.001, 0.001, 0.001, 0.001};
    return config;
}

void step(BarrelHazards& hazards, Player& player, const LevelGeometry& level,
          const BarrelCourse& course, PlayerInput input, std::vector<GameplayEvent>& events) {
    const auto previous = player;
    player.update(input, level, tick);
    hazards.update(level, course, previous, player, tick, events);
}

std::size_t fill(BarrelHazards& hazards, Player& player, const LevelGeometry& level,
                 const BarrelCourse& course, std::size_t number, std::vector<GameplayEvent>& events) {
    for (std::size_t i = 1; i <= 400; ++i) {
        step(hazards, player, level, course, {}, events);
        if (hazards.barrels().size() == number) {
            return i;
        }
    }
    throw std::runtime_error("Timed out waiting for barrels.");
}

void spawnAndHit() {
    const LevelGeometry level{{0, 0, 224, 256}, {80, 120}, {{{8, 120}, {219, 120}}}, {}};
    const BarrelCourse course{{{{140, 120}, {105, 120}, -1}}, {}};
    Player player;
    player.reset(level);
    BarrelHazards hazards(quickHazards(2));
    std::vector<GameplayEvent> events;
    fill(hazards, player, level, course, 1, events);
    check(near(hazards.barrels().front().contact().x, 105) &&
          near(hazards.barrels().front().contact().y, 120) &&
          events.front().barrelId == hazards.barrels().front().id(), "spawn coordinates and event ID");
    fill(hazards, player, level, course, 2, events);
    for (int i = 0; i < 70; ++i) {
        step(hazards, player, level, course, {}, events);
    }
    check(count(events, GameplayEventType::BarrelSpawned) == 2 && hazards.barrels().size() == 2,
          "multiple barrels coexist and respect the cap");
    check(count(events, GameplayEventType::PlayerHitByBarrel) == 1, "continuous overlap yields one hit");
    check(count(events, GameplayEventType::PlayerJumpedOverBarrel) == 0, "standing does not score");
    hazards.setEnabled(false);
    events.clear();
    for (int i = 0; i < 100; ++i) {
        step(hazards, player, level, course, {}, events);
    }
    check(events.empty() && hazards.barrels().empty(), "disabled hazards stop and clear");
    hazards.setEnabled(true);
    const auto firstDelay = fill(hazards, player, level, course, 1, events);
    hazards.reset();
    check(hazards.barrels().empty(), "reset clears active barrels");
    check(firstDelay == fill(hazards, player, level, course, 1, events), "reset restarts spawn schedule");

    auto fast = quickHazards();
    fast.barrel.rollingSpeed = 3000;
    fast.barrel.minRollingSpeed = 3000;
    fast.barrel.maxRollingSpeed = 3000;
    BarrelHazards quickSweep(fast);
    events.clear();
    fill(quickSweep, player, level, course, 1, events);
    step(quickSweep, player, level, course, {}, events);
    check(near(quickSweep.barrels().front().contact().x, 55) &&
          count(events, GameplayEventType::PlayerHitByBarrel) == 1,
          "sweep catches a barrel crossing between frames");
}

void arcadeSpeedAndReservation() {
    const LevelGeometry level{{0, 0, 224, 256}, {35, 120},
        {{{8, 120}, {160, 120}}, {{160, 120}, {219, 127}}}, {}};
    const BarrelCourse course{{{{200, 120}, {180, 120}, -1}}, {}};
    const BarrelConfig motion;
    std::mt19937 random(1);
    Barrel rolling(1, {25, 120}, 1, level, motion);
    for (int i = 0; i < 60; ++i) rolling.update(level, {}, motion, random, tick);
    check(near(rolling.contact().x, 85), "one second of active rolling measures 60 logical pixels");

    Player player;
    player.reset(level);
    auto config = quickHazards(10);
    BarrelHazards hazards(config);
    hazards.reset(course);
    std::vector<GameplayEvent> events;
    step(hazards, player, level, course, {}, events);
    check(hazards.occupiedSlots() == 1 && hazards.barrels().empty(), "preparing counts as a claimed slot");
    for (int i = 0; i < 9; ++i) {
        check(hazards.spawnAt(level, {100 + 2.0 * i, 120}, -1, {}, events), "nine other slots are available");
    }
    check(!hazards.spawnAt(level, {120, 120}, -1, {}, events), "manual spawning cannot steal the tenth claimed slot");
    fill(hazards, player, level, course, 10, events);
    check(hazards.occupiedSlots() == 10, "publication exchanges a reservation for an active barrel");

    hazards.reset(course);
    HazardInput emptyBonus;
    emptyBonus.remainingBonusFraction = 0;
    for (int i = 0; i < 200; ++i) hazards.update(level, course, player, player, tick, events, emptyBonus);
    check(hazards.occupiedSlots() == 0, "an exhausted coordinator bonus prevents new claims");
}

void jumpEvents() {
    const LevelGeometry level{{0, 0, 224, 256}, {80, 120},
                              {{{8, 120}, {219, 120}}, {{8, 146}, {219, 146}}}, {}};
    BarrelCourse course{{{{145, 120}, {108, 120}, -1}}, {}};
    PlayerConfig playerConfig;
    playerConfig.jumpSpeed = 130.0;
    playerConfig.jumpHeightScale = 1.0;
    Player player(playerConfig);
    player.reset(level);
    BarrelHazards hazards(quickHazards(2));
    std::vector<GameplayEvent> events;
    fill(hazards, player, level, course, 2, events);
    step(hazards, player, level, course, {1, 0, true}, events);
    for (int i = 0; i < 28; ++i) {
        step(hazards, player, level, course, {}, events);
        if (!player.grounded()) {
            check(count(events, GameplayEventType::PlayerJumpedOverBarrel) == 0,
                  "score is deferred until landing");
        }
    }
    for (int i = 0; i < 20; ++i) {
        step(hazards, player, level, course, {}, events);
    }
    check(count(events, GameplayEventType::PlayerHitByBarrel) == 0 &&
          count(events, GameplayEventType::PlayerJumpedOverBarrel) == 2,
          "one safe jump can clear two distinct barrels exactly once");
    check(events[2].barrelId != events[3].barrelId, "credit carries distinct barrel IDs");

    player.reset(level);
    hazards.reset();
    events.clear();
    course.throwers.front().releaseContact.y = 146;
    fill(hazards, player, level, course, 2, events);
    step(hazards, player, level, course, {1, 0, true}, events);
    for (int i = 0; i < 45; ++i) {
        step(hazards, player, level, course, {}, events);
    }
    check(count(events, GameplayEventType::PlayerJumpedOverBarrel) == 0,
          "passing a barrel on another floor does not score");

    player.reset(level);
    hazards.reset();
    events.clear();
    course.throwers.front().releaseContact = {92, 120};
    fill(hazards, player, level, course, 1, events);
    step(hazards, player, level, course, {1, 0, true}, events);
    for (int i = 0; i < 45; ++i) {
        step(hazards, player, level, course, {}, events);
    }
    check(count(events, GameplayEventType::PlayerHitByBarrel) == 1 &&
          count(events, GameplayEventType::PlayerJumpedOverBarrel) == 0,
          "jumping late causes one hit and no credit");
}

void hitsOffTheGirders() {
    const LevelGeometry level{{0, 0, 224, 256}, {64, 224},
                              {{{12, 224}, {212, 224}}, {{15, 100}, {55, 100}},
                               {{68, 100}, {150, 100}}},
                              {{72, 10, 100, 224}}};
    auto config = quickHazards();
    Player player;
    player.reset(level);
    for (const bool useLadder : {false, true}) {
        const BarrelCourse course{{{{40, 100}, {useLadder ? 68.0 : 54.0, 100}, 1}},
                                 {useLadder ? std::vector<std::size_t>{0} : std::vector<std::size_t>{}, {}}};
        BarrelHazards hazards(config);
        std::vector<GameplayEvent> events;
        fill(hazards, player, level, course, 1, events);
        for (int i = 0; i < 180 && count(events, GameplayEventType::PlayerHitByBarrel) == 0; ++i) {
            step(hazards, player, level, course, {}, events);
        }
        const auto expected = useLadder ? BarrelState::DescendingLadder : BarrelState::Falling;
        check(count(events, GameplayEventType::PlayerHitByBarrel) == 1 &&
              hazards.barrels().front().state() == expected,
              "collisions work before a falling or ladder-descending barrel lands");
    }
}

void defaultJumpClearance() {
    struct Result { int clears; bool hit; };
    const auto attempt = [](double scale, double slope, int direction, BarrelColor color,
                            double distance, bool stationary = false) {
        const PlatformSurface deck{{8, 172}, {216, 172 + slope}};
        const LevelGeometry level{{0, 0, 224, 256}, {112, deck.heightAt(112)}, {deck}, {}};
        PlayerConfig player;
        player.jumpHeightScale = scale;
        if (stationary) player.jumpHorizontalSpeed = 76;
        HazardConfig hazards;
        if (stationary) hazards.barrel.rollingSpeed = hazards.barrel.minRollingSpeed = hazards.barrel.maxRollingSpeed = 0;
        StageGameplay game(player, hazards);
        std::vector<GameplayEvent> events;
        game.reset(level, {}, {}, {}, events);
        const auto x = level.playerSpawn.x + direction * distance;
        check(game.barrels().spawnAt(level, {x, deck.heightAt(x)}, -direction, {color}, events),
              "the fixture uses the real barrel contact surface");
        for (int i = 0; i < 50; ++i) {
            game.update(level, {}, {direction, 0, i == 0}, {0, 1, false, false}, tick, events);
            if (!game.player().grounded() && game.player().deathCause() == DeathCause::None) {
                check(count(events, GameplayEventType::PlayerJumpedOverBarrel) == 0, "clearance waits for a safe landing");
            }
        }
        return Result{count(events, GameplayEventType::PlayerJumpedOverBarrel),
                      game.player().deathCause() == DeathCause::Barrel};
    };
    for (const int direction : {-1, 1}) {
        for (const auto color : {BarrelColor::Wood, BarrelColor::Blue}) {
            for (const double slope : {0.0, 8.0}) {
                int before = 0;
                int after = 0;
                for (int distance = 12; distance <= 42; ++distance) {
                    before += attempt(1.0, slope, direction, color, distance).clears;
                    after += attempt(PlayerConfig{}.jumpHeightScale, slope, direction, color, distance).clears;
                }
                check(after > before && after < 31, "the raised jump helps on flat and sloped girders in both directions");
            }
        }
        const auto unsafe = attempt(PlayerConfig{}.jumpHeightScale, 0.0, direction, BarrelColor::Wood, 12);
        check(unsafe.hit && unsafe.clears == 0, "a close collision stays lethal and pays nothing");
    }
    check(attempt(PlayerConfig{}.jumpHeightScale, 0.0, 1, BarrelColor::Wood, 17, true).clears == 1,
          "the same landing detector recognizes a safe stationary clearance with enough horizontal travel");
}

void destroyedBarrelCannotScoreOnLanding() {
    const LevelGeometry level{{0, 0, 224, 256}, {80, 120}, {{{8, 120}, {219, 120}}}, {}};
    PlayerConfig config;
    config.jumpSpeed = 130;
    config.jumpHeightScale = 1.0;
    Player player(config);
    BarrelHazards hazards;
    std::vector<GameplayEvent> events;
    player.reset(level);
    check(hazards.spawnAt(level, {108, 120}, -1, {}, events), "place the barrel on the jump route");
    step(hazards, player, level, {}, {1, 0, true}, events);
    for (int i = 0; i < 20; ++i) step(hazards, player, level, {}, {}, events);
    check(!player.grounded() && player.feet().x > hazards.barrels().front().contact().x,
          "Mario has crossed above the barrel and is still airborne");

    const Rect impact = hazards.barrels().front().hitbox();
    HazardInput input;
    input.hammer = HitboxSweep{impact, impact};
    hazards.update(level, {}, player, player, tick, events, input);
    for (int i = 0; i < 40 && !player.grounded(); ++i) step(hazards, player, level, {}, {}, events);
    check(player.grounded() && count(events, GameplayEventType::HazardDestroyedByHammer) == 1 &&
          count(events, GameplayEventType::PlayerJumpedOverBarrel) == 0,
          "destroying a previously cleared barrel cancels its deferred clearance");
}

void steeringStatistics() {
    constexpr Point entrance{50, 120};
    std::mt19937 random(3150);
    const auto saved = random;
    const auto decide = [&](Point feet, int axis, int difficulty, bool lit, bool valid = true) {
        return decideLadder(0, entrance, valid, {feet, axis, difficulty, lit}, 2, 1, random);
    };
    check(decide({50, 200}, 0, 5, false, false).reason == LadderReason::Invalid &&
          decide({50, 100}, 0, 1, false).reason == LadderReason::OilUnlit &&
          decide({50, 100}, 0, 5, true).reason == LadderReason::PlayerTooHigh &&
          decide({50, 120}, 0, 5, true).reason == LadderReason::PlayerTooHigh && random == saved,
          "geometry, oil, and height precede random steering");

    auto trace = random;
    for (int i = 0; i < 256; ++i) {
        const auto byte = trace() & 0xff;
        const auto result = decide({35, 200}, 0, 5, true);
        const auto expected = (byte & 3) == 3 ? LadderReason::GateFailed :
                              (byte & 0x18) == 0 ? LadderReason::Chance : LadderReason::Passed;
        check(result.randomByte == static_cast<int>(byte) && result.reason == expected,
              "secondary gate uses bits 3 and 4 of the original draw");
    }
    check(trace == random, "steering consumes exactly one random byte after the early gates");

    constexpr int trials = 50000;
    for (int difficulty = 1; difficulty <= 5; ++difficulty) {
        int left = 0, right = 0, aligned = 0, neutral = 0, away = 0;
        for (int i = 0; i < trials; ++i) {
            left += decide({35, 200}, 1, difficulty, true).descends();
            right += decide({65, 200}, -1, difficulty, true).descends();
            aligned += decide({51, 200}, 0, difficulty, true).descends();
            neutral += decide({35, 200}, 0, difficulty, true).descends();
            away += decide({35, 200}, -1, difficulty, true).descends();
        }
        const double expected = (1 + difficulty / 2) / 4.0;
        for (const int count : {left, right, aligned}) {
            check(std::abs(double(count) / trials - expected) < 0.012, "difficulty gate probability");
        }
        for (const int count : {neutral, away}) {
            check(std::abs(double(count) / trials - expected / 4.0) < 0.012,
                  "secondary chance only follows the main gate");
        }
        std::cout << "D" << difficulty << ": toward from left " << 100.0 * left / trials
                  << "%, right " << 100.0 * right / trials << "%, aligned " << 100.0 * aligned / trials
                  << "%, neutral " << 100.0 * neutral / trials << "%, away " << 100.0 * away / trials << "%\n";
    }
}

void liveInputAndSpecials() {
    const LevelGeometry level{{0, 0, 224, 256}, {42, 200},
        {{{10, 200}, {210, 200}}, {{10, 120}, {210, 120}}, {{10, 152}, {46, 152}}},
        {{50, 10, 120, 200}, {42, 8, 152, 200}}};
    BarrelCourse course{{{{40, 120}, {49.5, 120}, 1}}, {{0}, {}}};
    auto config = quickHazards();
    config.seed = 1;
    BarrelHazards hazards(config);
    Player player;
    std::vector<GameplayEvent> events;
    for (const bool climbing : {false, true}) {
        player.reset(level);
        hazards.reset();
        player.update(climbing ? PlayerInput{0, -1} : PlayerInput{-1, 0, true}, level, tick);
        const Player before = player;
        player.update({1, climbing ? -1 : 0}, level, tick);
        check(climbing ? player.state() == PlayerState::Climbing :
                         player.state() == PlayerState::Jumping && player.velocity().x < 0,
              "fixture holds right during a climb or a leftward jump");
        hazards.spawn(level, course, {}, events);
        hazards.update(level, course, before, player, tick, events, {1, 5, true, false});
        check(hazards.lastDecision() && hazards.lastDecision()->decision.reason == LadderReason::Toward,
              "horizontal input steers during climbing and opposite-motion jumping");
    }

    hazards.reset();
    events.clear();
    course.throwers.front().releaseContact.x = 70;
    course.oilDrums = {{67, 188, 14, 12}};
    course.throwers.front().openingOilDrum = 0;
    check(hazards.nextRelease(course, 1).color == BarrelColor::Blue &&
          hazards.nextRelease(course, 1).trajectory == BarrelTrajectory::Downward, "blue drop opens the stage");
    player.reset(level);
    const auto stepsToSpawn = fill(hazards, player, level, course, 1, events);
    check(hazards.barrels().front().state() == BarrelState::Thrown && stepsToSpawn > 0,
          "opening release skips rolling");
    for (int i = 0; i < 60; ++i) {
        hazards.update(level, course, player, player, tick, events, {0, 1, false, false});
    }
    check(hazards.barrels().empty() && count(events, GameplayEventType::BlueBarrelReachedOil) == 1,
          "blue drop emits one oil event and is consumed");
    check(hazards.nextRelease(course, 1).trajectory == BarrelTrajectory::Rolling,
          "ordinary release follows the opening");

    events.clear();
    course.throwers.front().releaseContact = {60, 200};
    hazards.spawn(level, course, {BarrelColor::Blue, BarrelTrajectory::Rolling}, events);
    check(hazards.barrels().front().color() == BarrelColor::Blue &&
          hazards.barrels().front().state() == BarrelState::Rolling, "blue can use the rolling route");
    for (int i = 0; i < 20; ++i) {
        hazards.update(level, course, player, player, tick, events, {0, 1, true, false});
    }
    check(count(events, GameplayEventType::BlueBarrelReachedOil) == 1, "rolling blue can also reach oil");

    course.throwers.front().releaseContact = {150, 120};
    hazards.spawn(level, course, {BarrelColor::Wood, BarrelTrajectory::Downward}, events);
    const auto first = hazards.barrels().front().contact();
    for (int i = 0; i < 22; ++i) {
        hazards.update(level, course, player, player, tick, events, {i % 2 == 0 ? 1 : -1, 5, true, false});
    }
    const auto later = hazards.barrels().front().contact();
    check(hazards.barrels().front().state() == BarrelState::Thrown && later.y > 160 &&
          std::abs(later.x - first.x) <= config.barrel.wildDrift * 22 * tick + 0.001,
          "wooden wild barrel follows a bounded release-time downward path through girders");
}

void structuredReleases() {
    const LevelGeometry level{{0, 0, 224, 256}, {20, 220},
                              {{{10, 220}, {210, 220}}, {{10, 120}, {210, 120}}}, {}};
    const BarrelCourse course{{{{110, 120}, {140, 120}, 1}}, {}};
    for (const int difficulty : {1, 3, 5}) {
        BarrelHazards hazards(quickHazards(12));
        Player player;
        player.reset(level);
        std::vector<GameplayEvent> events;
        std::vector<BarrelRelease> pattern;
        for (int i = 0; i < 80 && pattern.size() < 8; ++i) {
            events.clear();
            hazards.update(level, course, player, player, tick, events, {0, difficulty, true, true});
            if (count(events, GameplayEventType::BarrelSpawned) == 1) {
                const auto& barrel = hazards.barrels().back();
                pattern.push_back({barrel.color(), barrel.trajectory()});
            }
        }
        const auto wildIndex = difficulty == 1 ? 6u : difficulty == 3 ? 5u : 4u;
        check(pattern.size() == 8 && pattern[wildIndex].color == BarrelColor::Wood &&
              pattern[wildIndex].trajectory == BarrelTrajectory::Downward &&
              pattern.back().color == BarrelColor::Blue &&
              pattern.back().trajectory == BarrelTrajectory::Rolling,
              "automatic releases follow the selected difficulty pattern and blue cadence");
    }
}
}  // namespace

int main() {
    try {
        throwerTiming();
        rollingAndFalling();
        ladderRoutes();
        spawnAndHit();
        arcadeSpeedAndReservation();
        jumpEvents();
        defaultJumpClearance();
        hitsOffTheGirders();
        destroyedBarrelCannotScoreOnLanding();
        steeringStatistics();
        liveInputAndSpecials();
        structuredReleases();
        std::cout << "Passed thrower timing, barrel routes, limits, hits and jump events.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
