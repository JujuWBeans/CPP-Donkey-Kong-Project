#include "core/Application.hpp"

#include "audio/AudioManager.hpp"
#include "gameplay/CombatSprites.hpp"
#include "gameplay/ConveyorLab.hpp"
#include "gameplay/ConveyorSprites.hpp"
#include "gameplay/ElevatorLab.hpp"
#include "gameplay/ElevatorSprites.hpp"
#include "gameplay/HazardSprites.hpp"
#include "gameplay/MovementLab.hpp"
#include "gameplay/ObjectiveSprites.hpp"
#include "gameplay/PlayerSprite.hpp"
#include "gameplay/RivetLab.hpp"
#include "gameplay/SpritePreview.hpp"
#include "gameplay/SurfaceCollision.hpp"
#include "ui/ArcadeUI.hpp"

#include <allegro5/allegro_primitives.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
constexpr int logicalWidth = 224;
constexpr int logicalHeight = 256;
constexpr int windowScale = 3;
constexpr double secondsPerTick = 1.0 / 60.0;
constexpr std::int64_t maxQueuedTicks = 8;
constexpr char windowTitle[] = "Gameplay Lab | Arrows/WASD | Space | P Pause | R Reset | F3 Debug | F6 Conveyor | F7 Elevator | F8 Rivet | F9 Sprites";
constexpr char conveyorTitle[] = "Conveyor Lab | Arrows/WASD | Space Jump | P Pause | R Reset | F3 Debug | F6 Toggle | F7 Elevator";
constexpr char elevatorTitle[] = "Elevator Lab | Arrows/WASD | Space Jump | P Pause | R Reset | F3 Debug | F6 Conveyor | F7 Toggle";
constexpr char rivetTitle[] = "Rivet Lab | Arrows/WASD | Space | P Pause | R Reset | F3 Debug | F8 Toggle";
constexpr char previewTitle[] = "Sprite preview | P Pause | Left/Right Step | F3 Guides | F9 Return";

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
    case GameplayEventType::ItemCollected: return "Item collected";
    case GameplayEventType::StageGoalReached: return "Goal reached";
    case GameplayEventType::CharacterSequenceCompleted: return "Sequence complete";
    case GameplayEventType::CementTubSpawned: return "Tub spawned";
    case GameplayEventType::CementTubConsumed: return "Tub fed to oil";
    case GameplayEventType::PlayerJumpedOverCementTub: return "Tub cleared";
    case GameplayEventType::SpringSpawned: return "Spring spawned";
    case GameplayEventType::SpringBounced: return "Spring bounced";
    case GameplayEventType::SpringRemoved: return "Spring removed";
    case GameplayEventType::PlayerJumpedOverSpring: return "Spring cleared";
    case GameplayEventType::RivetRemoved: return "Rivet removed";
    case GameplayEventType::RequiredRivetsCleared: return "Required rivets cleared";
    case GameplayEventType::FirefoxSpawned: return "Firefox spawned";
    case GameplayEventType::PlayerJumpedOverFirefox: return "Firefox cleared";
    case GameplayEventType::PlayerJumpedNearKong: return "Jumped near Kong";
    case GameplayEventType::BarrelConsumedByOil: return "Barrel fed to oil";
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
    case DeathCause::CementTub: return "cement tub";
    case DeathCause::OilFlame: return "oil flame";
    case DeathCause::Spring: return "spring";
    case DeathCause::LethalRegion: return "lethal region";
    case DeathCause::ElevatorBoundary: return "lift endpoint";
    case DeathCause::Firefox: return "firefox";
    case DeathCause::Kong: return "Kong";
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
    case FireballState::Falling: return "falling";
    case FireballState::Retired: return "retired";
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

Application::Application(std::vector<LevelDefinition> levels) : levels_(std::move(levels)) {
    if (levels_.empty()) throw std::invalid_argument("New Game needs at least one level.");
}

