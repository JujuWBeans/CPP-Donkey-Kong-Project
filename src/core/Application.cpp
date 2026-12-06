#include "core/Application.hpp"

#include "gameplay/CombatSprites.hpp"
#include "gameplay/HazardSprites.hpp"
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
constexpr char windowTitle[] = "Hazard Lab | Arrows/WASD | Space Jump | B Hazards | R Reset | F3 Diagnostics";

const char* stateName(PlayerState state) {
    switch (state) {
    case PlayerState::Idle: return "Idle";
    case PlayerState::Walking: return "Walking";
    case PlayerState::Jumping: return "Jumping";
    case PlayerState::Falling: return "Falling";
    case PlayerState::Climbing: return "Climbing";
    case PlayerState::Dying: return "Dying";
    case PlayerState::Dead: return "Dead";
    }
    return "";
}

const char* poseName(ThrowerPose pose) {
    switch (pose) {
    case ThrowerPose::Idle: return "Idle";
    case ThrowerPose::IdleVariation: return "Idle variation";
    case ThrowerPose::Preparing: return "Preparing";
    case ThrowerPose::Holding: return "Holding";
    case ThrowerPose::Releasing: return "Releasing";
    case ThrowerPose::Recovering: return "Recovering";
    }
    return "";
}

const char* eventName(GameplayEventType event) {
    switch (event) {
    case GameplayEventType::BarrelSpawned: return "Spawn";
    case GameplayEventType::PlayerHitByBarrel: return "Hit";
    case GameplayEventType::PlayerJumpedOverBarrel: return "Clear";
    case GameplayEventType::PlayerReset: return "Reset";
    case GameplayEventType::BlueBarrelReachedOil: return "Blue reached oil";
    case GameplayEventType::OilDrumIgnited: return "Oil ignited";
    case GameplayEventType::FireballSpawned: return "Fireball spawned";
    case GameplayEventType::HammerCollected: return "Hammer collected";
    case GameplayEventType::HammerExpired: return "Hammer expired";
    case GameplayEventType::HazardDestroyedByHammer: return "Hammer strike";
    case GameplayEventType::PlayerJumpedOverFireball: return "Fireball cleared";
    case GameplayEventType::PlayerDeathStarted: return "Death started";
    case GameplayEventType::PlayerDeathAnimationCompleted: return "Death complete";
    }
    return "";
}

const char* deathName(DeathCause cause) {
    switch (cause) {
    case DeathCause::None: return "-";
    case DeathCause::Barrel: return "barrel";
    case DeathCause::Fireball: return "fireball";
    case DeathCause::Fall: return "fall";
    case DeathCause::OutOfBounds: return "out of bounds";
    case DeathCause::Other: return "other";
    }
    return "";
}

const char* fireballStateName(FireballState state) {
    switch (state) {
    case FireballState::Emerging: return "emerging";
    case FireballState::Walking: return "walking";
    case FireballState::Turning: return "turning";
    case FireballState::ClimbingUp: return "climbing up";
    case FireballState::ClimbingDown: return "climbing down";
    }
    return "";
}

const char* fireballDecisionName(FireballDecision decision) {
    switch (decision) {
    case FireballDecision::Spawned: return "spawn";
    case FireballDecision::EdgeTurn: return "edge";
    case FireballDecision::PursuitTurn: return "pursuit";
    case FireballDecision::KeptCourse: return "continued";
    case FireballDecision::LadderTaken: return "ladder taken";
    case FireballDecision::LadderPassed: return "ladder passed";
    }
    return "";
}

