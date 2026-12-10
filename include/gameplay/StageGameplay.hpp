#pragma once

#include "gameplay/StageCombat.hpp"
#include "gameplay/StageObjectives.hpp"

enum class StageTickMode { Active, Paused, Presentation };
enum class TestObject { WoodBarrel, BlueBarrel, WildBarrel, Fireball, Firefox, Tub,
                        Spring, Hammer, Purse, Hat, Parasol };

class StageGameplay {
public:
    StageGameplay(PlayerConfig player = {}, HazardConfig barrels = {}, CombatConfig combat = {});
    void reset(const LevelGeometry& level, const BarrelCourse& barrels, const CombatCourse& combat,
               const StageMarkers& markers, std::vector<GameplayEvent>& events,
               const ConveyorCourse& conveyors = {}, const ElevatorCourse& elevators = {},
               const RivetCourse& rivets = {}, RivetReset rivetReset = RivetReset::RestoreAll,
               bool primeEnemies = true);
    void update(const LevelGeometry& level, const BarrelCourse& course, const PlayerInput& input,
                HazardInput hazards, double seconds, std::vector<GameplayEvent>& events,
                StageTickMode mode = StageTickMode::Active, bool combatEnabled = true);
    bool startSequence(CharacterCue cue, const BarrelCourse& course);
    bool startRivetDefeat(KongDefeatCue cue, bool preview = false);
    bool killPlayer(DeathCause cause, std::vector<GameplayEvent>& events, std::size_t sourceId = 0);
    bool placeTestObject(const LevelGeometry& level, const BarrelCourse& barrels,
                         const CombatCourse& combat, TestObject kind, std::optional<Point> anchor,
                         int facing, int difficulty, std::vector<GameplayEvent>& events);
    bool movePlayerForTest(const LevelGeometry& level, Point anchor);
    void clearTestHazards();

    const Player& player() const { return player_; }
    const BarrelHazards& barrels() const { return barrels_; }
    BarrelHazards& barrels() { return barrels_; }
    const StageCombat& combat() const { return combat_; }
    StageCombat& combat() { return combat_; }
    const StageObjectives& objectives() const { return objectives_; }
    const ConveyorStage& conveyors() const { return conveyors_; }
    const ElevatorStage& elevators() const { return elevators_; }
    const RivetStage& rivets() const { return rivets_; }
    const LevelGeometry& geometry(const LevelGeometry& level) const {
        return rivets_.geometry(elevators_.geometry(conveyors_.geometry(level)));
    }

private:
    Player player_;
    BarrelHazards barrels_;
    StageCombat combat_;
    StageObjectives objectives_;
    ConveyorStage conveyors_;
    ElevatorStage elevators_;
    RivetStage rivets_;
    std::size_t authoredPlatformCount_ = 0;
    std::size_t authoredLadderCount_ = 0;
    std::size_t nextJumpAwardId_ = 1;
};
