#pragma once

#include "gameplay/BarrelHazards.hpp"
#include "gameplay/ConveyorStage.hpp"
#include "gameplay/ElevatorStage.hpp"
#include "gameplay/Fireball.hpp"
#include "gameplay/Hammer.hpp"
#include "gameplay/OilDrum.hpp"
#include "gameplay/RivetStage.hpp"

#include <cstdint>
#include <optional>
#include <random>
#include <vector>

struct FireballSpawn {
    Point feet;
    int direction = 1;
};

struct OilDrumRules {
    bool startsBurning = false;
    std::optional<Rect> lethalFlame = std::nullopt;
};

struct TimedFireballSpawn {
    std::size_t spawn = 0;
    double firstDelay = 0.0;
    double interval = 0.0;  // Zero requests one successful spawn.
    std::optional<std::size_t> burningDrum = std::nullopt;
};

struct CombatCourse {
    std::vector<FireballSpawn> fireballSpawns;
    std::vector<std::size_t> fireballLadders;
    std::vector<Point> hammerCenters;
    std::vector<std::optional<std::size_t>> oilFireballSpawns; // Drum index -> spawn index.
    bool steerUsingOilState = true;
    std::vector<OilDrumRules> oilRules{};
    std::vector<TimedFireballSpawn> timedFireballs{};
};

struct CombatConfig {
    OilConfig oil;
    FireballConfig fireball;
    HammerConfig hammer;
    std::size_t maxFireballs = 5;
    double safeFallDistance = 20.0;
    double maxFireballClearance = 10.0;
    double flashDuration = 0.26;
    std::uint32_t seed = 3153;
};

struct DestructionFlash {
    Point contact;
    double remaining;
    HazardKind hazard = HazardKind::None;
};

class StageCombat {
public:
    explicit StageCombat(CombatConfig config = {});
    void reset(const CombatCourse& course, const BarrelCourse& barrels, const FirefoxCourse& firefoxes = {});
    void primeFirefoxes(const LevelGeometry& level, const Player& player, std::vector<GameplayEvent>& events);
    void update(Player& player, BarrelHazards& barrels, const LevelGeometry& level,
                const BarrelCourse& barrelCourse, const PlayerInput& playerInput,
                HazardInput hazards, double seconds, std::vector<GameplayEvent>& events,
                bool combatEnabled = true, ConveyorStage* conveyors = nullptr, ElevatorStage* elevators = nullptr,
                const RivetKongPlacement* kong = nullptr);
    bool spawnFireball(const LevelGeometry& level, std::vector<GameplayEvent>& events,
                       std::size_t spawnIndex = 0);
    bool spawnFirefox(const LevelGeometry& level, const Player& player, std::vector<GameplayEvent>& events) {
        return spawnFirefox(level, player, player, events);
    }
    void clearEnemies();
    void placeHammer(Point center) { hammer_.addPickup(center); }
    bool kill(Player& player, DeathCause cause, std::vector<GameplayEvent>& events,
              std::size_t sourceId = 0);
    void setOilLit(bool lit, std::size_t drumIndex = 0);

    const std::vector<OilDrum>& oilDrums() const { return oilDrums_; }
    const Hammer& hammer() const { return hammer_; }
    std::optional<Rect> oilFlameRegion(std::size_t index) const {
        return index < course_.oilRules.size() ? course_.oilRules[index].lethalFlame : std::nullopt;
    }
    const std::vector<Fireball>& fireballs() const { return fireballs_; }
    const std::vector<DestructionFlash>& flashes() const { return flashes_; }
    bool hasFireballCapacity() const;
    bool allowsBlueRelease() const;
    std::size_t pendingFireballs() const;
    std::size_t firefoxCount() const;
    std::size_t pendingFirefoxes() const { return firefoxRespawns_.size(); }
    std::optional<SpawnSide> lastFirefoxSide() const { return firefoxSide_; }

private:
    struct FlameHit { DeathCause cause; std::size_t id; };
    std::optional<FlameHit> updateFireballs(const LevelGeometry& level, const Player& before, const Player& after,
                               const HazardInput& hazards, double seconds, std::vector<GameplayEvent>& events);
    bool spawnFirefox(const LevelGeometry& level, const Player& before, const Player& after,
                      std::vector<GameplayEvent>& events);
    void advanceFirefoxSpawns(const LevelGeometry& level, const Player& before, const Player& after,
                              int difficulty, double seconds, std::vector<GameplayEvent>& events);
    void finishJump(const LevelGeometry& level, const Player& player, std::vector<GameplayEvent>& events);
    bool spawnReadyFireball(const LevelGeometry& level, std::vector<GameplayEvent>& events,
                            std::size_t spawnIndex);
    std::optional<std::size_t> linkedSpawn(std::size_t drumIndex) const;

    CombatConfig config_;
    CombatCourse course_;
    std::vector<OilDrum> oilDrums_;
    Hammer hammer_;
    std::mt19937 random_;
    std::mt19937 firefoxRandom_;
    std::mt19937 firefoxSpawnRandom_;
    FirefoxCourse firefoxCourse_;
    double nextFirefox_ = 0.0;
    std::size_t initialFirefoxes_ = 0;
    std::optional<SpawnSide> firefoxSide_;
    std::vector<double> firefoxRespawns_;
    std::vector<Fireball> fireballs_;
    std::vector<double> timedFireballs_;
    std::vector<DestructionFlash> flashes_;
    std::optional<Point> jumpStart_;
    std::vector<GameplayEvent> clearedFireballs_;
    bool nearKongDuringJump_ = false;
    std::size_t nextFireballId_ = 1;
    std::size_t deathSource_ = 0;
};
