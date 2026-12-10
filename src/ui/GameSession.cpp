#include "ui/GameSession.hpp"

namespace ui {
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
