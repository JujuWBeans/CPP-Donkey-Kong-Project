#pragma once

#include "gameplay/GameplayEvent.hpp"

#include <cstdint>

namespace ui {
// Run totals survive stage resets and respawns; New Game resets the whole run.
class GameSession {
public:
    void reset() { score_ = 0; lives_ = 3; beginLife(); }
    void beginLife() { lifeLost_ = false; }
    void consume(const GameplayEvent& event) {
        if (event.type == GameplayEventType::PlayerDeathStarted && !lifeLost_ && lives_ > 0) {
            --lives_;
            lifeLost_ = true;
        } else if (event.type == GameplayEventType::HazardDestroyedByHammer && !lifeLost_ && lives_ > 0) {
            if (event.hazard == HazardKind::Barrel) score_ += 500;
            else if (event.hazard == HazardKind::Fireball || event.hazard == HazardKind::Firefox) score_ += 800;
        }
    }
    std::uint64_t score() const { return score_; }
    int lives() const { return lives_; }

private:
    std::uint64_t score_ = 0;
    int lives_ = 3;
    bool lifeLost_ = false;
};
} // namespace ui
