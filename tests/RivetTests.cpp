#include "gameplay/RivetLab.hpp"
#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
using Event = GameplayEventType;
using surface_collision::near;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Scenario {
    LevelGeometry geometry{{0, 0, 224, 256}, {87, 170},
        {{{20, 170}, {90, 170}}, {{90, 170}, {98, 170}}, {{98, 170}, {200, 170}},
         {{20, 126}, {200, 126}}}, {{55, 10, 126, 170}}};
    RivetCourse course;
    CombatCourse combat;
    BarrelCourse barrels;
    StageMarkers markers;
    StageGameplay game;
    std::vector<GameplayEvent> events;

    void reset(RivetReset mode = RivetReset::RestoreAll) {
        game.reset(geometry, barrels, combat, markers, events, {}, {}, course, mode);
    }

    void step(int ticks = 1, PlayerInput input = {}, StageTickMode mode = StageTickMode::Active) {
        for (int i = 0; i < ticks; ++i) {
            game.update(geometry, barrels, input, {}, tick, events, mode);
            input.jumpPressed = false;
        }
    }

    int count(Event type) const {
        return static_cast<int>(std::count_if(events.begin(), events.end(), [type](const auto& e) { return e.type == type; }));
    }

    const LevelGeometry& live() const { return game.geometry(geometry); }
    const Player& player() const { return game.player(); }
};

void supportAndReset() {
    Scenario s;
    s.course.rivets = {{1, std::nullopt, false}};
    s.reset();
    const auto* slot = &s.live().platforms[1];
    s.step(8, {1});
    check(s.game.rivets().armed() == 0 && slot->active && s.player().grounded() && s.count(Event::RivetRemoved) == 0,
          "standing on the rivet arms it without removing its support");
    s.step(12);
    check(slot->active, "the rivet stays intact while Mario rests on it");
    s.step(13, {1});
    check(&s.live().platforms[1] == slot && !slot->active && s.geometry.platforms[1].active &&
          s.player().grounded() && s.game.rivets().removed() == 1 && s.count(Event::RequiredRivetsCleared) == 0,
          "departure deactivates a stable live slot and leaves the authored level intact");
    check(!surface_collision::supportAt(s.live(), {94, 170}) &&
          !surface_collision::firstLanding(s.live(), {94, 160}, {94, 180}), "removed segments give neither support nor a landing");
    s.step(16, {-1});
    check(!s.player().grounded() && s.player().feet().y > 170 && s.count(Event::RivetRemoved) == 1,
          "walking back into the gap falls and emits no repeat removal");

    s.geometry.playerSpawn = {105, 170};
    s.reset(RivetReset::PreserveRemoved);
    check(!s.live().platforms[1].active && s.game.rivets().removed() == 1 && s.count(Event::RivetRemoved) == 0,
          "an explicitly preserved retry restores gameplay without restoring the removed rivet");
    s.step(32, {-1, 0, true});
    check(s.player().grounded() && s.player().feet().x < 90 && near(s.player().feet().y, 170),
          "a normal jump crosses the missing segment");
    s.reset();
    check(s.live().platforms[1].active && !s.game.rivets().armed() && s.game.rivets().removed() == 0,
          "the default arcade-style reset restores all rivets and clears the latch");

    s.geometry.playerSpawn = {84, 170};
    s.reset();
    s.step(32, {1, 0, true});
    check(s.count(Event::RivetRemoved) == 1 && s.player().grounded(), "a complete jump across an intact rivet removes it on landing");
    s.geometry.playerSpawn = {94, 170};
    s.reset();
    s.step(2);
    s.step(32, {0, 0, true});
    check(s.game.rivets().armed() == 0 && s.count(Event::RivetRemoved) == 0,
          "landing back on an armed rivet leaves it intact");
    s.geometry.playerSpawn = {84, 126};
    s.reset();
    s.step(32, {1, 0, true});
    check(s.count(Event::RivetRemoved) == 0, "matching horizontal coordinates on another floor cannot remove a rivet");

    s.geometry.playerSpawn = {87, 170};
    s.combat.hammerCenters = {{87, 161}};
    s.reset();
    s.step(20, {1, 0, false});
    check(s.game.combat().hammer().active() && s.count(Event::RivetRemoved) == 1,
          "a held hammer still permits walking across an intact rivet");
    s.combat.hammerCenters.clear();

    s.course.rivets = {};
    s.reset();
    s.step(40, {1});
    check(!s.game.rivets().completed() && s.count(Event::RequiredRivetsCleared) == 0,
          "a stage with zero rivets cannot emit the completion fact");
    s.course.rivets = {{1}, {1}};
    bool rejected = false;
    try { s.reset(); } catch (const std::invalid_argument&) { rejected = true; }
    check(rejected, "two rivets cannot own the same segment");
}

