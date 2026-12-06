#pragma once

#include "gameplay/Player.hpp"

#include <allegro5/allegro.h>

#include <array>

class Application {
public:
    void run();

private:
    enum class State { MovementLab, Exiting };

    void handleEvent(const ALLEGRO_EVENT& event, ALLEGRO_DISPLAY* display);
    void update(double seconds);
    void render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const;
    void refreshDebugTitle(ALLEGRO_DISPLAY* display);

    State state_ = State::MovementLab;
    std::array<bool, ALLEGRO_KEY_MAX> keys_{};
    Player player_;
    bool jumpPending_ = false;
    bool showCollision_ = false;
    double nextDebugTitleUpdate_ = 0.0;
};
