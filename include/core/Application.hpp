#pragma once

#include "gameplay/StageGameplay.hpp"
#include "ui/GameSession.hpp"

#include <allegro5/allegro.h>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

class AudioDirector;
class AudioManager;

class Application {
public:
    void run();

private:
    enum class State { MainMenu, AudioOptions, MovementLab, GameOver, Exiting };
    enum class Lab { Movement, Conveyor, Elevator, Rivet };

    void handleEvent(const ALLEGRO_EVENT& event, ALLEGRO_DISPLAY* display,
                     AudioDirector& director, AudioManager& audio);
    void update(double seconds, AudioDirector& audio);
    void startNewGame(AudioDirector& audio, ALLEGRO_DISPLAY* display);
    void activateMenu(AudioDirector& audio, ALLEGRO_DISPLAY* display);
    void refreshAudioSettings(const AudioManager& audio);
    void resetLab(AudioDirector& audio);
    void render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const;
    void renderWorld() const;
    void refreshDebugTitle(ALLEGRO_DISPLAY* display);
    const char* labTitle() const;
    const LevelGeometry& labGeometry() const;
    const BarrelCourse& labBarrels() const;
    const CharacterCue& labDeparture() const;

    State state_ = State::MainMenu;
    ui::GameSession session_;
    int menuSelection_ = 0;
    int audioSelection_ = 0;
    std::array<float, 3> audioVolumes_{};
    std::array<bool, 3> audioMuted_{};
    std::array<bool, ALLEGRO_KEY_MAX> keys_{};
    StageGameplay gameplay_;
    std::vector<GameplayEvent> events_;
    std::optional<GameplayEvent> lastEvent_;
    std::optional<BarrelRelease> manualRelease_;
    HazardInput hazardInput_;
    bool fireballPending_ = false;
    bool resetPending_ = false;
    bool labPaused_ = false;
    bool rescuePreviewPending_ = false;
    bool jumpPending_ = false;
    bool showCollision_ = false;
    bool spritePreview_ = false;
    bool previewPaused_ = false;
    bool focused_ = true;
    double previewTime_ = 0.0;
    bool conveyorLabActive_ = false;
    Lab lab_ = Lab::Movement;
    std::uint32_t elevatorAttempts_ = 0;
    double nextDebugTitleUpdate_ = 0.0;
    double labRespawnDelay_ = 0.0;
    std::uint64_t audioTick_ = 0;
};