void defeatTimeline() {
    Scenario s;
    s.geometry.platforms[2].right.x = 122;
    s.geometry.platforms.push_back({{122, 170}, {130, 170}});
    s.geometry.platforms.push_back({{130, 170}, {200, 170}});
    s.course.rivets = {{1}, {4}};
    s.course.kong = RivetKongPlacement{{160, 126}};
    s.course.collapseSurfaces = {3};
    s.course.firefoxes.spawns = {{{190, 126}, SpawnSide::Right, -1}};
    s.course.firefoxes.initialCount = 1;
    s.course.firefoxes.interval = 0;
    s.markers.paulineAnchors = {{94, 126}};
    s.markers.goals = {{{70, 165, 35, 10}}};
    s.barrels.throwers = {{{60, 126}, {65, 126}, 1}};
    s.reset();
    const KongDefeatCue cue{0, {164, 220}, {146, 126}, {134, 126}, 0.2, 0.5, 0.2, 0.6};
    check(!s.game.startRivetDefeat(cue) && !s.game.barrels().spawn(s.live(), s.barrels, {}, s.events),
          "rivet stage suppresses barrel releases and gates the defeat sequence");
    s.step(31, {1});
    check(s.count(Event::RivetRemoved) == 1 && s.game.rivets().requiredRemaining() == 1,
          "each independently configured rivet decrements the required count once");
    s.step(39, {1});
    check(s.count(Event::RivetRemoved) == 2 && s.count(Event::RequiredRivetsCleared) == 1 &&
          s.count(Event::StageGoalReached) == 0 && s.game.rivets().completed(),
          "the last required rivet emits the sole completion fact without touching Pauline");
    const auto frozen = s.player().feet();
    const auto frozenFirefox = s.game.combat().fireballs().front().feet();
    s.step(15, {-1, 0, true});
    check(near(s.player().feet().x, frozen.x) && !s.game.killPlayer(DeathCause::Other, s.events),
          "normal play and death stop while the coordinator handles completion");
    check(s.game.startRivetDefeat(cue) && !s.game.startRivetDefeat(cue), "the coordinator starts the defeat cue once");
    const auto& sequence = s.game.objectives().sequence();
    s.step(20, {}, StageTickMode::Paused);
    check(sequence.defeatPhase() == KongDefeatPhase::Hold && s.live().platforms[3].active, "pause holds the initial structure");
    s.step(18);
    check(sequence.defeatPhase() == KongDefeatPhase::Falling && sequence.throwerFeet(0)->y > 126 &&
          !s.live().platforms[3].active, "collapse drops Kong while the author-owned segment disappears");
    s.step(29);
    check(sequence.defeatPhase() == KongDefeatPhase::Defeated && near(sequence.throwerFeet(0)->y, 220),
          "Kong reaches the authored impact point before reunion");
    s.step(65);
    check(sequence.defeatPhase() == KongDefeatPhase::Reunion && near(sequence.reunionPlayerFeet()->x, 146) &&
          near(sequence.reunionActorFeet(0)->x, 134) && s.count(Event::CharacterSequenceCompleted) == 1 &&
          near(s.player().feet().x, frozen.x) && near(s.game.combat().fireballs().front().feet().x, frozenFirefox.x),
          "reunion moves presentation poses and hands control back once while ordinary gameplay stays frozen");
    s.reset();
    check(!s.game.objectives().sequence().started() && s.live().platforms[3].active && s.game.rivets().requiredRemaining() == 2,
          "a fresh stage restores the structure and clears the victory state");
}

