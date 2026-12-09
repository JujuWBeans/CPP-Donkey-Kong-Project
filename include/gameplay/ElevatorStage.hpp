#pragma once

#include "gameplay/SpringHazards.hpp"
#include "gameplay/StageKong.hpp"

struct ElevatorShaft {
    double leftX;
    double width;
    double platformHeight;
    double topY;
    double bottomY;
    double speed;
    int direction = 1;       // Positive moves down.
    std::size_t count = 1;
    double spacing = 0.0;    // Zero divides the shaft evenly by count.
    double startOffset = 0.0;  // Distance from the entry end.
    bool circulate = true;
    bool lethalRetirement = true;
};

struct ElevatorKongPlacement {
    Point feet;
    int direction = 1;
    double beatEvery = 4.0;
    double beatDuration = 0.5;
    double phaseOffset = 0.0;
};

struct ElevatorCourse {
    std::vector<ElevatorShaft> shafts;
    std::vector<SpringPlacement> springs;
    std::vector<Rect> lethalRegions;
    std::size_t maxSprings = 6;
    std::uint32_t seed = 3155;
    std::optional<ElevatorKongPlacement> kong;
};

struct ElevatorPlatform {
    std::size_t shaft;
    std::size_t surfaceIndex;
    double phaseDistance;
};

class ElevatorStage {
public:
    void reset(const LevelGeometry& level, const ElevatorCourse& course);
    void advance(const LevelGeometry& fixed, double seconds);
    bool riderReachedLethalBoundary(std::size_t id) const;

    const LevelGeometry& geometry(const LevelGeometry& fixed) const { return live_ ? *live_ : fixed; }
    const ElevatorCourse& course() const { return course_; }
    const std::vector<ElevatorPlatform>& platforms() const { return platforms_; }
    const std::optional<StageKong>& kong() const { return kong_; }
    SpringHazards& springs() { return springs_; }
    const SpringHazards& springs() const { return springs_; }

private:
    ElevatorCourse course_;
    std::optional<LevelGeometry> live_;
    std::vector<ElevatorPlatform> platforms_;
    std::optional<StageKong> kong_;
    SpringHazards springs_;
    std::size_t fixedCount_ = 0;
    double time_ = 0.0;
};
