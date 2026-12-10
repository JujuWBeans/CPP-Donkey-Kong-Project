#include "ui/GameSession.hpp"
#include "ui/ScorePopups.hpp"
#include "gameplay/StageGameplay.hpp"

#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

void acceptedAwardsOnly() {
    ui::GameSession session;
    ui::ScorePopups popups;
    const auto consume = [&](GameplayEvent event, Point player = {100, 200}) {
        const auto points = session.consume(event);
        popups.add(points, event.type, player);
        return points;
    };
    check(consume({GameplayEventType::HammerCollected}) == 0 && popups.active().empty(),
          "collecting a hammer does not create points or a popup");
    check(consume({GameplayEventType::HazardDestroyedByHammer, 1, 0, HazardKind::Barrel}) == 300,
          "hammer barrel popup uses the actual wood-barrel award");
    check(popups.active().front().kind == ui::ScorePopupKind::Smash && popups.active().front().points == 300,
          "hammer awards select the smash presentation");
    popups.update(0.2);
    check(consume({GameplayEventType::PlayerJumpedOverBarrel, 2}) == 100,
          "a confirmed safe clearance creates 100 points");
    GameplayEvent pickup{GameplayEventType::ItemCollected};
    pickup.collectibleKind = CollectibleKind::Purse;
    check(consume(pickup) == 300 && popups.active().back().kind == ui::ScorePopupKind::Collectible,
          "collectibles retain their popup kind and accepted value");
    std::uint64_t displayed = 0;
    for (const auto& popup : popups.active()) displayed += popup.points;
    check(displayed == session.score() && displayed == 700, "popup values agree with the score counter");
    const auto count = popups.active().size();
    consume({GameplayEventType::PlayerDeathStarted});
    check(consume(pickup) == 0 && popups.active().size() == count,
          "suppressed awards during death cannot create misleading popups");
}

void realPieSmash() {
    const LevelGeometry level{{0, 0, 224, 256}, {50, 180},
                             {{{20, 180}, {112, 180}}, {{112, 180}, {200, 180}}}, {}};
    ConveyorCourse conveyors{{{0, 24, -1}, {1, 20}}};
    conveyors.tubRoutes = {{{0}, {}}};
    conveyors.tubSpawns = {{0, 0, 77, 0, 10, -1}};
    CombatCourse combat;
    combat.hammerCenters = {{50, 170}};
    PlayerConfig player;
    player.walkSpeed = 56; // Keep the collision fixture independent of user movement tuning.
    StageGameplay stage(player);
    ui::GameSession session;
    ui::ScorePopups popups;
    std::vector<GameplayEvent> events;
    stage.reset(level, {}, combat, {}, events, conveyors);
    int smashes = 0;
    for (int i = 0; i < 18; ++i) {
        events.clear();
        popups.update(1.0 / 60.0);
        stage.update(level, {}, {1}, {}, 1.0 / 60.0, events);
        for (const auto& event : events) {
            popups.add(session.consume(event), event.type, stage.player().feet());
            if (event.type == GameplayEventType::HazardDestroyedByHammer && event.hazard == HazardKind::CementTub) ++smashes;
        }
    }
    const auto score = session.score();
    check(smashes == 1 && stage.conveyors().tubs().empty() && (score == 300 || score == 500 || score == 800),
          "one real hammer-pie collision destroys the pie and awards one valid special tier");
    check(popups.active().size() == 1 && popups.active().front().points == score &&
          popups.active().front().kind == ui::ScorePopupKind::Smash,
          "the actual pie destruction event produces the standard white smash popup");
    check(session.consume({GameplayEventType::CementTubConsumed, 0, 2, HazardKind::CementTub}) == 0,
          "a pie disappearing into oil cannot award smash points");
}

