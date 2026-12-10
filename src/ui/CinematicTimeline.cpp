#include "ui/CinematicTimeline.hpp"

#include <algorithm>

namespace ui {
namespace {
constexpr unsigned arrivalEnd = 30;
constexpr unsigned climbEnd = 150;
constexpr unsigned transferEnd = 192;
constexpr unsigned releaseEnd = 258;
constexpr unsigned openingEnd = 306;
constexpr unsigned heightEnd = 108;
constexpr unsigned rungTicks = 20;
constexpr Point lowerLanding{43, 221};
constexpr Point upperLanding{43, 65};
constexpr Point upperPlatform{69, 66};
constexpr Point carriedOffset{8, -13};

double amount(double tick, double from, double to) {
    return std::clamp((tick - from) / (to - from), 0.0, 1.0);
}
Point between(Point a, Point b, double t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}
} // namespace

std::optional<OpeningCue> CinematicTimeline::advance() {
    if (finished()) return std::nullopt;
    ++ticks_;
    if (screen_ == CinematicScreen::Height) return std::nullopt;
    if (ticks_ > arrivalEnd && ticks_ < climbEnd && (ticks_ - arrivalEnd) % rungTicks == 0) {
        return OpeningCue::Rung;
    }
    if (ticks_ == transferEnd) return OpeningCue::Latch;
    if (ticks_ == releaseEnd) return OpeningCue::Settle;
    return std::nullopt;
}

bool CinematicTimeline::finished() const {
    return ticks_ >= (screen_ == CinematicScreen::Opening ? openingEnd : heightEnd);
}

OpeningFrame CinematicTimeline::opening() const {
    OpeningPhase phase = OpeningPhase::Reveal;
    Point kong = upperPlatform;
    if (ticks_ < arrivalEnd) {
        phase = OpeningPhase::Arrival;
        kong = between({18, 221}, lowerLanding, amount(ticks_, 0, arrivalEnd));
    } else if (ticks_ < climbEnd) {
        phase = OpeningPhase::Climb;
        kong = between(lowerLanding, upperLanding, amount(ticks_, arrivalEnd, climbEnd));
    } else if (ticks_ < transferEnd) {
        phase = OpeningPhase::Transfer;
        kong = between(upperLanding, upperPlatform, amount(ticks_, climbEnd, transferEnd));
    } else if (ticks_ < releaseEnd) {
        phase = OpeningPhase::Release;
    }
    const bool carried = ticks_ < transferEnd;
    const Point attachment{kong.x + carriedOffset.x, kong.y + carriedOffset.y};
    const Point pauline = carried ? attachment : between(attachment, {94, 66}, amount(ticks_, transferEnd, transferEnd + 16));
    return {phase, kong, pauline, carried, ticks_ / 10 % 2 != 0};
}

double CinematicTimeline::girderSettle(std::size_t index, std::size_t count) const {
    if (index >= count) return 0.0;
    // Odd decks and then even decks settle, bottom to top within each group.
    const std::size_t order = index / 2 + (index % 2 == 0 ? count / 2 : 0);
    const double start = transferEnd + 44.0 * order / static_cast<double>(count);
    return amount(ticks_, start, start + 15);
}
} // namespace ui
