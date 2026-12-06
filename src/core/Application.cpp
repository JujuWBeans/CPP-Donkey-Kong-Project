#include "core/Application.hpp"

#include "gameplay/MovementLab.hpp"
#include "gameplay/PlayerSprite.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <utility>

namespace {
constexpr int logicalWidth = 224;
constexpr int logicalHeight = 256;
constexpr int windowScale = 3;
constexpr double secondsPerTick = 1.0 / 60.0;
constexpr char windowTitle[] = "Movement Lab | Arrows/WASD | Space Jump | R Reset | F3 Collision";

const char* stateName(PlayerState state) {
    switch (state) {
    case PlayerState::Idle: return "Idle";
    case PlayerState::Walking: return "Walking";
    case PlayerState::Jumping: return "Jumping";
    case PlayerState::Falling: return "Falling";
    case PlayerState::Climbing: return "Climbing";
    }
    return "";
}

class AllegroSystem {
public:
    AllegroSystem() {
        if (!al_init()) {
            throw std::runtime_error("Could not initialize Allegro.");
        }
    }

    ~AllegroSystem() { al_uninstall_system(); }

    AllegroSystem(const AllegroSystem&) = delete;
    AllegroSystem& operator=(const AllegroSystem&) = delete;
};
}  // namespace

void Application::run() {
    // Declared first so Allegro outlives the display, canvas, timer and event queue.
    const AllegroSystem allegro;

    if (!al_install_keyboard()) {
        throw std::runtime_error("Could not install the keyboard driver.");
    }
    if (!al_init_primitives_addon()) {
        throw std::runtime_error("Could not initialize Allegro primitives.");
    }

    al_set_new_display_flags(ALLEGRO_WINDOWED | ALLEGRO_RESIZABLE);
    const std::unique_ptr<ALLEGRO_DISPLAY, decltype(&al_destroy_display)> display(
        al_create_display(logicalWidth * windowScale, logicalHeight * windowScale),
        al_destroy_display);
    if (!display) {
        throw std::runtime_error("Could not create the display.");
    }
    al_set_window_title(display.get(), windowTitle);

    // With neither linear filter flag set, Allegro samples the canvas with nearest-neighbor.
    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP);
    const std::unique_ptr<ALLEGRO_BITMAP, decltype(&al_destroy_bitmap)> canvas(
        al_create_bitmap(logicalWidth, logicalHeight), al_destroy_bitmap);
    if (!canvas) {
        throw std::runtime_error("Could not create the logical canvas.");
    }

    const std::unique_ptr<ALLEGRO_TIMER, decltype(&al_destroy_timer)> timer(
        al_create_timer(secondsPerTick), al_destroy_timer);
    if (!timer) {
        throw std::runtime_error("Could not create the update timer.");
    }
    const std::unique_ptr<ALLEGRO_EVENT_QUEUE, decltype(&al_destroy_event_queue)> queue(
        al_create_event_queue(), al_destroy_event_queue);
    if (!queue) {
        throw std::runtime_error("Could not create the event queue.");
    }
    al_register_event_source(queue.get(), al_get_display_event_source(display.get()));
    al_register_event_source(queue.get(), al_get_keyboard_event_source());
    al_register_event_source(queue.get(), al_get_timer_event_source(timer.get()));

    player_.reset(movementLab());
    render(display.get(), canvas.get());
    al_start_timer(timer.get());

    bool redraw = false;
    while (state_ != State::Exiting) {
        ALLEGRO_EVENT event{};
        al_wait_for_event(queue.get(), &event);
        handleEvent(event, display.get());

        if (event.type == ALLEGRO_EVENT_TIMER) {
            update(secondsPerTick);
            redraw = true;
        } else if (event.type == ALLEGRO_EVENT_DISPLAY_RESIZE ||
                   event.type == ALLEGRO_EVENT_DISPLAY_EXPOSE) {
            redraw = true;
        }

        // Process pending updates before presenting another frame.
        if (state_ != State::Exiting && redraw && al_is_event_queue_empty(queue.get())) {
            render(display.get(), canvas.get());
            if (showCollision_) {
                refreshDebugTitle(display.get());
            }
            redraw = false;
        }
    }
    al_stop_timer(timer.get());
}

