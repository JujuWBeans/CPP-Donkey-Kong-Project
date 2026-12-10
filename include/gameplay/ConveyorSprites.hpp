#pragma once

#include "gameplay/ConveyorStage.hpp"

#include <allegro5/allegro.h>

void drawFixedLadders(const LevelGeometry& level, ALLEGRO_COLOR rail);
void drawRetractableLadders(const LevelGeometry& level);
void drawMixingYard(const LevelGeometry& level, const std::vector<Rect>& oilDrums);
void drawConveyors(const LevelGeometry& level, const ConveyorStage& conveyors, bool debug, bool mixingYard = false);
void drawCementTub(const CementTub& tub, bool debug);
void drawConveyorKong(const ConveyorKong& kong, std::optional<Point> sequenceFeet = std::nullopt);
