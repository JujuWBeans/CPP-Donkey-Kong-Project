#pragma once

#include <allegro5/allegro.h>

#include <array>

class Application {
public:
    void run();

private:
    enum class State { Diagnostics, Exiting };

    void handleEvent(const ALLEGRO_EVENT& event);
    void update(double seconds);
    void render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const;

    State state_ = State::Diagnostics;
    std::array<bool, ALLEGRO_KEY_MAX> keys_{};
    double markerX_ = 108.0;
    double markerY_ = 124.0;
};
