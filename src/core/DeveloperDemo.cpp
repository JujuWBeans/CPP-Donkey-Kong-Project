#include "core/Application.hpp"

#include "gameplay/ConveyorLab.hpp"
#include "gameplay/ElevatorLab.hpp"
#include "gameplay/MovementLab.hpp"
#include "gameplay/RivetLab.hpp"
#include "ui/ArcadeUI.hpp"

#include <algorithm>
#include <array>

namespace {
constexpr int demoRows = 11;
constexpr int spawnRows = 11;
constexpr int sequenceRows = 6;
constexpr std::array boardTypes{BoardType::Barrels, BoardType::Conveyors, BoardType::Elevators, BoardType::Rivets};

bool upKey(int key) { return key == ALLEGRO_KEY_UP || key == ALLEGRO_KEY_W; }
bool downKey(int key) { return key == ALLEGRO_KEY_DOWN || key == ALLEGRO_KEY_S; }
bool acceptKey(int key) { return key == ALLEGRO_KEY_ENTER || key == ALLEGRO_KEY_SPACE; }
} // namespace

const LevelDefinition& Application::laboratory() const {
    static const auto labs = [] {
        std::array<LevelDefinition, 4> definitions;
        auto& movement = definitions[0];
        movement.name = "C++ Kong | Movement Lab";
        movement.geometry = movementLab();
        movement.barrels = movementLabBarrelCourse();
        movement.combat = movementLabCombatCourse();
        movement.markers = movementLabMarkers();
        movement.completion = movementLabDeparture();

        const auto& conveyor = conveyorLab();
        auto& belts = definitions[1];
        belts.name = "C++ Kong | Conveyor Lab";
        belts.geometry = conveyor.geometry;
        belts.barrels = conveyor.barrels;
        belts.combat = conveyor.combat;
        belts.markers = conveyor.markers;
        belts.conveyors = conveyor.conveyors;
        belts.music = Music::Conveyor;
        belts.completion = conveyor.departure;
        belts.board = BoardType::Conveyors;

        const auto& elevator = elevatorLab();
        auto& lifts = definitions[2];
        lifts.name = "C++ Kong | Elevator Lab";
        lifts.geometry = elevator.geometry;
        lifts.barrels = elevator.barrels;
        lifts.combat = elevator.combat;
        lifts.markers = elevator.markers;
        lifts.elevators = elevator.elevators;
        lifts.music = Music::Elevator;
        lifts.completion = elevator.departure;
        lifts.board = BoardType::Elevators;

        const auto& rivet = rivetLab();
        auto& bridge = definitions[3];
        bridge.name = "C++ Kong | Rivet Lab";
        bridge.geometry = rivet.geometry;
        bridge.barrels = rivet.barrels;
        bridge.combat = rivet.combat;
        bridge.markers = rivet.markers;
        bridge.rivets = rivet.course;
        bridge.music = Music::Rivets;
        bridge.defeat = rivet.defeat;
        bridge.board = BoardType::Rivets;
        return definitions;
    }();
    return labs[static_cast<std::size_t>(lab_)];
}

std::optional<std::size_t> Application::productionIndex(BoardType type) const {
    const auto found = std::find_if(levels_.begin(), levels_.end(),
        [type](const LevelDefinition& level) { return level.board == type; });
    if (found == levels_.end()) return std::nullopt;
    return static_cast<std::size_t>(found - levels_.begin());
}

void Application::leaveDemo() {
    demoMode_ = false;
    demoLevel_.reset();
    demoPanel_ = DemoPanel::None;
    demoSelection_ = 0;
    panelSelection_ = 0;
    spawnSurface_ = -1;
    spawnFacing_ = 1;
    demoSteps_ = 0;
    demoStatus_.clear();
    spritePreview_ = false;
    previewPaused_ = false;
    previewLeft_ = false;
    previewTime_ = 0;
    showCollision_ = false;
    hazardInput_ = {};
    keys_.fill(false);
}

