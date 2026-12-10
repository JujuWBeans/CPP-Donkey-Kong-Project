#pragma once

#include "gameplay/GameplayEvent.hpp"
#include "levels/LevelDefinition.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <set>
#include <tuple>
#include <vector>

namespace ui {
inline constexpr unsigned maxHeightIndex = 5;

struct BoardProgress {
    unsigned cycle = 1;
    unsigned slot = 0;
    std::size_t boardsAdvanced = 0;
    unsigned heightIndex() const {
        return static_cast<unsigned>(std::min<std::size_t>(boardsAdvanced, maxHeightIndex));
    }
};

// A registry slot identifies a provider, while a route slot identifies a visit.
using BoardProviders = std::array<std::optional<std::size_t>, 4>;
const std::vector<BoardType>& usBoardOrder(unsigned cycle);

struct ScoreAward {
    GameplayEventType type;
    std::uint64_t points;
};

// Run totals survive stage resets and respawns; New Game resets the whole run.
class GameSession {
public:
    explicit GameSession(std::uint64_t extraLifeThreshold = 7000, bool unlimitedLives = false)
        : extraLifeThreshold_(extraLifeThreshold), unlimitedLives_(unlimitedLives) {}
    void reset();
    void beginLife();
    void beginBoard(BoardType board);
    std::vector<ScoreAward> consumeTick(const std::vector<GameplayEvent>& events);
    std::uint64_t consume(const GameplayEvent& event);
    bool advanceBoardClock(const std::vector<GameplayEvent>& events, bool grounded, bool boardWon = false);
    std::uint64_t awardCompletionBonus();
    static constexpr unsigned startingBonusFor(unsigned cycle) { return 4000 + 1000 * std::clamp(cycle, 1u, 4u); }
    unsigned startingBonus() const { return startingBonus_; }
    unsigned remainingBonus() const { return remainingBonus_; }
    double remainingBonusFraction() const {
        return startingBonus_ ? static_cast<double>(remainingBonus_) / startingBonus_ : 1.0;
    }
    int hazardDifficulty() const;
    std::uint64_t score() const { return score_; }
    int lives() const { return lives_; }
    std::size_t levelIndex() const { return levelIndex_; }
    BoardProgress progress() const { return progress_; }
    void reset(const BoardProviders& providers);
    bool advanceLevel(const BoardProviders& providers);
    bool hasNextLevel(std::size_t levelCount) const { return levelIndex_ + 1 < levelCount; }
    bool advanceLevel(std::size_t levelCount) {
        if (!hasNextLevel(levelCount)) return false;
        ++levelIndex_;
        ++progress_.slot;
        ++progress_.boardsAdvanced;
        return true;
    }

private:
    std::uint64_t addScore(std::uint64_t points);
    bool acceptOnce(const GameplayEvent& event);
    std::uint64_t pointsFor(const GameplayEvent& event);
    void recordDeath();

    std::uint64_t extraLifeThreshold_;
    bool unlimitedLives_;
    std::uint64_t score_ = 0;
    int lives_ = 3;
    bool lifeLost_ = false;
    bool extraLifeAwarded_ = false;
    std::size_t levelIndex_ = 0;
    BoardProgress progress_;
    BoardType board_ = BoardType::Barrels;
    bool boardActive_ = false;
    bool boardCleared_ = false;
    unsigned startingBonus_ = 0;
    unsigned remainingBonus_ = 0;
    unsigned boardTicks_ = 0;
    unsigned bonusPeriod_ = 0;
    unsigned bonusTicks_ = 0;
    unsigned expiryTicks_ = 0;
    bool expiryReported_ = false;
    std::set<std::tuple<GameplayEventType, HazardKind, std::size_t, std::size_t>> handled_;
    std::mt19937 awards_{3153};
};
} // namespace ui
