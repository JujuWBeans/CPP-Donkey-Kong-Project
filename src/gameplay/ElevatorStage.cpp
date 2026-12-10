#include "gameplay/ElevatorStage.hpp"

#include "gameplay/SurfaceCollision.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
double height(const ElevatorShaft& shaft, double distance) {
    return shaft.direction < 0 ? shaft.bottomY - distance : shaft.topY + distance;
}

double cycle(double distance, double length) {
    const double remainder = std::fmod(distance, length);
    return remainder < 0.0 ? remainder + length : remainder;
}
}  // namespace

void ElevatorStage::reset(const LevelGeometry& level, const ElevatorCourse& course) {
    course_ = course;
    time_ = 0.0;
    platforms_.clear();
    live_.reset();
    kong_.reset();
    fixedCount_ = level.platforms.size();
    springs_.reset(course_.springs, course_.maxSprings, course_.seed);
    if (course_.kong) {
        kong_ = StageKong{course_.kong->feet, course_.kong->direction};
    }
    if (!course_.shafts.empty()) {
        live_ = level;
    }
    for (std::size_t i = 0; i < course_.shafts.size(); ++i) {
        const auto& shaft = course_.shafts[i];
        const double length = shaft.bottomY - shaft.topY;
        if (!std::isfinite(length) || !std::isfinite(shaft.leftX + shaft.width) ||
            !std::isfinite(shaft.startOffset) || !std::isfinite(shaft.speed) ||
            !(length > 0.0 && shaft.width > 0.0 && shaft.platformHeight > 0.0 && shaft.speed > 0.0) ||
            shaft.count == 0) {
            continue;
        }
        const double spacing = shaft.spacing == 0.0 ? length / shaft.count : shaft.spacing;
        const double last = (shaft.count - 1) * spacing;
        if (!std::isfinite(spacing) || spacing < shaft.platformHeight || (shaft.circulate &&
            !surface_collision::near(spacing * shaft.count, length)) ||
            (!shaft.circulate && (shaft.startOffset < 0.0 || shaft.startOffset + last >= length))) {
            continue;
        }
        for (std::size_t slot = 0; slot < shaft.count; ++slot) {
            const double distance = shaft.startOffset + slot * spacing;
            const double offset = shaft.circulate ? cycle(distance, length) : distance;
            const double y = height(shaft, offset);
            const auto id = platforms_.size();
            platforms_.push_back({i, live_->platforms.size(), offset});
            live_->platforms.push_back({{shaft.leftX, y}, {shaft.leftX + shaft.width, y},
                                        0.0, ElevatorMotion{id, y}});
        }
    }
    advance(level, 0.0);
}

void ElevatorStage::advance(const LevelGeometry& fixed, double seconds) {
    if (live_) {
        if (fixed.platforms.size() != fixedCount_) {
            throw std::invalid_argument("Elevator platform count changed without a stage reset");
        }
        // Preserve the appended elevator slots while updating independently animated fixed geometry.
        std::copy_n(fixed.platforms.begin(), fixedCount_, live_->platforms.begin());
        live_->ladders = fixed.ladders;
        for (auto& platform : platforms_) {
            auto& surface = live_->platforms[platform.surfaceIndex];
            auto& motion = *surface.elevator;
            motion.previousY = surface.left.y;
            motion.recycled = false;
            if (!motion.active) {
                continue;
            }
            const auto& shaft = course_.shafts[platform.shaft];
            const double length = shaft.bottomY - shaft.topY;
            platform.phaseDistance += seconds * shaft.speed;
            if (platform.phaseDistance >= length) {
                motion.active = shaft.circulate;
                motion.recycled = shaft.circulate;
                platform.phaseDistance = shaft.circulate ? cycle(platform.phaseDistance, length) : length;
            }
            surface.left.y = surface.right.y = height(shaft, platform.phaseDistance);
        }
    }
    time_ += seconds;
    if (kong_) {
        const auto& config = *course_.kong;
        const double phase = config.beatEvery > 0.0 ? cycle(time_ + config.phaseOffset, config.beatEvery) : 0.0;
        kong_->beating = config.beatEvery > 0.0 && phase < config.beatDuration;
        kong_->alternateFist = cycle(phase, 0.18) > 0.09;
    }
}

bool ElevatorStage::riderReachedLethalBoundary(std::size_t id) const {
    if (id >= platforms_.size()) {
        return false;
    }
    const auto& platform = platforms_[id];
    const auto& motion = *live_->platforms[platform.surfaceIndex].elevator;
    return course_.shafts[platform.shaft].lethalRetirement && (motion.recycled || !motion.active);
}
