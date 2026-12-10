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
    check(session.score() == 500, "a real barrel destruction awards 500 once");
    for (int i = 0; i < 30; ++i) tick();
    check(session.score() == 500, "later frames do not repeat the barrel award");

    stage.reset(level, barrels, combat, {}, events);
    session.beginLife();
    for (int i = 0; i < 3; ++i) tick();
    check(stage.combat().spawnFireball(level, events), "spawn fireball into the swing");
    for (int i = 0; i < 4; ++i) tick();
    check(session.score() == 1300, "a real fireball destruction adds 800 and stage reset preserves score");
    events.clear();
    stage.killPlayer(DeathCause::Other, events);
    for (const auto& event : events) session.consume(event);
    check(session.lives() == 2 && session.score() == 1300, "death loses one life and preserves earned points");
    session.reset();
    check(session.lives() == 3 && session.score() == 0, "new game clears a previous run");
}

void unrelatedEvents() {
    ui::GameSession session;
    session.consume({GameplayEventType::BarrelSpawned, 1, 0, HazardKind::Barrel});
    session.consume({GameplayEventType::HammerCollected});
    session.consume({GameplayEventType::HazardDestroyedByHammer, 0, 1, HazardKind::CementTub});
    check(session.score() == 0, "only requested hammer targets award points");
    session.consume({GameplayEventType::HazardDestroyedByHammer, 0, 1, HazardKind::Firefox});
    check(session.score() == 800, "rivet-stage fire sprites also award points");
}
} // namespace

int main() {
    try {
        runLifetime();
        combatEventsReachScore();
        unrelatedEvents();
        std::cout << "Passed run lifetime, combat scoring, and event filtering.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