void Application::run(bool selectDemo) {
    menuSelection_ = selectDemo ? 1 : 0;
    // Declared first so Allegro outlives the display, canvas, timer and event queue.
    const AllegroSystem allegro;

    if (!al_install_keyboard()) {
        throw std::runtime_error("Could not install the keyboard driver.");
    }
    if (!al_init_primitives_addon()) {
        throw std::runtime_error("Could not initialize Allegro primitives.");
    }

    const bool mouseInstalled = al_install_mouse();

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
    if (mouseInstalled) al_register_event_source(queue.get(), al_get_mouse_event_source());
    al_register_event_source(queue.get(), al_get_timer_event_source(timer.get()));

    AudioManager audio;
    AudioDirector director(audio);
    resetStage(director);
    refreshAudioSettings(audio);
    render(display.get(), canvas.get());
    al_start_timer(timer.get());

    bool redraw = false;
    while (state_ != State::Exiting) {
        ALLEGRO_EVENT event{};
        al_wait_for_event(queue.get(), &event);
        handleEvent(event, display.get(), director, audio);
        refreshAudioSettings(audio);
        director.setPaused(state_ != State::Playing || labPaused_ || !focused_ || spritePreview_);

        if (event.type == ALLEGRO_EVENT_TIMER) {
            // An OS stall can queue old ticks. Keep recent fixed steps and process input in order.
            if (event.timer.count > al_get_timer_count(timer.get()) - maxQueuedTicks) {
                update(secondsPerTick, director);
                director.setPaused(state_ != State::Playing || labPaused_ || !focused_ || spritePreview_);
                redraw = true;
            }
        } else if (event.type == ALLEGRO_EVENT_DISPLAY_RESIZE ||
                   event.type == ALLEGRO_EVENT_DISPLAY_EXPOSE) {
            redraw = true;
        }

        // Process pending updates before presenting another frame.
        if (state_ != State::Exiting && redraw && al_is_event_queue_empty(queue.get())) {
            render(display.get(), canvas.get());
            if (state_ == State::Playing && showCollision_ && !spritePreview_) {
                refreshDebugTitle(display.get());
            }
            redraw = false;
        }
    }
    al_stop_timer(timer.get());
}

