#pragma once

#include "gameplay/ConveyorStage.hpp"

void drawRetractableLadders(const LevelGeometry& level);
void drawConveyors(const LevelGeometry& level, const ConveyorStage& conveyors, bool debug);
void drawCementTub(const CementTub& tub, bool debug);
void drawConveyorKong(const ConveyorKong& kong, std::optional<Point> sequenceFeet = std::nullopt);
