#include "ui/GameSession.hpp"
#include "gameplay/StageGameplay.hpp"

#include <iostream>
#include <stdexcept>

namespace {
void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

void runLifetime() {
    ui::GameSession session;
    check(session.score() == 0 && session.lives() == 3, "new runs begin with zero points and three lives");
    for (int life = 0; life < 3; ++life) {
        session.consume({GameplayEventType::PlayerDeathStarted});
        session.consume({GameplayEventType::PlayerHitByBarrel});
        session.consume({GameplayEventType::PlayerDeathStarted});
        session.consume({GameplayEventType::PlayerDeathAnimationCompleted});
        check(session.lives() == 2 - life, "a death removes exactly one icon, including duplicate notifications");
        session.beginLife();
    }
    session.consume({GameplayEventType::PlayerDeathStarted});
    check(session.lives() == 0, "lives cannot become negative");
    session.reset();
    check(session.lives() == 3 && session.score() == 0, "new game restores all lives and score");
}

void combatEventsReachScore() {
    const LevelGeometry level{{0, 0, 224, 256}, {50, 180}, {{{10, 180}, {210, 180}}}, {}};
    const BarrelCourse barrels{{{{80, 180}, {59, 180}, -1}}, {}};
    const CombatCourse combat{{{{59, 180}, -1}}, {}, {{50, 170}}, {}};
    CombatConfig config;
    config.hammer = {0.25, 0.05};
    config.fireball.emergeDuration = 2.0 / 60.0;
    StageGameplay stage({}, {}, config);
    ui::GameSession session;
    std::vector<GameplayEvent> events;
    const auto tick = [&] {
        events.clear();
        stage.update(level, barrels, {}, {0, 1, false, false}, 1.0 / 60.0, events);
        for (const auto& event : events) session.consume(event);
    };

    stage.reset(level, barrels, combat, {}, events);
    for (int i = 0; i < 5; ++i) tick();
    check(stage.barrels().spawn(level, barrels, {}, events), "spawn a barrel into the hammer swing");
    for (int i = 0; i < 3; ++i) tick();
    check(session.score() == 300, "a real wood barrel destruction awards 300 once");
    for (int i = 0; i < 30; ++i) tick();
    check(session.score() == 300, "later frames do not repeat the barrel award");

    stage.reset(level, barrels, combat, {}, events);
    session.beginLife();
    for (int i = 0; i < 3; ++i) tick();
    check(stage.combat().spawnFireball(level, events), "spawn fireball into the swing");
    for (int i = 0; i < 4; ++i) tick();
    const auto earned = session.score();
    check(earned == 600 || earned == 800 || earned == 1100,
          "a real fireball destruction adds one special tier and stage reset preserves score");
    events.clear();
    stage.killPlayer(DeathCause::Other, events);
    for (const auto& event : events) session.consume(event);
    check(session.lives() == 2 && session.score() == earned, "death loses one life and preserves earned points");
    session.reset();
    check(session.lives() == 3 && session.score() == 0, "new game clears a previous run");
}

void unrelatedEvents() {
    ui::GameSession session;
    session.consume({GameplayEventType::BarrelSpawned, 1, 0, HazardKind::Barrel});
    session.consume({GameplayEventType::HammerCollected});
    session.consume({GameplayEventType::HazardDestroyedByHammer, 0, 1, HazardKind::OilFlame});
    check(session.score() == 0, "spawns, hammer pickups and unrelated targets award no points");
    session.consume({GameplayEventType::HazardDestroyedByHammer, 0, 1, HazardKind::Firefox});
    check(session.score() == 300 || session.score() == 500 || session.score() == 800,
          "rivet-stage fire sprites use the special hammer tiers");
}

void collectibleEventsReachScore() {
    const LevelGeometry level{{0, 0, 224, 256}, {50, 180}, {{{10, 180}, {210, 180}}}, {}};
    const BarrelCourse barrels;
    CombatCourse combat;
    combat.hammerCenters = {{50, 170}};
    StageMarkers markers;
    markers.collectibles = {
        {CollectibleKind::Purse, {50, 172}},
        {CollectibleKind::Parasol, {50, 172}},
        {CollectibleKind::Hat, {50, 172}}
    };
    StageGameplay stage;
    ui::GameSession session;
    std::vector<GameplayEvent> events;
    stage.reset(level, barrels, combat, markers, events);
    const auto tick = [&] {
        events.clear();
        stage.update(level, barrels, {}, {0, 1, false, false}, 1.0 / 60.0, events);
        for (const auto& event : events) session.consume(event);
    };
    tick();
    check(stage.combat().hammer().active(), "fixture also collects a hammer");
    check(session.score() == 900, "L=01 purse, parasol and hat award 300 each");
    for (int i = 0; i < 10; ++i) tick();
    check(session.score() == 900, "standing on collected items cannot repeat their points");

    events.clear();
    stage.killPlayer(DeathCause::Other, events);
    for (const auto& event : events) session.consume(event);
    GameplayEvent pickup{GameplayEventType::ItemCollected};
    pickup.collectibleKind = CollectibleKind::Hat;
    session.consume(pickup);
    session.consume({GameplayEventType::PlayerJumpedOverBarrel});
    check(session.score() == 900, "death preserves points and blocks further pickup or jump awards");
    stage.reset(level, barrels, combat, markers, events);
    session.beginLife();
    tick();
    check(session.score() == 1800, "respawn preserves score and restored items can be collected again");
    session.reset();
    check(session.score() == 0, "new game clears pickup points");
}

void barrelJumpEventsReachScore() {
    const LevelGeometry level{{0, 0, 224, 256}, {80, 120},
                             {{{8, 120}, {219, 120}}, {{8, 146}, {219, 146}}}, {}};
    const BarrelCourse barrels;
    PlayerConfig player;
    player.jumpSpeed = 130.0;
    player.gravity = 480.0; // Fixed ballistic timing for this collision fixture.
    player.jumpHeightScale = 1.0;
    StageGameplay stage(player);
    ui::GameSession session;
    std::vector<GameplayEvent> events;
    stage.reset(level, barrels, {}, {}, events);
    check(stage.barrels().spawnAt(level, {108, 120}, -1, {}, events), "place a barrel on the jump route");
    check(stage.barrels().spawnAt(level, {108, 120}, -1, {}, events), "place a second distinct barrel");
    const auto tick = [&](PlayerInput input = {}) {
        events.clear();
        stage.update(level, barrels, input, {0, 1, false, false}, 1.0 / 60.0, events);
        session.consumeTick(events);
        if (!stage.player().grounded()) check(session.score() == 0, "jump points wait for a safe landing");
    };
    tick({1, 0, true});
    for (int i = 0; i < 48; ++i) tick();
    check(session.lives() == 3 && session.score() == 300, "safely clearing two barrels awards the 300-point tier");
    for (int i = 0; i < 10; ++i) tick();
    check(session.score() == 300, "later frames do not repeat jump points");

    stage.reset(level, barrels, {}, {}, events);
    session.reset();
    check(stage.barrels().spawnAt(level, {108, 146}, -1, {}, events), "place barrel on a different floor");
    tick({1, 0, true});
    for (int i = 0; i < 48; ++i) tick();
    check(session.score() == 0, "jumping above a different floor earns no points");
}

void oneExtraLifePerRun() {
    ui::GameSession session;
    GameplayEvent pickup{GameplayEventType::ItemCollected};
    pickup.collectibleKind = CollectibleKind::Hat;
    for (int i = 0; i < 69; ++i) session.consume({GameplayEventType::PlayerJumpedOverBarrel});
    session.consume({GameplayEventType::HammerCollected});
    check(session.score() == 6900 && session.lives() == 3, "no extra life below 7000");
    session.consume({GameplayEventType::PlayerJumpedOverBarrel});
    check(session.score() == 7000 && session.lives() == 4, "reaching 7000 awards exactly one extra life");
    for (int i = 0; i < 70; ++i) session.consume({GameplayEventType::PlayerJumpedOverBarrel});
    check(session.score() == 14000 && session.lives() == 4, "later thresholds do not award additional lives");
    session.consume({GameplayEventType::PlayerDeathStarted});
    session.beginLife();
    session.consume(pickup);
    check(session.lives() == 3, "losing the bonus life and respawning cannot award it again");
    check(session.advanceLevel(2), "a second level can follow the first");
    session.beginLife();
    session.consume(pickup);
    check(session.lives() == 3 && session.score() == 14600, "level changes also preserve the one-time bonus flag");

    session.reset();
    for (int i = 0; i < 69; ++i) session.consume({GameplayEventType::PlayerJumpedOverBarrel});
    session.consume({GameplayEventType::HazardDestroyedByHammer, 1, 0, HazardKind::Barrel});
    check(session.score() == 7200 && session.lives() == 4, "a new run can earn the bonus by passing 7000");

    session.reset();
    session.consume({GameplayEventType::PlayerDeathStarted});
    session.beginLife();
    for (int i = 0; i < 70; ++i) session.consume({GameplayEventType::PlayerJumpedOverBarrel});
    check(session.lives() == 3, "the reward adds one to the remaining lives, rather than refilling lives");
}
} // namespace

int main() {
    try {
        runLifetime();
        combatEventsReachScore();
        unrelatedEvents();
        collectibleEventsReachScore();
        barrelJumpEventsReachScore();
        oneExtraLifePerRun();
        std::cout << "Passed run lifetime, combat, collectible and barrel-jump scoring, and event filtering.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