void fireSpriteAwards() {
    for (const auto kind : {HazardKind::Fireball, HazardKind::Firefox}) {
        ui::GameSession session;
        ui::ScorePopups popups;
        const auto jumpType = kind == HazardKind::Fireball ? GameplayEventType::PlayerJumpedOverFireball :
                                                           GameplayEventType::PlayerJumpedOverFirefox;
        const GameplayEvent jump{jumpType, 0, 1, kind};
        const GameplayEvent smash{GameplayEventType::HazardDestroyedByHammer, 0, 2, kind};
        const auto jumpPoints = session.consume(jump);
        popups.add(jumpPoints, jump.type, {100, 200});
        check(jumpPoints == 100 && popups.active().front().points == 100 &&
              popups.active().front().kind == ui::ScorePopupKind::Jump,
              "both fire sprite types award 100 with a jump popup");
        const auto smashPoints = session.consume(smash);
        popups.add(smashPoints, smash.type, {100, 200});
        check((smashPoints == 300 || smashPoints == 500 || smashPoints == 800) &&
              session.score() == 100 + smashPoints && popups.active().back().points == smashPoints,
              "both fire sprite types show their actual special hammer award");
        session.consume({GameplayEventType::PlayerDeathStarted});
        check(session.consume(jump) == 0 && session.consume(smash) == 0,
              "fire sprite points cannot be earned after death");
    }
}

void safeFireJump() {
    const LevelGeometry level{{0, 0, 224, 256}, {80, 180}, {{{10, 180}, {210, 180}}}, {}};
    PlayerConfig player;
    player.jumpSpeed = 135;
    player.jumpHeightScale = 1.0;
    player.gravity = 480;
    player.jumpHorizontalSpeed = 56;
    CombatConfig config;
    config.fireball.emergeDuration = 1.0 / 60.0;
    config.fireball.decisionInterval = 5;
    CombatCourse combat;
    combat.fireballSpawns = {{{105, 180}, -1}};
    StageGameplay stage(player, {}, config);
    ui::GameSession session;
    ui::ScorePopups popups;
    std::vector<GameplayEvent> events;
    stage.reset(level, {}, combat, {}, events);
    check(stage.combat().spawnFireball(level, events), "place a fire sprite on the jump route");
    for (int i = 0; i < 43; ++i) {
        events.clear();
        stage.update(level, {}, {i == 1 ? 1 : 0, 0, i == 1}, {0, 1, false, false}, 1.0 / 60.0, events);
        for (const auto& event : events) popups.add(session.consume(event), event.type, stage.player().feet());
        if (!stage.player().grounded()) check(session.score() == 0 && popups.active().empty(),
                                            "a fire jump earns no points before safe landing");
    }
    check(stage.player().grounded() && session.lives() == 3 && session.score() == 100 &&
          popups.active().size() == 1 && popups.active().front().points == 100,
          "a real safely landed fire jump awards 100 once and produces its popup");
}

void animationAndGrouping() {
    ui::ScorePopups popups;
    ui::GameSession session;
    for (const auto& award : session.consumeTick({{GameplayEventType::PlayerJumpedOverBarrel, 1},
                                                   {GameplayEventType::PlayerJumpedOverBarrel, 2}})) {
        popups.add(award.points, award.type, {100, 200});
    }
    check(popups.active().size() == 1 && popups.active().front().points == 300,
          "two barrels cleared in one jump show the accepted 300-point tier");
    const auto start = popups.active().front().position();
    popups.update(0.25);
    check(popups.active().front().position().y < start.y && popups.active().front().opacity() == 1.0,
          "numbers rise while staying readable");
    popups.update(0.25);
    const auto opacity = popups.active().front().opacity();
    check(opacity > 0 && opacity < 1, "the end of the animation fades smoothly");
    popups.update(0.2);
    check(popups.active().empty(), "expired popup objects are removed");

    popups.add(500, GameplayEventType::ItemCollected, {100, 200});
    popups.add(500, GameplayEventType::HazardDestroyedByHammer, {100, 200});
    check(popups.active().size() == 2 &&
          popups.active()[0].position().y + 7 < popups.active()[1].position().y,
          "different simultaneous award types are stacked instead of overwritten");
    const auto age = popups.active().front().age;
    popups.update(0);
    popups.update(-1);
    popups.update(std::numeric_limits<double>::quiet_NaN());
    check(popups.active().front().age == age, "invalid time does not corrupt the animation");
    for (int i = 0; i < 30; ++i) {
        popups.add(100, GameplayEventType::PlayerJumpedOverBarrel, {i * 50.0, 200});
    }
    check(popups.active().size() <= 8, "the presentation has a bounded number of active labels");
    popups.clear();
    check(popups.active().empty(), "a level reset clears old popup presentation");
}
} // namespace

int main() {
    try {
        acceptedAwardsOnly();
        realPieSmash();
        fireSpriteAwards();
        safeFireJump();
        animationAndGrouping();
        std::cout << "Passed accepted score values, filtering, grouping, rise, fade and cleanup.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