void Application::handleEvent(const ALLEGRO_EVENT& event, ALLEGRO_DISPLAY* display,
                              AudioDirector& director, AudioManager& audio) {
    switch (event.type) {
    case ALLEGRO_EVENT_DISPLAY_CLOSE:
        state_ = State::Exiting;
        break;
    case ALLEGRO_EVENT_DISPLAY_RESIZE:
        al_acknowledge_resize(event.display.source);
        break;
    case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
        focused_ = false;
        keys_.fill(false);
        jumpPending_ = false;
        manualRelease_.reset();
        fireballPending_ = false;
        rescuePreviewPending_ = false;
        break;
    case ALLEGRO_EVENT_DISPLAY_SWITCH_IN:
        focused_ = true;
        break;
    case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN: {
        if (event.mouse.button != 1 || !focused_) break;
        const float width = al_get_bitmap_width(al_get_backbuffer(display));
        const float height = al_get_bitmap_height(al_get_backbuffer(display));
        const float fit = std::min(width / logicalWidth, height / logicalHeight);
        const float scale = fit >= 1.0f ? std::floor(fit) : fit;
        if (scale <= 0) break;
        const Point point{(event.mouse.x - std::floor((width - logicalWidth * scale) / 2)) / scale,
                          (event.mouse.y - std::floor((height - logicalHeight * scale) / 2)) / scale};
        if (state_ == State::MainMenu) {
            const int row = ui::menuRowAt(point);
            if (row >= 0) {
                menuSelection_ = row;
                activateMenu(director, display);
            }
        } else if (state_ == State::AudioOptions) {
            const int row = ui::audioRowAt(point);
            if (row == 3) state_ = State::MainMenu;
            else if (row >= 0) {
                audioSelection_ = row;
                const auto bus = static_cast<VolumeBus>(row);
                if (point.x >= 82 && point.x < 172) {
                    const float volume = std::clamp(float(point.x - 82) / 88.0f, 0.0f, 1.0f);
                    audio.setVolume(bus, std::round(volume * 10) / 10);
                    audio.setMuted(bus, false);
                } else if (point.x >= 180) {
                    audio.setMuted(bus, !audio.muted(bus));
                }
            }
        }
        break;
    }
    case ALLEGRO_EVENT_KEY_DOWN: {
        const int key = event.keyboard.keycode;
        if (key <= 0 || key >= ALLEGRO_KEY_MAX) break;
        if (std::exchange(keys_[key], true)) {
            break;
        }
        if (key == ALLEGRO_KEY_F10) {
            audio.setMuted(VolumeBus::Master, !audio.muted(VolumeBus::Master));
            break;
        }
        if (key == ALLEGRO_KEY_F11 || key == ALLEGRO_KEY_F12) {
            const float change = key == ALLEGRO_KEY_F11 ? -0.1f : 0.1f;
            audio.setVolume(VolumeBus::Master, audio.volume(VolumeBus::Master) + change);
            break;
        }
        if (state_ == State::MainMenu) {
            if (key == ALLEGRO_KEY_UP || key == ALLEGRO_KEY_W) menuSelection_ = (menuSelection_ + ui::mainMenuItems - 1) % ui::mainMenuItems;
            else if (key == ALLEGRO_KEY_DOWN || key == ALLEGRO_KEY_S) menuSelection_ = (menuSelection_ + 1) % ui::mainMenuItems;
            else if (key == ALLEGRO_KEY_ENTER || key == ALLEGRO_KEY_SPACE) activateMenu(director, display);
            else if (key == ALLEGRO_KEY_ESCAPE) state_ = State::Exiting;
            break;
        }
        if (state_ == State::AudioOptions) {
            if (key == ALLEGRO_KEY_ESCAPE) state_ = State::MainMenu;
            else if (key == ALLEGRO_KEY_UP || key == ALLEGRO_KEY_W) audioSelection_ = (audioSelection_ + 3) % 4;
            else if (key == ALLEGRO_KEY_DOWN || key == ALLEGRO_KEY_S) audioSelection_ = (audioSelection_ + 1) % 4;
            else if (audioSelection_ == 3) {
                if (key == ALLEGRO_KEY_ENTER || key == ALLEGRO_KEY_SPACE) state_ = State::MainMenu;
            } else {
                const auto bus = static_cast<VolumeBus>(audioSelection_);
                if (key == ALLEGRO_KEY_LEFT || key == ALLEGRO_KEY_RIGHT ||
                    key == ALLEGRO_KEY_A || key == ALLEGRO_KEY_D) {
                    const float change = key == ALLEGRO_KEY_LEFT || key == ALLEGRO_KEY_A ? -0.1f : 0.1f;
                    audio.setVolume(bus, audio.volume(bus) + change);
                    audio.setMuted(bus, false);
                } else if (key == ALLEGRO_KEY_ENTER || key == ALLEGRO_KEY_M) {
                    audio.setMuted(bus, !audio.muted(bus));
                }
            }
            break;
        }
        if (state_ == State::GameOver || state_ == State::StageClear) {
            if (key == ALLEGRO_KEY_ENTER) {
                if (state_ == State::StageClear && !demoMode_ && session_.advanceLevel(levels_.size())) {
                    state_ = State::Playing;
                    resetStage(director);
                    al_set_window_title(display, stageTitle());
                } else {
                    startGame(director, display, demoMode_);
                }
            }
            else if (key == ALLEGRO_KEY_ESCAPE) state_ = State::MainMenu;
            break;
        }
        if (demoMode_ && key == ALLEGRO_KEY_F9) {
            spritePreview_ = !spritePreview_;
            previewPaused_ = false;
            keys_.fill(false);
            keys_[key] = true;
            jumpPending_ = false;
            fireballPending_ = false;
            manualRelease_.reset();
            al_set_window_title(display, spritePreview_ ? previewTitle : stageTitle());
            break;
        }
        if (spritePreview_ && key != ALLEGRO_KEY_ESCAPE) {
            if (key == ALLEGRO_KEY_P) previewPaused_ = !previewPaused_;
            if (key == ALLEGRO_KEY_F3) showCollision_ = !showCollision_;
            if (key == ALLEGRO_KEY_RIGHT) previewTime_ += 1.0 / 8.0;
            if (key == ALLEGRO_KEY_LEFT) previewTime_ = std::max(0.0, previewTime_ - 1.0 / 8.0);
            break;
        }
        if ((labPaused_ || gameplay_.objectives().sequence().started()) &&
            key != ALLEGRO_KEY_ESCAPE && key != ALLEGRO_KEY_P &&
            key != ALLEGRO_KEY_R && key != ALLEGRO_KEY_F3 && key != ALLEGRO_KEY_F6 &&
            key != ALLEGRO_KEY_F7 && key != ALLEGRO_KEY_F8) {
            break;
        }
        if (key == ALLEGRO_KEY_ESCAPE) {
            state_ = State::MainMenu;
            menuSelection_ = 0;
            spritePreview_ = false;
            keys_.fill(false);
            jumpPending_ = false;
        } else if (key == ALLEGRO_KEY_SPACE) {
            jumpPending_ = true;
        } else if (key == ALLEGRO_KEY_R) {
            if (demoMode_) resetPending_ = true;
            else startGame(director, display, false);
            jumpPending_ = false;
        } else if (key == ALLEGRO_KEY_P) {
            labPaused_ = !labPaused_;
            jumpPending_ = false;
            manualRelease_.reset();
            fireballPending_ = false;
            rescuePreviewPending_ = false;
        } else if (!demoMode_) {
            break;
        } else if (key == ALLEGRO_KEY_V && lab_ != Lab::Rivet) {
            rescuePreviewPending_ = true;
        } else if (key == ALLEGRO_KEY_F6 || key == ALLEGRO_KEY_F7 || key == ALLEGRO_KEY_F8) {
            const auto target = key == ALLEGRO_KEY_F6 ? Lab::Conveyor : key == ALLEGRO_KEY_F7 ? Lab::Elevator : Lab::Rivet;
            lab_ = lab_ == target ? Lab::Movement : target;
            gameplay_.barrels().setEnabled(true);
            resetStage(director);
            nextDebugTitleUpdate_ = 0.0;
            al_set_window_title(display, stageTitle());
        } else if (key == ALLEGRO_KEY_B && lab_ == Lab::Movement) {
            gameplay_.barrels().setEnabled(!gameplay_.barrels().enabled());
            gameplay_.combat().reset(movementLabCombatCourse(), movementLabBarrelCourse());
            manualRelease_.reset();
            fireballPending_ = false;
            lastEvent_.reset();
        } else if (key >= ALLEGRO_KEY_1 && key <= ALLEGRO_KEY_5) {
            hazardInput_.difficulty = key - ALLEGRO_KEY_1 + 1;
        } else if (key == ALLEGRO_KEY_T) {
            hazardInput_.automaticSpawn = !hazardInput_.automaticSpawn;
        } else if (key == ALLEGRO_KEY_O) {
            if (!gameplay_.combat().oilDrums().empty()) {
                gameplay_.combat().setOilLit(!gameplay_.combat().oilDrums().front().lit());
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
                al_set_window_title(display, stageTitle());
            }
        }
        break;
    }
    case ALLEGRO_EVENT_KEY_UP:
        if (event.keyboard.keycode > 0 && event.keyboard.keycode < ALLEGRO_KEY_MAX) {
            keys_[event.keyboard.keycode] = false;
        }
        break;
    default:
        break;
    }
}

