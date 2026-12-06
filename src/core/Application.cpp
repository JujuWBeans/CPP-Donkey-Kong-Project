#include "core/Application.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace {
constexpr int logicalWidth = 224;
constexpr int logicalHeight = 256;
constexpr int windowScale = 3;
constexpr double secondsPerTick = 1.0 / 60.0;
constexpr double markerSpeed = 72.0;
constexpr int markerSize = 8;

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
    al_set_window_title(display.get(), "Arcade Foundation | Arrow keys move | Esc exits");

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

    render(display.get(), canvas.get());
    al_start_timer(timer.get());

    bool redraw = false;
    while (state_ != State::Exiting) {
        ALLEGRO_EVENT event{};
        al_wait_for_event(queue.get(), &event);
        handleEvent(event);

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
            redraw = false;
        }
    }
    al_stop_timer(timer.get());
}

void Application::handleEvent(const ALLEGRO_EVENT& event) {
    switch (event.type) {
    case ALLEGRO_EVENT_DISPLAY_CLOSE:
        state_ = State::Exiting;
        break;
    case ALLEGRO_EVENT_DISPLAY_RESIZE:
        al_acknowledge_resize(event.display.source);
        break;
    case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
        keys_.fill(false);
        break;
    case ALLEGRO_EVENT_KEY_DOWN:
        keys_[event.keyboard.keycode] = true;
        if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
            state_ = State::Exiting;
        }
        break;
    case ALLEGRO_EVENT_KEY_UP:
        keys_[event.keyboard.keycode] = false;
        break;
    default:
        break;
    }
}

void Application::update(double seconds) {
    const int horizontal = keys_[ALLEGRO_KEY_RIGHT] - keys_[ALLEGRO_KEY_LEFT];
    const int vertical = keys_[ALLEGRO_KEY_DOWN] - keys_[ALLEGRO_KEY_UP];
    markerX_ = std::clamp(markerX_ + horizontal * markerSpeed * seconds,
                          0.0, double(logicalWidth - markerSize));
    markerY_ = std::clamp(markerY_ + vertical * markerSpeed * seconds,
                          0.0, double(logicalHeight - markerSize));
}

void Application::render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const {
    al_set_target_bitmap(canvas);
    al_clear_to_color(al_map_rgb(20, 24, 38));

    // Single-pixel stripes make filtering easy to spot at integer scales.
    const auto mint = al_map_rgb(96, 224, 182);
    for (int x = 16; x < 80; x += 2) {
        al_draw_filled_rectangle(x, 20, x + 1, 44, mint);
    }
    al_draw_filled_rectangle(16, 48, 80, 52, mint);
    al_draw_filled_rectangle(88, 20, 112, 44, al_map_rgb(97, 143, 255));
    al_draw_filled_rectangle(120, 20, 144, 44, al_map_rgb(245, 132, 149));
    al_draw_filled_rectangle(152, 20, 176, 44, al_map_rgb(251, 197, 85));
    const auto x = static_cast<float>(std::round(markerX_));
    const auto y = static_cast<float>(std::round(markerY_));
    al_draw_filled_rectangle(x, y, x + markerSize, y + markerSize, al_map_rgb(255, 255, 255));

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
