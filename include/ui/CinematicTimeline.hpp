#pragma once

#include "levels/LevelGeometry.hpp"

#include <cstdint>
#include <optional>

namespace ui {
enum class CinematicScreen { Opening, Height };
enum class OpeningPhase { Arrival, Climb, Transfer, Release, Reveal };
enum class OpeningCue { Rung, Latch, Settle };

struct OpeningFrame {
    OpeningPhase phase;
    Point kong;
    Point pauline;
    bool carried;
    bool alternate;
};

// Advanced by the application's fixed 60 Hz timer. Rendering only samples the timeline.
class CinematicTimeline {
public:
    explicit CinematicTimeline(CinematicScreen screen) : screen_(screen) {}
    std::optional<OpeningCue> advance();
    CinematicScreen screen() const { return screen_; }
    unsigned ticks() const { return ticks_; }
    bool finished() const;
    OpeningFrame opening() const;
    double girderSettle(std::size_t index, std::size_t count) const;

private:
    CinematicScreen screen_;
    unsigned ticks_ = 0;
};
} // namespace ui