void Application::chooseDemo(int row, AudioDirector& audio, ALLEGRO_DISPLAY* display) {
    demoSelection_ = row;
    if (row == demoRows - 1) {
        leaveDemo();
        menuSelection_ = 0;
        state_ = State::MainMenu;
        return;
    }
    if (row >= 0 && row < static_cast<int>(boardTypes.size())) {
        const auto index = productionIndex(boardTypes[row]);
        if (!index) {
            demoStatus_ = "PRODUCTION BOARD UNAVAILABLE";
            return;
        }
        demoLevel_ = index;
    } else if (row >= 4 && row <= 7) {
        demoLevel_.reset();
        lab_ = static_cast<Lab>(row - 4);
    }
    state_ = State::Playing;
    spritePreview_ = row == 8;
    demoPanel_ = row == 9 ? DemoPanel::Sequences : DemoPanel::None;
    panelSelection_ = 0;
    spawnSurface_ = -1;
    demoStatus_.clear();
    nextDebugTitleUpdate_ = 0;
    gameplay_.barrels().setEnabled(true);
    resetStage(audio);
    al_set_window_title(display, spritePreview_ ? "C++ Kong | Sprite Viewer" : stageTitle());
}

std::optional<Point> Application::demoAnchor() const {
    const auto& geometry = gameplay_.geometry(stageGeometry());
    if (spawnSurface_ < 0 || static_cast<std::size_t>(spawnSurface_) >= geometry.platforms.size()) return std::nullopt;
    const auto& surface = geometry.platforms[spawnSurface_];
    if (!surface.active || (surface.elevator && (!surface.elevator->active || surface.elevator->recycled))) {
        return std::nullopt;
    }
    const double x = (surface.left.x + surface.right.x) / 2;
    return Point{x, surface.heightAt(x)};
}

void Application::spawnForDemo(TestObject kind, std::optional<Point> anchor, AudioDirector& audio) {
    const auto& stage = currentLevel();
    const bool placedPickup = kind >= TestObject::Hammer;
    if (placedPickup && !anchor) anchor = stage.geometry.playerSpawn;
    events_.clear();
    const bool placed = gameplay_.barrels().enabled() &&
        gameplay_.placeTestObject(stage.geometry, stage.barrels, stage.combat, kind,
                                  anchor, spawnFacing_, hazardInput_.difficulty, events_);
    demoStatus_ = placed ? "OBJECT PLACED" : "NO VALID SPAWN HERE";
    if (!events_.empty()) {
        lastEvent_ = events_.back();
        audio.consume(++audioTick_, 0.0, AudioFrame::observe(gameplay_), events_);
    }
}

