#include "gameplay/MovementLab.hpp"

#include "gameplay/BarrelHazards.hpp"
#include "gameplay/StageCombat.hpp"
#include "gameplay/StageObjectives.hpp"

const LevelGeometry& movementLab() {
    constexpr PlatformSurface lowerSlope{{65, 177}, {119, 157}};
    constexpr PlatformSurface upperSlope{{75, 111}, {134, 128}};
    constexpr PlatformSurface rightUpperSlope{{134, 128}, {169, 111}};
    constexpr PlatformSurface rightLowerSlope{{149, 157}, {192, 173}};
    static const LevelGeometry lab{
        {0, 0, 224, 256},
        movementLabMarkers().playerStarts.front(),
        {
            {{12, 224}, {212, 224}},
            {{18, 177}, {65, 177}}, lowerSlope, {{119, 157}, {149, 157}},
            rightLowerSlope, {{192, 173}, {206, 173}},
            {{24, 111}, {75, 111}}, upperSlope,
            rightUpperSlope, {{169, 111}, {193, 111}}
        },
        {{44, 10, 177, 224}, {105, 10, upperSlope.heightAt(105), lowerSlope.heightAt(105)},
         {160, 10, rightUpperSlope.heightAt(160), rightLowerSlope.heightAt(160), false, false, true}}
    };
    return lab;
}

const BarrelCourse& movementLabBarrelCourse() {
    static const BarrelCourse course{
        {{{47, 111}, {68, 111}, 1, 0}},
        {{0, 1, 2}, {1, -1, -1, -1, -1, -1, 1, 1, 1, 1}},
        {{65, 208, 13, 16}}
    };
    return course;
}

const CombatCourse& movementLabCombatCourse() {
    static const CombatCourse course{{{{85, 224}, 1}}, {0, 1}, {{122, 215}, {76, 161}}, {0}};
    return course;
}

const StageMarkers& movementLabMarkers() {
    static const StageMarkers markers{
        {{30, 224}}, {{68, 111}},
        {{CollectibleKind::Purse, {105, 216}}, {CollectibleKind::Parasol, {151, 216}},
         {CollectibleKind::Hat, {184, 216}}},
        {},
        {{{58, 110, 8, 3}, 6, std::nullopt}}
    };
    return markers;
}

const CharacterCue& movementLabDeparture() {
    static const CharacterCue cue{CharacterSequenceKind::KongDeparture, 1.5, 0,
                                  SequenceTravel{0, {51, 70}, {10, 0}}};
    return cue;
}
