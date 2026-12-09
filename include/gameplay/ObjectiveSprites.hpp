#pragma once
#include "gameplay/StageObjectives.hpp"

void drawStageObjectives(const StageObjectives& objectives, bool showCollision);
void drawPaulineArt(RescuePose pose, Point feet, bool alternateHelp = false);
void drawCollectibleArt(CollectibleKind kind, Point center);