const char* barrelStateName(BarrelState state) {
    switch (state) {
    case BarrelState::Rolling: return "roll";
    case BarrelState::Falling: return "fall";
    case BarrelState::Landing: return "land";
    case BarrelState::DescendingLadder: return "ladder";
    case BarrelState::Thrown: return "throw";
    case BarrelState::Inactive: return "out";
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

    resetLab();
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
        manualRelease_.reset();
        fireballPending_ = false;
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
            resetPending_ = true;
            jumpPending_ = false;
        } else if (key == ALLEGRO_KEY_B) {
            hazards_.setEnabled(!hazards_.enabled());
            combat_.reset(movementLabCombatCourse(), movementLabBarrelCourse());
            manualRelease_.reset();
            fireballPending_ = false;
            lastEvent_.reset();
        } else if (key >= ALLEGRO_KEY_1 && key <= ALLEGRO_KEY_5) {
            hazardInput_.difficulty = key - ALLEGRO_KEY_1 + 1;
        } else if (key == ALLEGRO_KEY_T) {
            hazardInput_.automaticSpawn = !hazardInput_.automaticSpawn;
        } else if (key == ALLEGRO_KEY_O) {
            if (!combat_.oilDrums().empty()) {
                combat_.setOilLit(!combat_.oilDrums().front().lit());
            }
        } else if (key == ALLEGRO_KEY_F) {
            fireballPending_ = true;
        } else if (key == ALLEGRO_KEY_Z) {
            manualRelease_ = BarrelRelease{};
        } else if (key == ALLEGRO_KEY_X) {
            manualRelease_ = BarrelRelease{BarrelColor::Wood, BarrelTrajectory::Downward};
        } else if (key == ALLEGRO_KEY_C) {
            manualRelease_ = BarrelRelease{BarrelColor::Blue, BarrelTrajectory::Downward};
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
    events_.clear();
    if (std::exchange(resetPending_, false)) {
        resetLab();
        return;
    }
    if (labRespawnDelay_ > 0.0) {
        labRespawnDelay_ -= seconds;
        if (labRespawnDelay_ <= 0.0) {
            resetLab();
        }
        return;
    }
    const bool left = keys_[ALLEGRO_KEY_LEFT] || keys_[ALLEGRO_KEY_A];
    const bool right = keys_[ALLEGRO_KEY_RIGHT] || keys_[ALLEGRO_KEY_D];
    const bool up = keys_[ALLEGRO_KEY_UP] || keys_[ALLEGRO_KEY_W];
    const bool down = keys_[ALLEGRO_KEY_DOWN] || keys_[ALLEGRO_KEY_S];
    const PlayerInput input{right - left, down - up, std::exchange(jumpPending_, false)};
    hazardInput_.horizontal = input.horizontal;
    const auto& level = movementLab();
    const auto& course = movementLabBarrelCourse();
    combat_.update(player_, hazards_, level, course, input, hazardInput_, seconds, events_, hazards_.enabled());
    if (!hazards_.enabled() && player_.hitbox().y >= level.playfield.y + level.playfield.height) {
        resetLab();
        return;
    }
    const auto release = std::exchange(manualRelease_, std::nullopt);
    const bool spawnFireball = std::exchange(fireballPending_, false);
    if (hazards_.enabled() && player_.deathCause() == DeathCause::None) {
        if (release) {
            hazards_.spawn(level, course, *release, events_);
        }
        if (spawnFireball) {
            combat_.spawnFireball(level, events_);
        }
    }
    for (const auto& event : events_) {
        if (event.type != GameplayEventType::BarrelSpawned ||
            !lastEvent_ || lastEvent_->type == GameplayEventType::PlayerReset ||
            lastEvent_->type == GameplayEventType::BarrelSpawned) {
            lastEvent_ = event;
        }
        if (event.type == GameplayEventType::PlayerDeathAnimationCompleted) {
            labRespawnDelay_ = 0.20;
        }
    }
}

void Application::resetLab() {
    player_.reset(movementLab());
    hazards_.reset(movementLabBarrelCourse());
    combat_.reset(movementLabCombatCourse(), movementLabBarrelCourse());
    labRespawnDelay_ = 0.0;
    manualRelease_.reset();
    fireballPending_ = false;
    jumpPending_ = false;
    lastEvent_ = GameplayEvent{GameplayEventType::PlayerReset};
    events_.push_back(*lastEvent_);
}

void Application::refreshDebugTitle(ALLEGRO_DISPLAY* display) {
    const double now = al_get_time();
    if (now < nextDebugTitleUpdate_) {
        return;
    }
    nextDebugTitleUpdate_ = now + 0.1;
    const auto feet = player_.feet();
    const auto velocity = player_.velocity();
    char eventLabel[48] = "No event";
    if (lastEvent_) {
        std::snprintf(eventLabel, sizeof(eventLabel), "%s %zu",
                      eventName(lastEvent_->type),
                      lastEvent_->barrelId ? lastEvent_->barrelId : lastEvent_->entityId);
    }
    char decisionLabel[124] = "No ladder decision";
    if (const auto& trace = hazards_.lastDecision()) {
        const auto& d = trace->decision;
        std::snprintf(decisionLabel, sizeof(decisionLabel),
                      "#%zu L%zu %s: %s dx%+.0f dy%+.0f in%+d d%d rng%d",
                      trace->barrelId, d.ladderIndex, d.descends() ? "DOWN" : "PASS",
                      ladderReasonName(d.reason), d.playerOffsetX, d.playerOffsetY,
                      d.horizontal, d.difficulty, d.randomByte);
    }
    char barrelLabel[48] = "No active barrel";
    if (!hazards_.barrels().empty()) {
        const auto& barrel = hazards_.barrels().front();
        std::snprintf(barrelLabel, sizeof(barrelLabel), "#%zu %s %s %s", barrel.id(),
                      barrel.color() == BarrelColor::Blue ? "blue" : "wood",
                      barrel.trajectory() == BarrelTrajectory::Downward ? "drop" : "regular",
                      barrelStateName(barrel.state()));
    }
    char fireballLabel[72] = "-";
    if (!combat_.fireballs().empty()) {
        const auto& f = combat_.fireballs().front();
        std::snprintf(fireballLabel, sizeof(fireballLabel), "#%zu %s %c %s", f.id(),
                      fireballStateName(f.state()), f.direction() < 0 ? 'L' : 'R',
                      fireballDecisionName(f.lastDecision()));
    }
    const auto oil = combat_.oilDrums().empty() ? OilState::Unlit : combat_.oilDrums().front().state();
    const auto& emitters = hazards_.emitters();
    const char* oilLabel = oil == OilState::Burning ? "on" : oil == OilState::Igniting ? "igniting" : "off";
    const auto& hammer = combat_.hammer();
    char title[620];
    std::snprintf(title, sizeof(title),
                  "D%d oil %s | Fireballs %zu +%zu %s | Hammer %s %.1fs | %s | Fall %.1f death %s"
                  " | auto %s seed %lu | %s | %s"
                  " | %s Grounded %s Feet %.1f, %.1f Velocity %.1f, %.1f | %s %.1fs | Barrels %zu",
                  hazardInput_.difficulty, oilLabel, combat_.fireballs().size(), combat_.pendingFireballs(),
                  fireballLabel, !hammer.active() ? "off" :
                      hammer.pose() == HammerPose::Raised ? "raised" : "forward", hammer.remaining(),
                  eventLabel, player_.fallDistance(), deathName(player_.deathCause()),
                  hazardInput_.automaticSpawn ? "on" : "off", static_cast<unsigned long>(hazards_.seed()),
                  decisionLabel, barrelLabel,
                  stateName(player_.state()), player_.grounded() ? "yes" : "no",
                  feet.x, feet.y, velocity.x, velocity.y,
                  hazards_.enabled() && !emitters.empty() ? poseName(emitters.front().thrower.pose()) : "No active thrower",
                  hazards_.enabled() && !emitters.empty() ? emitters.front().thrower.timeRemaining() : 0.0,
                  hazards_.barrels().size());
    al_set_window_title(display, title);
}

void Application::render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const {
    al_set_target_bitmap(canvas);
    al_clear_to_color(al_map_rgb(20, 24, 38));

    drawMovementLab(movementLab());
    const auto& course = movementLabBarrelCourse();
    for (std::size_t i = 0; i < course.oilDrums.size(); ++i) {
        drawOilDrum(course.oilDrums[i], combat_.oilDrums()[i]);
    }
    for (std::size_t i = 0; i < course.throwers.size(); ++i) {
        drawThrower(course.throwers[i], hazards_.emitters()[i].thrower.pose(),
                    hazards_.nextRelease(course, hazardInput_.difficulty, combat_.allowsBlueRelease(), i).color);
    }
    for (const auto& barrel : hazards_.barrels()) {
        drawBarrel(barrel);
        if (showCollision_) {
            drawBarrelDebug(barrel);
        }
    }
    drawPlayer(player_);
    if (hazards_.enabled()) {
        drawStageCombat(combat_, player_, showCollision_);
    }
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