void Application::update(double seconds, AudioDirector& audio) {
    if (!focused_ || state_ != State::Playing) return;
    if (spritePreview_) {
        if (!previewPaused_) previewTime_ += seconds;
        return;
    }
    events_.clear();
    if (std::exchange(resetPending_, false)) {
        resetStage(audio);
        return;
    }
    if (labPaused_) {
        return;
    }
    scorePopups_.update(seconds);
    if (labRespawnDelay_ > 0.0) {
        labRespawnDelay_ -= seconds;
        if (labRespawnDelay_ <= 0.0) {
            if (session_.lives() == 0) state_ = State::GameOver;
            else resetStage(audio);
        }
        return;
    }
    const bool left = keys_[ALLEGRO_KEY_LEFT] || keys_[ALLEGRO_KEY_A];
    const bool right = keys_[ALLEGRO_KEY_RIGHT] || keys_[ALLEGRO_KEY_D];
    const bool up = keys_[ALLEGRO_KEY_UP] || keys_[ALLEGRO_KEY_W];
    const bool down = keys_[ALLEGRO_KEY_DOWN] || keys_[ALLEGRO_KEY_S];
    const PlayerInput input{right - left, down - up, std::exchange(jumpPending_, false)};
    const auto& level = stageGeometry();
    const auto& course = stageBarrels();
    if (std::exchange(rescuePreviewPending_, false)) {
        gameplay_.startSequence({CharacterSequenceKind::FinalRescue, 1.1, 0, std::nullopt}, course);
    }
    gameplay_.update(level, course, input, hazardInput_, seconds, events_,
                     StageTickMode::Active, gameplay_.barrels().enabled());
    if (!gameplay_.barrels().enabled() && gameplay_.player().hitbox().y >= level.playfield.y + level.playfield.height) {
        resetStage(audio);
        return;
    }
    const auto release = std::exchange(manualRelease_, std::nullopt);
    const bool spawnFireball = std::exchange(fireballPending_, false);
    for (const auto& event : events_) {
        const auto awarded = session_.consume(event);
        scorePopups_.add(awarded, event.type, gameplay_.player().feet());
        if (event.type != GameplayEventType::SpringBounced &&
            (event.type != GameplayEventType::BarrelSpawned ||
            !lastEvent_ || lastEvent_->type == GameplayEventType::PlayerReset ||
            lastEvent_->type == GameplayEventType::BarrelSpawned)) {
            lastEvent_ = event;
        }
        if (event.type == GameplayEventType::PlayerDeathAnimationCompleted) {
            labRespawnDelay_ = 0.20;
        } else if (event.type == GameplayEventType::StageGoalReached) {
            gameplay_.startSequence(stageCompletion(), course);
        } else if (event.type == GameplayEventType::CharacterSequenceCompleted && !demoMode_) {
            state_ = State::StageClear;
        } else if (event.type == GameplayEventType::RequiredRivetsCleared) {
            if (demoMode_ && lab_ == Lab::Rivet) gameplay_.startRivetDefeat(rivetLab().defeat);
            else if (!demoMode_ && currentLevel().defeat) gameplay_.startRivetDefeat(*currentLevel().defeat);
        }
    }
    if (gameplay_.barrels().enabled() && gameplay_.player().deathCause() == DeathCause::None &&
        !gameplay_.objectives().sequence().started()) {
        if (release && gameplay_.barrels().spawn(level, course, *release, events_) &&
            (!lastEvent_ || lastEvent_->type == GameplayEventType::PlayerReset)) {
            lastEvent_ = events_.back();
        }
        if (spawnFireball && gameplay_.combat().spawnFireball(level, events_)) {
            lastEvent_ = events_.back();
        }
    }
    audio.consume(++audioTick_, seconds, AudioFrame::observe(gameplay_), events_);
}