void enemiesAndCombat() {
    Scenario s;
    s.course.firefoxes.initialCount = 1;
    s.course.firefoxes.maxActive = 1;
    s.course.firefoxes.spawns = {{{39, 126}, SpawnSide::Left, 1}, {{152, 126}, SpawnSide::Right, -1},
                                {{189, 126}, SpawnSide::Right, -1}, {{160, 119}, SpawnSide::Right, -1}};
    s.reset();
    auto& combat = s.game.combat();
    check(combat.firefoxCount() == 1 && combat.lastFirefoxSide() == SpawnSide::Right, "left player selects one present right side spawn");
    const double seeded = combat.fireballs()[0].feet().x;
    check(seeded == 152 || seeded == 189, "unsupported opposing candidates never spawn");
    s.reset();
    check(near(combat.fireballs()[0].feet().x, seeded), "seed and matching state replay spawn selection");
    s.geometry.playerSpawn.x = 112;
    s.reset();
    check(combat.lastFirefoxSide() == SpawnSide::Left && combat.firefoxCount() == 1, "the midpoint selects the left side consistently");
    s.step(100);
    check(combat.firefoxCount() == 1 && s.count(Event::FirefoxSpawned) == 1, "population cap holds over additional spawn ticks");

    s.geometry.playerSpawn.x = 50;
    s.course.firefoxes.initialCount = 0;
    s.course.firefoxes.maxActive = 2;
    s.course.firefoxes.firstDelay = 0;
    s.course.firefoxes.interval = 0.7;
    s.reset();
    s.step(25);
    check(combat.firefoxCount() == 1, "the easy Firefox interval gates the second release");
    s.reset();
    for (int i = 0; i < 25; ++i) s.game.update(s.geometry, s.barrels, {}, {0, 5}, tick, s.events);
    check(combat.firefoxCount() == 2, "higher internal difficulty shortens release cadence within the cap");

    s.geometry.playerSpawn = {50, 170};
    s.course.firefoxes.initialCount = 1;
    s.course.firefoxes.maxActive = 1;
    s.course.firefoxes.midpoint = 70;
    s.course.firefoxes.spawns = {{{25, 170}, SpawnSide::Left, 1}, {{80, 170}, SpawnSide::Right, -1}};
    s.course.firefoxes.interval = 0;
    s.course.firefoxes.respawnDelay = 0.35;
    s.course.firefoxes.motion.emergeDuration = 0;
    s.combat.hammerCenters = {{50, 161}};
    s.reset();
    s.step(15, {1});
    check(s.count(Event::HazardDestroyedByHammer) == 1 && combat.firefoxCount() == 0 && combat.pendingFirefoxes() == 1 &&
          !combat.flashes().empty() && s.player().deathCause() == DeathCause::None, "active hammer destroys once and reserves a replacement");
    s.step(24, {1});
    check(s.count(Event::FirefoxSpawned) == 2 && combat.firefoxCount() == 1 && combat.lastFirefoxSide() == SpawnSide::Left,
          "the replacement uses Mario's new side when the delay expires");

    s.combat.hammerCenters.clear();
    s.course.firefoxes.spawns[1].feet.x = 70;
    s.course.firefoxes.motion.walkSpeed = 32;
    s.reset();
    s.step();
    s.step(32, {1, 0, true});
    check(s.count(Event::PlayerJumpedOverFirefox) == 1 && s.player().deathCause() == DeathCause::None,
          "a safe crossing emits one typed jump event on landing");
    s.reset();
    s.step(22, {1});
    check(s.player().deathCause() == DeathCause::Firefox && s.count(Event::PlayerDeathStarted) == 1,
          "normal contact starts one typed death");
}

