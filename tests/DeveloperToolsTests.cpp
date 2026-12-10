#include "gameplay/ConveyorLab.hpp"
#include "levels/ElevatorBoard.hpp"
#include "levels/GirderStage.hpp"
#include "levels/RivetBoard.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void sharedStageTools() {
    const auto& girder = girderStage();
    std::vector<GameplayEvent> events;
    StageGameplay runtime;
    girder.load(runtime, events, false);
    const auto place = [&](const LevelDefinition& stage, TestObject kind, std::optional<Point> at = {}) {
        return runtime.placeTestObject(stage.geometry, stage.barrels, stage.combat, kind, at, -1, 3, events);
    };
    const auto& floor = girder.geometry.platforms.front();
    const Point floorAnchor{80, floor.heightAt(80)};
    check(!place(girder, TestObject::WoodBarrel, Point{80, 0}) &&
          !place(girder, TestObject::Hat, Point{70, 15}) &&
          !runtime.movePlayerForTest(girder.geometry, {10, 0}), "unsupported test positions are rejected");
    check(!place(girder, TestObject::Fireball), "a spawn on top of Mario is rejected");
    check(runtime.movePlayerForTest(girder.geometry, {57, floor.heightAt(57)}), "move away from the authored fireball start");
    check(place(girder, TestObject::WoodBarrel) && place(girder, TestObject::BlueBarrel) &&
          place(girder, TestObject::WildBarrel) && place(girder, TestObject::Fireball),
          "the production barrel board accepts its authored spawn types");
    check(!place(girder, TestObject::Firefox) && !place(girder, TestObject::Tub) &&
          !place(girder, TestObject::Spring), "hazards require their own stage routes");
    runtime.clearTestHazards();
    check(runtime.barrels().barrels().empty() && runtime.combat().fireballs().empty(),
          "clearing removes hazards while keeping authored apparatus");
    check(place(girder, TestObject::Hammer, floorAnchor) && place(girder, TestObject::Hat, floorAnchor) &&
          place(girder, TestObject::Purse, floorAnchor) && place(girder, TestObject::Parasol, floorAnchor),
          "the spawn panel can create live pickups on support");
    check(runtime.movePlayerForTest(girder.geometry, floorAnchor) && runtime.player().grounded() &&
          runtime.player().velocity().x == 0 && !runtime.player().activeLadder(),
          "moving Mario to a live floor clears motion and ladder attachment");
    HazardInput disabled;
    disabled.automaticSpawn = disabled.automaticStageSpawns = false;
    runtime.update(girder.geometry, girder.barrels, {}, disabled, tick, events);
    check(runtime.combat().hammer().active() && runtime.objectives().collectibles().size() == 6,
          "real pickup mechanics run with automatic spawning off");

    const auto& lift = elevatorBoard();
    lift.load(runtime, events, false);
    check(!runtime.combat().hammer().active() && runtime.barrels().emitters().empty() &&
          runtime.objectives().collectibles().size() == 2 && runtime.elevators().platforms().size() == 6,
          "switching board restores production-owned configuration and clears old runtime state");
    const double phase = runtime.elevators().platforms()[0].phaseDistance;
    runtime.update(lift.geometry, lift.barrels, {}, disabled, tick, events, StageTickMode::Paused);
    check(runtime.elevators().platforms()[0].phaseDistance == phase, "pause holds the entire fixed step");
    runtime.update(lift.geometry, lift.barrels, {}, disabled, tick, events);
    check(runtime.elevators().platforms()[0].phaseDistance == phase + 0.5, "one update moves a lift exactly one tick");
    for (int i = 0; i < 260; ++i) runtime.update(lift.geometry, lift.barrels, {}, disabled, tick, events);
    check(runtime.elevators().springs().springs().empty() && runtime.combat().fireballs().empty() &&
          place(lift, TestObject::Spring) && place(lift, TestObject::Fireball),
          "automatic switch holds spring and fireball schedules while allowing validated manual placement");

    const auto& conveyor = conveyorLab();
    runtime.reset(conveyor.geometry, conveyor.barrels, conveyor.combat, conveyor.markers, events, conveyor.conveyors);
    for (int i = 0; i < 130; ++i) runtime.update(conveyor.geometry, conveyor.barrels, {}, disabled, tick, events);
    check(runtime.conveyors().tubs().empty() && runtime.conveyors().beltOffsets()[0] > 0 &&
          runtime.placeTestObject(conveyor.geometry, conveyor.barrels, conveyor.combat, TestObject::Tub,
                                  {}, 1, 3, events), "tubs can be disabled while authored belts still move");

    const auto& bolt = rivetBoard();
    bolt.load(runtime, events, false);
    for (int i = 0; i < 400; ++i) runtime.update(bolt.geometry, bolt.barrels, {}, disabled, tick, events);
    check(runtime.combat().firefoxCount() == 0 && place(bolt, TestObject::Firefox) &&
          runtime.combat().lastFirefoxSide() == SpawnSide::Right,
          "manual Firefox placement keeps opposite-side rules");
    check(!runtime.startRivetDefeat(*bolt.defeat) && runtime.startRivetDefeat(*bolt.defeat, true),
          "test preview is explicit and the ordinary objective remains gated");
    girder.load(runtime, events);
    check(!runtime.objectives().sequence().started() && runtime.rivets().rivets().empty() &&
          runtime.combat().firefoxCount() == 0, "fresh gameplay clears Demo preview and enemy state");
}
} // namespace

int main() {
    try {
        sharedStageTools();
        std::cout << "Passed shared production loaders and validated developer stage commands.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