void Application::refreshAudioSettings(const AudioManager& audio) {
    for (int i = 0; i < 3; ++i) {
        const auto bus = static_cast<VolumeBus>(i);
        audioVolumes_[i] = audio.volume(bus);
        audioMuted_[i] = audio.muted(bus);
    }
}

void Application::activateMenu(AudioDirector& audio, ALLEGRO_DISPLAY* display) {
    if (menuSelection_ == 0) startGame(audio, display, false);
    else if (menuSelection_ == 1) startGame(audio, display, true);
    else if (menuSelection_ == 2) {
        audioSelection_ = 0;
        state_ = State::AudioOptions;
    } else state_ = State::Exiting;
}

void Application::startGame(AudioDirector& audio, ALLEGRO_DISPLAY* display, bool demo) {
    demoMode_ = demo;
    session_.reset();
    state_ = State::Playing;
    lab_ = Lab::Movement;
    hazardInput_ = {};
    keys_.fill(false);
    resetPending_ = false;
    spritePreview_ = false;
    showCollision_ = false;
    gameplay_.barrels().setEnabled(true);
    resetStage(audio);
    al_set_window_title(display, stageTitle());
}

void Application::resetStage(AudioDirector& audio) {
    scorePopups_.clear();
    if (!demoMode_) {
        currentLevel().load(gameplay_, events_);
    } else if (lab_ == Lab::Rivet) {
        const auto& lab = rivetLab();
        gameplay_.reset(lab.geometry, lab.barrels, lab.combat, lab.markers, events_, {}, {}, lab.course);
    } else if (lab_ == Lab::Elevator) {
        const auto& lab = elevatorLab();
        auto course = lab.elevators;
        course.seed += elevatorAttempts_++;
        gameplay_.reset(lab.geometry, lab.barrels, lab.combat, lab.markers, events_, {}, course);
    } else if (lab_ == Lab::Conveyor) {
        const auto& lab = conveyorLab();
        gameplay_.reset(lab.geometry, lab.barrels, lab.combat, lab.markers, events_, lab.conveyors);
    } else {
        gameplay_.reset(movementLab(), movementLabBarrelCourse(), movementLabCombatCourse(),
                        movementLabMarkers(), events_);
    }
    session_.beginLife();
    labRespawnDelay_ = 0.0;
    labPaused_ = false;
    keys_.fill(false);
    resetPending_ = false;
    rescuePreviewPending_ = false;
    manualRelease_.reset();
    fireballPending_ = false;
    jumpPending_ = false;
    lastEvent_ = events_.back();
    const auto music = !demoMode_ ? currentLevel().music :
                       lab_ == Lab::Rivet ? Music::Rivets : lab_ == Lab::Conveyor ? Music::Conveyor :
                       lab_ == Lab::Elevator ? Music::Elevator : Music::Girders;
    const auto audioFrame = AudioFrame::observe(gameplay_);
    audio.beginStage(music, audioFrame);
    audio.setPaused(state_ != State::Playing || !focused_ || spritePreview_);
    audio.consume(++audioTick_, 0.0, audioFrame, events_);
}

const LevelDefinition& Application::currentLevel() const {
    return levels_.at(session_.levelIndex());
}

const char* Application::stageTitle() const {
    if (!demoMode_) return currentLevel().name.c_str();
    if (lab_ == Lab::Rivet) return rivetTitle;
    if (lab_ == Lab::Elevator) return elevatorTitle;
    if (lab_ == Lab::Conveyor) return conveyorTitle;
    return windowTitle;
}

const LevelGeometry& Application::stageGeometry() const {
    if (!demoMode_) return currentLevel().geometry;
    if (lab_ == Lab::Rivet) return rivetLab().geometry;
    if (lab_ == Lab::Elevator) return elevatorLab().geometry;
    if (lab_ == Lab::Conveyor) return conveyorLab().geometry;
    return movementLab();
}

const BarrelCourse& Application::stageBarrels() const {
    if (!demoMode_) return currentLevel().barrels;
    if (lab_ == Lab::Rivet) return rivetLab().barrels;
    if (lab_ == Lab::Elevator) return elevatorLab().barrels;
    if (lab_ == Lab::Conveyor) return conveyorLab().barrels;
    return movementLabBarrelCourse();
}

const CharacterCue& Application::stageCompletion() const {
    if (!demoMode_) return currentLevel().completion;
    if (lab_ == Lab::Elevator) return elevatorLab().departure;
    if (lab_ == Lab::Conveyor) return conveyorLab().departure;
    return movementLabDeparture();
}

