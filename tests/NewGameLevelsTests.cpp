#include "levels/NewGameLevels.hpp"
#include "gameplay/StageValidation.hpp"
#include "ui/GameSession.hpp"

#include <iostream>
#include <set>
#include <stdexcept>

namespace {
void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

void registeredLevelsAreValid() {
    const auto& levels = newGameLevels();
    check(!levels.empty(), "New Game always has a starting level");
    std::set<BoardType> registered;
    for (const auto& level : levels) {
        check(!level.name.empty(), "each level has a window title");
        check(registered.insert(level.board).second, "each production board identity has one provider");
        const auto issues = validateStageConfiguration(level.geometry, level.barrels, level.combat,
            level.markers, level.conveyors, level.elevators, level.rivets);
        for (const auto& issue : issues) std::cerr << level.name << ": " << issue << '\n';
        check(issues.empty(), "every registered level passes preflight");
        check(!level.markers.goals.empty() || !level.rivets.rivets.empty(), "each level has a completion objective");
        if (!level.rivets.rivets.empty()) check(level.defeat.has_value(), "rivet levels supply their defeat cue");
        StageGameplay gameplay;
        std::vector<GameplayEvent> events;
        level.load(gameplay, events);
        if (level.defeat) check(gameplay.rivets().kong().has_value(), "a defeat cue needs an authored Kong");
        else check(gameplay.startSequence(level.completion, level.barrels), "the authored completion cue can run");
    }
    check(registered.count(BoardType::Barrels) && registered.count(BoardType::Conveyors) && registered.count(BoardType::Elevators) &&
          registered.count(BoardType::Rivets), "existing production boards remain registered");
}

void addLevelWithoutChangingTheRuntime() {
    LevelDefinition next;
    next.name = "Test Second Level";
    next.geometry = {{0, 0, 224, 256}, {60, 200}, {{{12, 200}, {210, 200}}}, {}};
    next.markers.collectibles = {{CollectibleKind::Hat, {60, 192}}};
    next.markers.goals = {{{56, 199, 8, 3}, 0}};
    const auto& first = newGameLevels().front();
    const std::vector<LevelDefinition> levels{first, next, first};
    StageGameplay gameplay;
    ui::GameSession session(1200);
    std::vector<GameplayEvent> events;
    levels[0].load(gameplay, events);
    GameplayEvent pickup{GameplayEventType::ItemCollected};
    pickup.collectibleKind = CollectibleKind::Purse;
    for (int i = 0; i < 4; ++i) session.consume(pickup);
    check(session.lives() == 4 && session.hasNextLevel(levels.size()), "first level has earned a bonus and a successor");
    check(session.advanceLevel(levels.size()), "append order selects the second level");
    levels[session.levelIndex()].load(gameplay, events);
    session.beginLife();
    check(session.levelIndex() == 1 && session.score() == 1200 && session.lives() == 4,
          "moving to the next level preserves score, lives and progress");
    check(gameplay.player().feet().x == 60 && gameplay.barrels().emitters().empty() &&
          gameplay.combat().oilDrums().empty() && gameplay.combat().hammer().pickups().empty() &&
          gameplay.objectives().collectibles().size() == 1,
          "the common loader replaces geometry and clears the previous level's objects");
    events.clear();
    gameplay.update(next.geometry, next.barrels, {}, {0, 1, false, false}, 1.0 / 60.0, events);
    bool goal = false;
    for (const auto& event : events) {
        session.consume(event);
        goal = goal || event.type == GameplayEventType::StageGoalReached;
    }
    check(goal && session.score() == 1500 && session.lives() == 4, "a newly added level uses existing goals and scoring");
    session.consume({GameplayEventType::PlayerDeathStarted});
    levels[session.levelIndex()].load(gameplay, events);
    session.beginLife();
    check(session.levelIndex() == 1 && session.lives() == 3 && session.score() == 1500,
          "death retries the current level without resetting the run");
    check(session.advanceLevel(levels.size()) && session.levelIndex() == 2, "a later slot can reuse an earlier board");
    levels[session.levelIndex()].load(gameplay, events);
    check(gameplay.barrels().emitters().size() == first.barrels.throwers.size() &&
          gameplay.objectives().collectibles().size() == first.markers.collectibles.size() &&
          session.lives() == 3 && session.score() == 1500, "a repeated provider restores fresh state with run totals intact");
    check(!session.hasNextLevel(levels.size()) && !session.advanceLevel(levels.size()) && session.levelIndex() == 2,
          "clearing the last level cannot advance past the list");
    session.reset();
    check(session.levelIndex() == 0 && session.lives() == 3 && session.score() == 0, "New Game returns to level one");
    check(!session.hasNextLevel(0) && !session.advanceLevel(0), "an empty list cannot advance");
}
} // namespace

int main() {
    try {
        registeredLevelsAreValid();
        addLevelWithoutChangingTheRuntime();
        std::cout << "Passed registered-level validation, loading, progression, persistent totals and retry.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
