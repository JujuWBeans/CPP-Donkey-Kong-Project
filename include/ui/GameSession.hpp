#pragma once

#include "gameplay/GameplayEvent.hpp"
#include "levels/LevelDefinition.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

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

// Run totals survive stage resets and respawns; New Game resets the whole run.
class GameSession {
public:
    void reset() {
        score_ = 0;
        lives_ = 3;
        extraLifeAwarded_ = false;
        levelIndex_ = 0;
        progress_ = {};
        beginLife();
    }
    void beginLife() { lifeLost_ = false; }
    std::uint64_t consume(const GameplayEvent& event) {
        const auto previousScore = score_;
        if (event.type == GameplayEventType::PlayerDeathStarted && !lifeLost_ && lives_ > 0) {
            --lives_;
            lifeLost_ = true;
        } else if (event.type == GameplayEventType::HazardDestroyedByHammer && !lifeLost_ && lives_ > 0) {
            if (event.hazard == HazardKind::Barrel || event.hazard == HazardKind::CementTub) addScore(500);
            else if (event.hazard == HazardKind::Fireball || event.hazard == HazardKind::Firefox) addScore(500);
        } else if (event.type == GameplayEventType::ItemCollected && event.collectibleKind &&
                   !lifeLost_ && lives_ > 0) {
            addScore(500);
        } else if (event.type == GameplayEventType::PlayerJumpedOverBarrel && !lifeLost_ && lives_ > 0) {
            addScore(100);
        } else if ((event.type == GameplayEventType::PlayerJumpedOverFireball ||
                    event.type == GameplayEventType::PlayerJumpedOverFirefox) && !lifeLost_ && lives_ > 0) {
            addScore(250);
        }
        return score_ - previousScore;
    }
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
    void addScore(std::uint64_t points) {
        score_ += points;
        // This flag belongs to the whole run, so respawning cannot rearm the bonus.
        if (!extraLifeAwarded_ && score_ >= 2000) {
            ++lives_;
            extraLifeAwarded_ = true;
        }
    }

    std::uint64_t score_ = 0;
    int lives_ = 3;
    bool lifeLost_ = false;
    bool extraLifeAwarded_ = false;
    std::size_t levelIndex_ = 0;
    BoardProgress progress_;
};
} // namespace ui
