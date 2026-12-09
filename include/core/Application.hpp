#pragma once

#include "gameplay/StageGameplay.hpp"

#include <allegro5/allegro.h>

#include <array>
#include <optional>
#include <vector>

class Application {
public:
    void run();

private:
    enum class State { MovementLab, Exiting };

    void handleEvent(const ALLEGRO_EVENT& event, ALLEGRO_DISPLAY* display);
    void update(double seconds);
    void resetLab();
    void render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const;
    void refreshDebugTitle(ALLEGRO_DISPLAY* display);

    State state_ = State::MovementLab;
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
    bool conveyorLabActive_ = false;
    double nextDebugTitleUpdate_ = 0.0;
    double labRespawnDelay_ = 0.0;
};
