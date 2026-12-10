#pragma once

#include <cstdint>
#include <filesystem>

namespace ui {
class HighScore {
public:
    explicit HighScore(std::filesystem::path file = {});
    std::uint64_t best() const { return best_; }
    bool observe(std::uint64_t score);
    bool save();

private:
    std::filesystem::path file_;
    std::uint64_t best_ = 0;
    std::uint64_t saved_ = 0;
};
}
