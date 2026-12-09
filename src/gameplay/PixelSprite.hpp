#pragma once

#include "levels/LevelGeometry.hpp"

#include <allegro5/allegro_primitives.h>

#include <array>
#include <cmath>
#include <string_view>

namespace sprite {
template <std::size_t Height>
using Frame = std::array<std::string_view, Height>;

template <std::size_t Height>
constexpr bool rectangular(const Frame<Height>& frame, std::size_t width) {
    for (const auto row : frame) {
        if (row.size() != width) return false;
    }
    return true;
}

template <std::size_t Height, typename Ink>
void draw(const Frame<Height>& frame, Point feet, Ink ink, bool mirror = false, int turns = 0) {
    const int width = static_cast<int>(frame.front().size());
    const int height = static_cast<int>(Height);
    const bool sideways = turns % 2 != 0;
    const float left = static_cast<float>(std::round(feet.x)) - (sideways ? height : width) / 2;
    const float top = static_cast<float>(std::round(feet.y)) - (sideways ? width : height);
    for (int row = 0; row < height; ++row) {
        const auto symbolAt = [&](int column) { return frame[row][mirror ? width - 1 - column : column]; };
        for (int column = 0; column < width;) {
            const char symbol = symbolAt(column);
            int end = column + 1;
            while (turns == 0 && end < width && symbolAt(end) == symbol) ++end;
            if (symbol != '.') {
                const int x = turns == 1 ? height - row - 1 : turns == 2 ? width - column - 1 :
                              turns == 3 ? row : column;
                const int y = turns == 1 ? column : turns == 2 ? height - row - 1 :
                              turns == 3 ? width - column - 1 : row;
                al_draw_filled_rectangle(left + x, top + y, left + x + end - column, top + y + 1, ink(symbol));
            }
            column = end;
        }
    }
}
} // namespace sprite