bool Application::handleDemoKey(int key, AudioDirector& audio, ALLEGRO_DISPLAY* display) {
    if (state_ == State::DemoSelect) {
        if (upKey(key)) demoSelection_ = (demoSelection_ + demoRows - 1) % demoRows;
        else if (downKey(key)) demoSelection_ = (demoSelection_ + 1) % demoRows;
        else if (acceptKey(key)) chooseDemo(demoSelection_, audio, display);
        else if (key == ALLEGRO_KEY_ESCAPE) chooseDemo(demoRows - 1, audio, display);
        return true;
    }
    if (key == ALLEGRO_KEY_F2) {
        spritePreview_ = false;
        demoPanel_ = DemoPanel::None;
        demoStatus_.clear();
        keys_.fill(false);
        state_ = State::DemoSelect;
        al_set_window_title(display, "C++ Kong | Developer Demo");
        return true;
    }
    if (key == ALLEGRO_KEY_F9 || (spritePreview_ && key == ALLEGRO_KEY_ESCAPE)) {
        spritePreview_ = !spritePreview_;
        demoPanel_ = DemoPanel::None;
        keys_.fill(false);
        jumpPending_ = false;
        al_set_window_title(display, spritePreview_ ? "C++ Kong | Sprite Viewer" : stageTitle());
        return true;
    }
    if (spritePreview_) {
        if (key == ALLEGRO_KEY_P) previewPaused_ = !previewPaused_;
        if (key == ALLEGRO_KEY_F3) showCollision_ = !showCollision_;
        if (key == ALLEGRO_KEY_F) previewLeft_ = !previewLeft_;
        if (key == ALLEGRO_KEY_RIGHT) previewTime_ += 1.0 / 60.0;
        if (key == ALLEGRO_KEY_LEFT) previewTime_ = std::max(0.0, previewTime_ - 1.0 / 60.0);
        return true;
    }
    if (key == ALLEGRO_KEY_F1 || key == ALLEGRO_KEY_F4 || key == ALLEGRO_KEY_V) {
        const auto panel = key == ALLEGRO_KEY_F1 ? DemoPanel::Help :
                           key == ALLEGRO_KEY_F4 ? DemoPanel::Spawn : DemoPanel::Sequences;
        demoPanel_ = demoPanel_ == panel ? DemoPanel::None : panel;
        panelSelection_ = 0;
        keys_.fill(false);
        jumpPending_ = false;
        return true;
    }
    if (key == ALLEGRO_KEY_ESCAPE) {
        if (demoPanel_ != DemoPanel::None) demoPanel_ = DemoPanel::None;
        else chooseDemo(demoRows - 1, audio, display);
        return true;
    }
    if (key == ALLEGRO_KEY_F6 || key == ALLEGRO_KEY_F7 || key == ALLEGRO_KEY_F8 || key == ALLEGRO_KEY_HOME) {
        const int row = key == ALLEGRO_KEY_HOME ? 0 : key - ALLEGRO_KEY_F6 + 1;
        chooseDemo(productionIndex(boardTypes[row]) ? row : row + 4, audio, display);
        return true;
    }
    if (demoPanel_ == DemoPanel::Sequences) {
        if (upKey(key)) panelSelection_ = (panelSelection_ + sequenceRows - 1) % sequenceRows;
        else if (downKey(key)) panelSelection_ = (panelSelection_ + 1) % sequenceRows;
        else if (acceptKey(key)) {
            const int sequence = panelSelection_;
            if (sequence >= 4) demoStatus_ = "PENDING PHASE 7D-C";
            else {
                if (sequence == 2 && currentLevel().completion.kind != CharacterSequenceKind::KongDeparture) {
                    chooseDemo(2, audio, display);
                } else if (sequence == 3 && !currentLevel().defeat) {
                    chooseDemo(3, audio, display);
                }
                demoPanel_ = DemoPanel::None;
                resetStage(audio);
                events_.clear();
                if (sequence == 0) gameplay_.killPlayer(DeathCause::Other, events_);
                else if (sequence == 1) gameplay_.startSequence({CharacterSequenceKind::FinalRescue, 1.2, 0}, stageBarrels());
                else if (sequence == 2) gameplay_.startSequence(stageCompletion(), stageBarrels());
                else if (currentLevel().defeat) gameplay_.startRivetDefeat(*currentLevel().defeat, true);
                if (!events_.empty()) audio.consume(++audioTick_, 0, AudioFrame::observe(gameplay_), events_);
            }
        }
        return true;
    }
    if (demoPanel_ == DemoPanel::Spawn || key == ALLEGRO_KEY_OPENBRACE || key == ALLEGRO_KEY_CLOSEBRACE ||
        key == ALLEGRO_KEY_G) {
        const int count = static_cast<int>(gameplay_.geometry(stageGeometry()).platforms.size());
        if (key == ALLEGRO_KEY_LEFT || key == ALLEGRO_KEY_OPENBRACE) {
            spawnSurface_ = spawnSurface_ == -1 ? count - 1 : spawnSurface_ - 1;
            demoStatus_.clear();
        } else if (key == ALLEGRO_KEY_RIGHT || key == ALLEGRO_KEY_CLOSEBRACE) {
            spawnSurface_ = spawnSurface_ + 1 == count ? -1 : spawnSurface_ + 1;
            demoStatus_.clear();
        } else if (key == ALLEGRO_KEY_G) {
            const Point anchor = demoAnchor().value_or(stageGeometry().playerSpawn);
            const bool moved = (spawnSurface_ == -1 || demoAnchor()) &&
                gameplay_.movePlayerForTest(stageGeometry(), anchor);
            demoStatus_ = moved ? "MARIO MOVED" : "NO LIVE SUPPORT";
            if (moved) { labRespawnDelay_ = 0; jumpPending_ = false; keys_.fill(false); }
        } else if (key == ALLEGRO_KEY_D) {
            spawnFacing_ = -spawnFacing_;
            demoStatus_.clear();
        }
        else if (upKey(key)) panelSelection_ = (panelSelection_ + spawnRows - 1) % spawnRows;
        else if (downKey(key)) panelSelection_ = (panelSelection_ + 1) % spawnRows;
        else if (acceptKey(key)) {
            if (spawnSurface_ >= 0 && !demoAnchor()) demoStatus_ = "NO LIVE SUPPORT";
            else spawnForDemo(static_cast<TestObject>(panelSelection_), demoAnchor(), audio);
        }
        return true;
    }
    if (demoPanel_ != DemoPanel::None) return true;
    if (key == ALLEGRO_KEY_F3) {
        showCollision_ = !showCollision_;
        nextDebugTitleUpdate_ = 0;
        if (!showCollision_) al_set_window_title(display, stageTitle());
    } else if (key == ALLEGRO_KEY_F5) {
        if (labPaused_) ++demoSteps_;
    } else if (key == ALLEGRO_KEY_SPACE && labPaused_) {
        jumpPending_ = true;
    } else if (key == ALLEGRO_KEY_B) {
        const auto& stage = currentLevel();
        gameplay_.barrels().setEnabled(!gameplay_.barrels().enabled());
        gameplay_.clearTestHazards();
        gameplay_.combat().reset(stage.combat, stage.barrels, stage.rivets.firefoxes);
        demoStatus_ = gameplay_.barrels().enabled() ? "COMBAT ON" : "MOVEMENT ONLY";
    } else if (key >= ALLEGRO_KEY_1 && key <= ALLEGRO_KEY_5) {
        hazardInput_.difficulty = key - ALLEGRO_KEY_1 + 1;
    } else if (key == ALLEGRO_KEY_T || key == ALLEGRO_KEY_DELETE) {
        hazardInput_.automaticSpawn = key == ALLEGRO_KEY_T && !hazardInput_.automaticSpawn;
        hazardInput_.automaticStageSpawns = hazardInput_.automaticSpawn;
        if (key == ALLEGRO_KEY_DELETE) gameplay_.clearTestHazards();
        demoStatus_ = hazardInput_.automaticSpawn ? "AUTO SPAWN ON" : "AUTO SPAWN OFF";
    } else if (key == ALLEGRO_KEY_O) {
        if (gameplay_.combat().oilDrums().empty()) demoStatus_ = "NO OIL DRUM ON THIS BOARD";
        else gameplay_.combat().setOilLit(!gameplay_.combat().oilDrums().front().lit());
    } else if (key == ALLEGRO_KEY_F || key == ALLEGRO_KEY_Z || key == ALLEGRO_KEY_X || key == ALLEGRO_KEY_C) {
        const auto kind = key == ALLEGRO_KEY_F ? TestObject::Fireball :
                          key == ALLEGRO_KEY_Z ? TestObject::WoodBarrel :
                          key == ALLEGRO_KEY_X ? TestObject::WildBarrel : TestObject::BlueBarrel;
        spawnForDemo(kind, std::nullopt, audio);
    } else return false;
    return true;
}

