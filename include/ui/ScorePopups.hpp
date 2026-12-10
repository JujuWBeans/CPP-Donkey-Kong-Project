#pragma once

#include "gameplay/GameplayEvent.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ui {
enum class ScorePopupKind { Smash, Jump, Collectible, Rivet };

struct ScorePopup {
    std::uint64_t points;
    Point origin;
    ScorePopupKind kind;
    double age = 0.0;
    static constexpr double lifetime = 0.60;

    Point position() const {
        const double t = std::clamp(age / lifetime, 0.0, 1.0);
        return {origin.x + 2.0 * t, origin.y - 17.0 * (1.0 - (1.0 - t) * (1.0 - t))};
    }
    double opacity() const { return std::clamp((lifetime - age) / 0.18, 0.0, 1.0); }
};

// Presentation only: points come from GameSession's accepted award, never inferred here.
class ScorePopups {
public:
    void clear() { active_.clear(); }
    const std::vector<ScorePopup>& active() const { return active_; }

    void add(std::uint64_t points, GameplayEventType event, Point playerFeet) {
        if (points == 0 || !std::isfinite(playerFeet.x) || !std::isfinite(playerFeet.y)) return;
        ScorePopupKind kind;
        switch (event) {
        case GameplayEventType::HazardDestroyedByHammer: kind = ScorePopupKind::Smash; break;
        case GameplayEventType::PlayerJumpedOverBarrel:
        case GameplayEventType::PlayerJumpedOverFireball:
        case GameplayEventType::PlayerJumpedOverFirefox:
        case GameplayEventType::PlayerJumpedOverCementTub:
        case GameplayEventType::PlayerJumpedOverSpring:
        case GameplayEventType::PlayerJumpedNearKong: kind = ScorePopupKind::Jump; break;
        case GameplayEventType::ItemCollected: kind = ScorePopupKind::Collectible; break;
        case GameplayEventType::RivetRemoved: kind = ScorePopupKind::Rivet; break;
        default: return;
        }
        const Point origin{playerFeet.x + (playerFeet.x > 170 ? -14 : 14), playerFeet.y - 18};
        // One jump can clear multiple barrels. Show their combined accepted award.
        for (auto& popup : active_) {
            if (popup.kind == kind && popup.age < 0.10 &&
                std::abs(popup.origin.x - origin.x) < 20 && std::abs(popup.origin.y - origin.y) < 10) {
                popup.points += points;
                return;
            }
        }
        // Keep different kinds of simultaneous awards legible instead of overprinting.
        for (auto& popup : active_) {
            if (std::abs(popup.position().x - origin.x) < 30 &&
                std::abs(popup.position().y - origin.y) < 11) popup.origin.y -= 10;
        }
        if (active_.size() == 8) active_.erase(active_.begin());
        active_.push_back({points, origin, kind});
    }

    void update(double seconds) {
        if (!std::isfinite(seconds) || seconds <= 0.0) return;
        for (auto& popup : active_) popup.age += seconds;
        active_.erase(std::remove_if(active_.begin(), active_.end(), [](const auto& popup) {
            return popup.age >= ScorePopup::lifetime;
        }), active_.end());
    }

private:
    std::vector<ScorePopup> active_;
};
} // namespace ui