void Application::refreshDebugTitle(ALLEGRO_DISPLAY* display) {
    const double now = al_get_time();
    if (now < nextDebugTitleUpdate_) {
        return;
    }
    nextDebugTitleUpdate_ = now + 0.1;
    const auto feet = gameplay_.player().feet();
    const auto velocity = gameplay_.player().velocity();
    char eventLabel[48] = "No event";
    if (lastEvent_) {
        std::snprintf(eventLabel, sizeof(eventLabel), "%s %zu",
                      eventName(lastEvent_->type),
                      lastEvent_->barrelId ? lastEvent_->barrelId :
                          lastEvent_->placementIndex.value_or(lastEvent_->entityId));
    }
    char decisionLabel[124] = "No ladder decision";
    if (const auto& trace = gameplay_.barrels().lastDecision()) {
        const auto& d = trace->decision;
        std::snprintf(decisionLabel, sizeof(decisionLabel),
                      "#%zu L%zu %s: %s dx%+.0f dy%+.0f in%+d d%d rng%d",
                      trace->barrelId, d.ladderIndex, d.descends() ? "DOWN" : "PASS",
                      ladderReasonName(d.reason), d.playerOffsetX, d.playerOffsetY,
                      d.horizontal, d.difficulty, d.randomByte);
    }
    char barrelLabel[48] = "No active barrel";
    if (!gameplay_.barrels().barrels().empty()) {
        const auto& barrel = gameplay_.barrels().barrels().front();
        std::snprintf(barrelLabel, sizeof(barrelLabel), "#%zu %s %s %s", barrel.id(),
                      barrel.color() == BarrelColor::Blue ? "blue" : "wood",
                      barrel.trajectory() == BarrelTrajectory::Downward ? "drop" : "regular",
                      barrelStateName(barrel.state()));
    }
    char fireballLabel[72] = "-";
    if (!gameplay_.combat().fireballs().empty()) {
        const auto& f = gameplay_.combat().fireballs().front();
        std::snprintf(fireballLabel, sizeof(fireballLabel), "#%zu %s %c %s", f.id(),
                      fireballStateName(f.state()), f.direction() < 0 ? 'L' : 'R',
                      fireballDecisionName(f.lastDecision()));
    }
    const auto oil = gameplay_.combat().oilDrums().empty() ? OilState::Unlit : gameplay_.combat().oilDrums().front().state();
    const auto& emitters = gameplay_.barrels().emitters();
    const char* oilLabel = oil == OilState::Burning ? "on" : oil == OilState::Igniting ? "igniting" : "off";
    const auto& hammer = gameplay_.combat().hammer();
    const auto& sequence = gameplay_.objectives().sequence();
    const char* labMode = labPaused_ ? "PAUSED" : sequence.completed() ? "COMPLETE" :
                          sequence.started() ? "SEQUENCE" : "PLAYING";
    char title[620];
    if (lab_ == Lab::Rivet) {
        const auto& stage = gameplay_.rivets();
        const auto& live = gameplay_.geometry(stageGeometry());
        const auto* support = gameplay_.player().grounded() ? surface_collision::playerSupportAt(live, feet) : nullptr;
        const auto side = gameplay_.combat().lastFirefoxSide();
        const auto phase = sequence.defeatPhase();
        const char* moment = !phase ? "-" : *phase == KongDefeatPhase::Hold ? "hold" :
            *phase == KongDefeatPhase::Falling ? "fall" : *phase == KongDefeatPhase::Defeated ? "defeated" : "reunion";
        std::string states;
        for (const auto& rivet : stage.rivets()) {
            states += " " + std::to_string(rivet.id) + (rivet.present ? "+" : "-");
        }
        std::snprintf(title, sizeof(title),
                      "Rivet %s | %s X%.1f Y%.1f Floor %td | Remaining %zu [%s ] Armed %td"
                      " | Firefox %zu +%zu %s %s | Victory %s | %s",
                      labMode, stateName(gameplay_.player().state()), feet.x, feet.y,
                      support ? support - live.platforms.data() : std::ptrdiff_t{-1}, stage.requiredRemaining(), states.c_str(),
                      stage.armed() ? static_cast<std::ptrdiff_t>(*stage.armed()) : -1,
                      gameplay_.combat().firefoxCount(), gameplay_.combat().pendingFirefoxes(),
                      !side ? "-" : *side == SpawnSide::Left ? "left" : "right", fireballLabel, moment, eventLabel);
        al_set_window_title(display, title);
        return;
    }
    if (lab_ == Lab::Elevator) {
        const auto& stage = gameplay_.elevators();
        const auto& level = gameplay_.geometry(stageGeometry());
        const auto ride = gameplay_.player().supportingElevator();
        const auto* floor = ride ? surface_collision::elevatorById(level, *ride) :
            gameplay_.player().grounded() ? surface_collision::playerSupportAt(level, feet) : nullptr;
        char liftLabel[100] = "No lift";
        const auto selected = ride.value_or(0);
        if (selected < stage.platforms().size()) {
            const auto& platform = stage.platforms()[selected];
            const auto& shaft = stage.course().shafts[platform.shaft];
            const auto& surface = level.platforms[platform.surfaceIndex];
            const auto& motion = *surface.elevator;
            const bool moving = motion.active && !motion.recycled;
            const double verticalSpeed = shaft.direction < 0 ? -shaft.speed : shaft.speed;
            std::snprintf(liftLabel, sizeof(liftLabel), "Lift %zu v%+.0f dy%+.2f Y%.0f-%.0f %s",
                          motion.id, moving ? verticalSpeed : 0.0,
                          moving ? surface.left.y - motion.previousY : 0.0, shaft.topY, shaft.bottomY,
                          motion.recycled ? "recycled" : !motion.active ? "retired" : shaft.circulate ? "cycle" : "one-way");
        }
        const auto& springs = stage.springs().springs();
        char springLabel[68] = "-";
        if (!springs.empty()) {
            const auto& spring = springs.front();
            std::snprintf(springLabel, sizeof(springLabel), "#%zu %s %.2f offset %.1f", spring.id,
                          spring.state == SpringState::Bouncing ? "bounce" : "drop", spring.phase, spring.offset);
        }
        std::snprintf(title, sizeof(title),
                      "Elevator %s | %s X%.1f Y%.1f | Ground %s Floor %td Rider %td Fall %.1f %s"
                      " | %s | D%d seed %lu Springs %zu %s | %s",
                      labMode, stateName(gameplay_.player().state()), feet.x, feet.y,
                      gameplay_.player().grounded() ? "yes" : "no",
                      floor ? floor - level.platforms.data() : std::ptrdiff_t{-1},
                      ride ? static_cast<std::ptrdiff_t>(*ride) : std::ptrdiff_t{-1},
                      gameplay_.player().fallDistance(), deathName(gameplay_.player().deathCause()),
                      liftLabel, hazardInput_.difficulty, static_cast<unsigned long>(stage.springs().seed()),
                      springs.size(), springLabel, eventLabel);
        al_set_window_title(display, title);
        return;
    }
    if (lab_ == Lab::Conveyor) {
        const auto& conveyors = gameplay_.conveyors();
        const auto& level = conveyors.geometry(conveyorLab().geometry);
        const auto* surface = gameplay_.player().grounded() ? surface_collision::supportAt(level, feet) : nullptr;
        const auto ladder = gameplay_.player().activeLadder().value_or(conveyorLab().conveyors.ladders.front().ladder);
        const auto& tubs = conveyors.tubs();
        const auto route = tubs.empty() ? -1 : static_cast<int>(tubs.front().route);
        std::snprintf(title, sizeof(title),
                      "Conveyor %s | %s X%.1f Y%.1f | Floor %td Belt %+.1f Walk %+.1f Xvel %+.1f"
                      " | Tub %zu route %d | L%zu %s Y%.1f | Kong %s | Oil %s | %s",
                      labMode, stateName(gameplay_.player().state()), feet.x, feet.y,
                      surface ? surface - level.platforms.data() : std::ptrdiff_t{-1},
                      surface ? surface->surfaceVelocity : 0.0, gameplay_.player().walkingVelocity(), velocity.x,
                      tubs.size(), route, ladder, level.ladders[ladder].connected() ? "linked" : "gap",
                      level.ladders[ladder].accessibleTopY(), conveyors.kong()->beating ? "beat" : "ride",
                      oilLabel, eventLabel);
        al_set_window_title(display, title);
        return;
    }
    std::snprintf(title, sizeof(title),
                  "%s | D%d oil %s | Fireballs %zu +%zu %s | Hammer %s %.1fs | %s | Fall %.1f death %s"
                  " | auto %s seed %lu | %s | %s"
                  " | %s Grounded %s Feet %.1f, %.1f Velocity %.1f, %.1f | %s %.1fs | Barrels %zu",
                  labMode, hazardInput_.difficulty, oilLabel, gameplay_.combat().fireballs().size(), gameplay_.combat().pendingFireballs(),
                  fireballLabel, !hammer.active() ? "off" :
                      hammer.pose() == HammerPose::Raised ? "raised" : "forward", hammer.remaining(),
                  eventLabel, gameplay_.player().fallDistance(), deathName(gameplay_.player().deathCause()),
                  hazardInput_.automaticSpawn ? "on" : "off", static_cast<unsigned long>(gameplay_.barrels().seed()),
                  decisionLabel, barrelLabel,
                  stateName(gameplay_.player().state()), gameplay_.player().grounded() ? "yes" : "no",
                  feet.x, feet.y, velocity.x, velocity.y,
                  gameplay_.barrels().enabled() && !emitters.empty() ? poseName(emitters.front().thrower.pose()) : "No active thrower",
                  gameplay_.barrels().enabled() && !emitters.empty() ? emitters.front().thrower.timeRemaining() : 0.0,
                  gameplay_.barrels().barrels().size());
    al_set_window_title(display, title);
}

