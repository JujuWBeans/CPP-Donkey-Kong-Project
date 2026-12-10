#include "ui/GameSession.hpp"

#include <limits>

namespace ui {
namespace {
using Event = GameplayEventType;

unsigned at60Hz(unsigned arcadeFrames) {
    return (99 * arcadeFrames + 50) / 100;
}
}

const std::vector<BoardType>& usBoardOrder(unsigned cycle) {
    using Board = BoardType;
    static const std::array<std::vector<Board>, 5> routes{{
        {Board::Barrels, Board::Rivets},
        {Board::Barrels, Board::Elevators, Board::Rivets},
        {Board::Barrels, Board::Conveyors, Board::Elevators, Board::Rivets},
        {Board::Barrels, Board::Conveyors, Board::Barrels, Board::Elevators, Board::Rivets},
        {Board::Barrels, Board::Conveyors, Board::Barrels, Board::Elevators, Board::Barrels, Board::Rivets}
    }};
    return routes[std::clamp(cycle, 1u, 5u) - 1];
}

void GameSession::reset(const BoardProviders& providers) {
    reset();
    levelIndex_ = providers[static_cast<std::size_t>(BoardType::Barrels)].value_or(0);
}

void GameSession::reset() {
    score_ = 0;
    lives_ = 3;
    extraLifeAwarded_ = false;
    levelIndex_ = 0;
    progress_ = {};
    startingBonus_ = remainingBonus_ = boardTicks_ = 0;
    awards_.seed(3153);
    beginLife();
}

void GameSession::beginLife() {
    lifeLost_ = false;
    boardActive_ = false;
    boardCleared_ = false;
    handled_.clear();
}

void GameSession::beginBoard(BoardType board) {
    beginLife();
    board_ = board;
    boardActive_ = true;
    startingBonus_ = remainingBonus_ = startingBonusFor(progress_.cycle);
    bonusPeriod_ = at60Hz(std::max(220u - 2u * (startingBonus_ / 100u), 40u));
    bonusTicks_ = expiryTicks_ = boardTicks_ = 0;
    expiryReported_ = false;
}

int GameSession::hazardDifficulty() const {
    return static_cast<int>(std::min(5u, std::min(progress_.cycle, 5u) + boardTicks_ / at60Hz(2048)));
}

bool GameSession::advanceBoardClock(const std::vector<GameplayEvent>& events, bool grounded, bool boardWon) {
    if (!boardActive_ || lifeLost_ || expiryReported_) return false;
    if (boardTicks_ < 5 * at60Hz(2048)) ++boardTicks_;
    if (remainingBonus_ > 0) {
        unsigned steps = 0;
        if (board_ == BoardType::Barrels) {
            for (const auto& event : events) {
                if (event.type == Event::BarrelSpawned && event.placementIndex && acceptOnce(event)) ++steps;
            }
        } else if (!boardWon && ++bonusTicks_ >= bonusPeriod_) {
            bonusTicks_ = 0;
            steps = 1;
        }
        remainingBonus_ -= 100u * std::min(remainingBonus_ / 100u, steps);
        return false;
    }
    if (expiryTicks_ < at60Hz(256)) ++expiryTicks_;
    expiryReported_ = !boardWon && expiryTicks_ >= at60Hz(256) && grounded;
    return expiryReported_;
}

std::uint64_t GameSession::awardCompletionBonus() {
    if (!boardActive_ || lifeLost_) return 0;
    boardActive_ = false;
    boardCleared_ = true;
    return addScore(remainingBonus_);
}

void GameSession::recordDeath() {
    if (lifeLost_ || lives_ <= 0 || boardCleared_) return;
    if (!unlimitedLives_) --lives_;
    lifeLost_ = true;
    boardActive_ = false;
}

bool GameSession::acceptOnce(const GameplayEvent& event) {
    std::size_t id = event.barrelId ? event.barrelId : event.entityId;
    if (event.type == Event::ItemCollected && event.placementIndex) id = *event.placementIndex + 1;
    return (id == 0 && event.jumpAwardId == 0) ||
        handled_.emplace(event.type, event.hazard, id, event.jumpAwardId).second;
}

std::uint64_t GameSession::pointsFor(const GameplayEvent& event) {
    switch (event.type) {
    case Event::ItemCollected:
        if (event.collectibleKind) {
            constexpr std::array tiers{300u, 500u, 800u};
            return tiers[std::clamp(progress_.cycle, 1u, 3u) - 1];
        }
        return 0;
    case Event::RivetRemoved:
    case Event::PlayerJumpedNearKong: return 100;
    case Event::HazardDestroyedByHammer:
        if (event.hazard == HazardKind::Barrel && !event.blueBarrel) return 300;
        if (event.hazard == HazardKind::Barrel || event.hazard == HazardKind::CementTub ||
            event.hazard == HazardKind::Fireball || event.hazard == HazardKind::Firefox) {
            constexpr std::array tiers{300u, 500u, 800u, 500u};
            return tiers[awards_() & 3u];
        }
        return 0;
    default: return 0;
    }
}

std::vector<ScoreAward> GameSession::consumeTick(const std::vector<GameplayEvent>& events) {
    std::vector<ScoreAward> awards;
    if (std::any_of(events.begin(), events.end(), [](const auto& event) {
        return event.type == Event::PlayerDeathStarted;
    })) recordDeath();
    if (lifeLost_ || boardCleared_ || lives_ <= 0) return awards;
    std::size_t cleared = 0;
    Event firstClearance = Event::PlayerJumpedOverBarrel;
    bool nearKong = false;
    for (const auto& event : events) {
        if (isHazardClearance(event.type)) {
            if (acceptOnce(event)) {
                if (cleared++ == 0) firstClearance = event.type;
            }
            continue;
        }
        if (event.type == Event::HazardDestroyedByHammer || event.type == Event::ItemCollected ||
            event.type == Event::RivetRemoved || (event.type == Event::PlayerJumpedNearKong && !nearKong)) {
            if (event.type == Event::PlayerJumpedNearKong) nearKong = true;
            if (acceptOnce(event)) {
                const auto points = addScore(pointsFor(event));
                if (points) awards.push_back({event.type, points});
            }
        }
    }
    if (cleared) {
        const auto points = addScore(100u + 200u * std::min<std::size_t>(cleared - 1, 2));
        if (points) awards.push_back({firstClearance, points});
    }
    return awards;
}

std::uint64_t GameSession::consume(const GameplayEvent& event) {
    const auto before = score_;
    consumeTick({event});
    return score_ - before;
}

std::uint64_t GameSession::addScore(std::uint64_t points) {
    const auto applied = std::min(points, std::numeric_limits<std::uint64_t>::max() - score_);
    score_ += applied;
    if (!unlimitedLives_ && !extraLifeAwarded_ && extraLifeThreshold_ && score_ >= extraLifeThreshold_) {
        ++lives_;
        extraLifeAwarded_ = true;
    }
    return applied;
}

bool GameSession::advanceLevel(const BoardProviders& providers) {
    // Two cycles cover every type in the shipping route, including a Rivets-to-Barrels wrap.
    auto next = progress_;
    const auto lastCycle = next.cycle + 2;
    while (next.cycle < lastCycle) {
        const auto& order = usBoardOrder(next.cycle);
        if (++next.slot >= order.size()) {
            ++next.cycle;
            next.slot = 0;
        }
        const auto board = usBoardOrder(next.cycle)[next.slot];
        if (const auto index = providers[static_cast<std::size_t>(board)]) {
            ++next.boardsAdvanced;
            progress_ = next;
            levelIndex_ = *index;
            return true;
        }
    }
    return false;
}
} // namespace ui