void Application::handleEvent(const ALLEGRO_EVENT& event, ALLEGRO_DISPLAY* display) {
    switch (event.type) {
    case ALLEGRO_EVENT_DISPLAY_CLOSE:
        state_ = State::Exiting;
        break;
    case ALLEGRO_EVENT_DISPLAY_RESIZE:
        al_acknowledge_resize(event.display.source);
        break;
    case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
        keys_.fill(false);
        jumpPending_ = false;
        break;
    case ALLEGRO_EVENT_KEY_DOWN: {
        const int key = event.keyboard.keycode;
        if (std::exchange(keys_[key], true)) {
            break;
        }
        if (key == ALLEGRO_KEY_ESCAPE) {
            state_ = State::Exiting;
        } else if (key == ALLEGRO_KEY_SPACE) {
            jumpPending_ = true;
        } else if (key == ALLEGRO_KEY_R) {
            player_.reset(movementLab());
            jumpPending_ = false;
        } else if (key == ALLEGRO_KEY_F3) {
            showCollision_ = !showCollision_;
            nextDebugTitleUpdate_ = 0.0;
            if (!showCollision_) {
                al_set_window_title(display, windowTitle);
            }
        }
        break;
    }
    case ALLEGRO_EVENT_KEY_UP:
        keys_[event.keyboard.keycode] = false;
        break;
    default:
        break;
    }
}

void Application::update(double seconds) {
    const bool left = keys_[ALLEGRO_KEY_LEFT] || keys_[ALLEGRO_KEY_A];
    const bool right = keys_[ALLEGRO_KEY_RIGHT] || keys_[ALLEGRO_KEY_D];
    const bool up = keys_[ALLEGRO_KEY_UP] || keys_[ALLEGRO_KEY_W];
    const bool down = keys_[ALLEGRO_KEY_DOWN] || keys_[ALLEGRO_KEY_S];
    const PlayerInput input{right - left, down - up, std::exchange(jumpPending_, false)};
    const auto& level = movementLab();
    player_.update(input, level, seconds);
    if (player_.hitbox().y >= level.playfield.y + level.playfield.height) {
        player_.reset(level);
    }
}

void Application::refreshDebugTitle(ALLEGRO_DISPLAY* display) {
    const double now = al_get_time();
    if (now < nextDebugTitleUpdate_) {
        return;
    }
    nextDebugTitleUpdate_ = now + 0.1;
    const auto feet = player_.feet();
    const auto velocity = player_.velocity();
    char title[160];
    std::snprintf(title, sizeof(title),
                  "Movement Lab | %s | Grounded %s | Feet %.1f, %.1f | Velocity %.1f, %.1f",
                  stateName(player_.state()), player_.grounded() ? "yes" : "no",
                  feet.x, feet.y, velocity.x, velocity.y);
    al_set_window_title(display, title);
}

void Application::render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const {
    al_set_target_bitmap(canvas);
    al_clear_to_color(al_map_rgb(20, 24, 38));

    drawMovementLab(movementLab());
    drawPlayer(player_);
    if (showCollision_) {
        drawCollisionDebug(movementLab(), player_);
    }

    al_set_target_backbuffer(display);
    al_clear_to_color(al_map_rgb(0, 0, 0));
    const int width = al_get_bitmap_width(al_get_backbuffer(display));
    const int height = al_get_bitmap_height(al_get_backbuffer(display));
    const float fit = std::min(float(width) / logicalWidth, float(height) / logicalHeight);
    const float scale = fit >= 1.0f ? std::floor(fit) : fit;
    const float scaledWidth = logicalWidth * scale;
    const float scaledHeight = logicalHeight * scale;
    al_draw_scaled_bitmap(canvas, 0, 0, logicalWidth, logicalHeight,
                          std::floor((width - scaledWidth) / 2.0f),
                          std::floor((height - scaledHeight) / 2.0f),
                          scaledWidth, scaledHeight, 0);
    al_flip_display();
}