void Application::render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const {
    al_set_target_bitmap(canvas);
    const bool hoistYard = !demoMode_ && currentLevel().environment == StageEnvironment::HoistYard &&
                          (state_ == State::Playing || state_ == State::StageClear || state_ == State::GameOver);
    al_clear_to_color(hoistYard ? al_map_rgb(0, 0, 0) : al_map_rgb(11, 12, 24));
    if (state_ == State::MainMenu) ui::drawMainMenu(menuSelection_);
    else if (state_ == State::AudioOptions) ui::drawAudioOptions(audioSelection_, audioVolumes_, audioMuted_);
    else if (spritePreview_) drawSpritePreview(previewTime_, showCollision_);
    else {
        renderWorld();
        ui::drawScorePopups(scorePopups_);
        ui::drawHud(session_.score(), session_.lives());
        if (state_ == State::GameOver) ui::drawGameOver();
        else if (state_ == State::StageClear) ui::drawStageClear(session_.hasNextLevel(levels_.size()));
        else if (labPaused_) ui::drawPaused();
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

void Application::renderWorld() const {
    const auto& authored = stageGeometry();
    const auto& level = gameplay_.geometry(authored);
    const auto& sequence = gameplay_.objectives().sequence();
    const bool showGuides = showCollision_ && !sequence.started();
    if (!demoMode_ && currentLevel().environment == StageEnvironment::HoistYard) {
        drawHoistYard(level, gameplay_.elevators().course());
    } else {
        drawMovementLab(level);
    }
    // Each renderer reads its own course; empty courses draw nothing.
    drawConveyors(level, gameplay_.conveyors(), showGuides);
    drawElevatorStage(level, gameplay_.elevators(), showGuides);
    drawRivets(gameplay_.rivets(), level, showGuides);
    const auto& course = stageBarrels();
    for (std::size_t i = 0; i < course.oilDrums.size(); ++i) {
        drawOilDrum(course.oilDrums[i], gameplay_.combat().oilDrums()[i], gameplay_.combat().oilFlameRegion(i));
    }
    for (std::size_t i = 0; i < course.throwers.size(); ++i) {
        auto placement = course.throwers[i];
        if (const auto moved = sequence.throwerFeet(i)) {
            drawStageKong({placement.feet, placement.direction}, moved, sequence.elapsed());
        } else {
            const auto& thrower = gameplay_.barrels().emitters()[i].thrower;
            drawThrower(placement, sequence.started() ? ThrowerPose::IdleVariation : thrower.pose(),
                        gameplay_.barrels().nextRelease(course, hazardInput_.difficulty,
                            gameplay_.combat().allowsBlueRelease(), i).color, thrower.timeRemaining());
        }
    }
    if (const auto& kong = gameplay_.conveyors().kong()) {
        drawStageKong(*kong, sequence.throwerFeet(0), sequence.elapsed());
    }
    if (const auto& kong = gameplay_.elevators().kong()) {
        drawStageKong(*kong, sequence.throwerFeet(0), sequence.elapsed());
    }
    if (const auto& kong = gameplay_.rivets().kong()) {
        const auto phase = sequence.defeatPhase();
        if (phase && *phase != KongDefeatPhase::Hold) {
            drawDefeatKong(*kong, *sequence.throwerFeet(0), *phase != KongDefeatPhase::Falling);
        } else {
            drawStageKong(*kong);
        }
    }
    for (const auto& barrel : gameplay_.barrels().barrels()) {
        drawBarrel(barrel);
        if (showGuides) {
            drawBarrelDebug(barrel);
        }
    }
    if (gameplay_.barrels().enabled()) drawCombatObjects(gameplay_.combat(), showGuides);
    drawStageObjectives(gameplay_.objectives(), showGuides);
    const auto reunionFeet = sequence.reunionPlayerFeet();
    const auto& hammer = gameplay_.combat().hammer();
    const bool celebration = reunionFeet.has_value() || (sequence.cue() &&
        sequence.cue()->kind == CharacterSequenceKind::FinalRescue);
    drawPlayer(gameplay_.player(), celebration, reunionFeet,
               hammer.active() && !sequence.started() ? std::optional<HammerPose>{hammer.pose()} : std::nullopt);
    if (gameplay_.barrels().enabled() && !sequence.started()) {
        drawCombatForeground(gameplay_.combat(), gameplay_.player(), showGuides);
    }
    if (showGuides) {
        drawCollisionDebug(level, gameplay_.player());
        for (std::size_t i = 0; i < course.oilDrums.size(); ++i) {
            const auto area = gameplay_.combat().oilFlameRegion(i);
            if (area && gameplay_.combat().oilDrums()[i].lit()) {
                al_draw_rectangle(area->x, area->y, area->x + area->width, area->y + area->height,
                                  al_map_rgb(255, 130, 160), 1);
            }
        }
    }
}