void Application::drawDemo() const {
    if (state_ == State::DemoSelect) {
        ui::drawDeveloperPanel("DEMO SELECT", {"GIRDER CLIMB",
            productionIndex(BoardType::Conveyors) ? "PRODUCTION CONVEYOR" : "CONVEYOR UNAVAILABLE",
            "HOIST YARD", "BOLTWORKS", "MOVEMENT LAB", "CONVEYOR LAB", "ELEVATOR LAB", "RIVET LAB",
            "SPRITE VIEWER", "SEQUENCE VIEWER", "MAIN MENU"}, demoSelection_,
            demoStatus_.empty() ? "UP/DOWN  ENTER OR CLICK" : demoStatus_);
        return;
    }
    const auto& stage = currentLevel();
    const auto& arena = gameplay_.combat();
    const auto state = std::string("D") + std::to_string(hazardInput_.difficulty) +
        (hazardInput_.automaticSpawn ? " AUTO ON" : " AUTO OFF") +
        (gameplay_.barrels().enabled() ? " COMBAT ON" : " MOVE ONLY");
    if (demoPanel_ == DemoPanel::Help) {
        const auto labelStart = stage.name.find(" | ");
        ui::drawDeveloperPanel("DEMO CONTROLS", {std::string(demoLevel_ ? "PROD " : "LAB ") +
            (labelStart == std::string::npos ? stage.name : stage.name.substr(labelStart + 3)),
            state + (labPaused_ ? " P" : ""), "F2 BOARDS  HOME GIRDERS", "F3 GUIDES  F4 SPAWN",
            "P PAUSE  F5 TICK  R RESET", "F6 CONVEYOR F7 LIFTS F8 RIVETS", "F9 SPRITES V SEQUENCES",
            "1-5 DIFFICULTY  T AUTO  B MOVE", "Z/X/C BARRELS  F FIRE  O OIL", "DEL CLEAR  G MOVE TO DECK",
            "BARREL " + std::to_string(gameplay_.barrels().occupiedSlots()) + "/10  FLAME " +
                std::to_string(arena.fireballs().size()),
            "TUBS " + std::to_string(gameplay_.conveyors().tubs().size()) + " SPRINGS " +
                std::to_string(gameplay_.elevators().springs().springs().size())}, -1, "UNLIMITED RETRIES  F1 CLOSE");
    } else if (demoPanel_ == DemoPanel::Spawn) {
        const auto deck = spawnSurface_ < 0 ? "AUTHORED" : "DECK " + std::to_string(spawnSurface_) +
            (demoAnchor() ? "" : " OUT");
        ui::drawDeveloperPanel("SPAWN", {"WOODEN BARREL", "BLUE BARREL", "WILD BARREL", "FIREBALL",
            "FIREFOX", "CEMENT TUB", "BOUNCING SPRING", "HAMMER", "PURSE", "HAT", "PARASOL",
            "LEFT/RIGHT DECK  D FACE"},
            panelSelection_, demoStatus_.empty() ? deck + (spawnFacing_ > 0 ? " RIGHT" : " LEFT") : demoStatus_);
    } else if (demoPanel_ == DemoPanel::Sequences) {
        ui::drawDeveloperPanel("SEQUENCES", {"MARIO DEATH", "ORDINARY RESCUE", "KONG DEPARTURE",
            "RIVET FALL AND REUNION", "OPENING PENDING", "HEIGHT INTRO PENDING"}, panelSelection_,
            demoStatus_.empty() ? "ENTER PREVIEW  V CLOSE" : demoStatus_);
    } else {
        ui::drawDeveloperBadge(demoLevel_ ? "PRODUCTION DEMO" : "LABORATORY DEMO",
                               demoStatus_.empty() ? "F1 CONTROLS  F2 BOARDS" : demoStatus_);
    }
}