void foxGeometryAndKongPriority() {
    Scenario s;
    auto geometry = s.geometry;
    geometry.platforms[1].active = false;
    FireballConfig motion;
    motion.emergeDuration = 0;
    motion.ladderPercent = 100;
    motion.pursuitPercent = 0;
    std::mt19937 random(7);
    Fireball guard(1, {103, 170}, -1, motion, FlameKind::Firefox);
    for (int i = 0; i < 35; ++i) guard.update(geometry, {}, {25, 170}, 1, motion, random, tick);
    check(guard.feet().x >= 98 && guard.direction() == 1, "a Firefox reverses at the removed rivet");
    Fireball unsupported(2, {94, 170}, -1, motion, FlameKind::Firefox);
    unsupported.update(geometry, {}, {25, 170}, 1, motion, random, tick);
    check(unsupported.state() == FireballState::Falling && near(unsupported.feet().x, 94) && unsupported.feet().y > 170,
          "a Firefox over a newly removed rivet falls without jumping or teleporting");
    Fireball climber(3, {50, 170}, 1, motion, FlameKind::Firefox);
    for (int i = 0; i < 15; ++i) climber.update(geometry, {0}, {55, 126}, 1, motion, random, tick);
    check(climber.activeLadder() == 0, "contextual movement can choose an eligible ladder");
    for (int i = 0; i < 94; ++i) climber.update(geometry, {0}, {20, 170}, 1, motion, random, tick);
    check(!climber.activeLadder() && near(climber.feet().y, 126), "a committed Firefox finishes its climb");

    motion.decisionInterval = 0.1;
    motion.pursuitPercent = 100;
    Fireball seeker(4, {145, 170}, 1, motion, FlameKind::Firefox);
    seeker.update(geometry, {}, {110, 170}, 1, motion, random, tick);
    check(seeker.direction() == 1, "the Firefox keeps its initial direction until a decision tick");
    for (int i = 0; i < 9; ++i) seeker.update(geometry, {}, {110, 170}, 1, motion, random, tick);
    check(seeker.direction() == -1 && seeker.lastDecision() == FireballDecision::PursuitTurn,
          "a contextual decision can turn the Firefox toward Mario on a supported route");

    s.course.rivets = {{1}};
    s.course.kong = RivetKongPlacement{{114, 170}, -1, Rect{104, 147, 20, 23}};
    s.reset();
    s.step(20, {1});
    check(s.player().deathCause() == DeathCause::Kong && s.count(Event::RivetRemoved) == 0 && s.live().platforms[1].active,
          "a lethal Kong contact on the rivet exit takes priority over the last removal");
    s.course.rivets.clear();
    s.geometry.playerSpawn = {55, 170};
    s.course.kong = RivetKongPlacement{{78, 170}, -1, Rect{73, 145, 15, 25}, Rect{47, 140, 23, 16}};
    s.reset();
    s.step(34, {0, 0, true});
    check(s.count(Event::PlayerJumpedNearKong) == 1 && s.player().deathCause() == DeathCause::None,
          "a safe jump in the authored Kong proximity region emits one scoring fact");
}

void fixtureRoute() {
    Scenario s;
    const auto& fixture = rivetLab();
    s.geometry = fixture.geometry;
    s.course = fixture.course;
    s.course.firefoxes.spawns.clear(); // Isolate the actual fixture's walking and ladder route.
    s.markers = fixture.markers;
    s.reset();
    s.step(156, {1});
    s.step(100, {0, -1});
    s.step(94, {-1});
    check(s.game.rivets().completed() && s.game.startRivetDefeat(fixture.defeat),
          "the lab route reaches both rivets and starts the fixture's defeat cue");
}
} // namespace

int main() {
    try {
        supportAndReset();
        defeatTimeline();
        enemiesAndCombat();
        foxGeometryAndKongPriority();
        fixtureRoute();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
