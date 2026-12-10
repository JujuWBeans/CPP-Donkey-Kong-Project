#include "core/Application.hpp"

#include "audio/AudioManager.hpp"
#include "gameplay/CombatSprites.hpp"
#include "gameplay/ConveyorSprites.hpp"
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
constexpr char windowTitle[] = "C++ Kong";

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
    case DeathCause::BonusExpired: return "Bonus expired";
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

Application::Application() : Application(newGameLevels()) {
    campaign_.emplace();
    for (const auto board : {BoardType::Barrels, BoardType::Conveyors, BoardType::Elevators, BoardType::Rivets}) {
        (*campaign_)[static_cast<std::size_t>(board)] = productionIndex(board);
    }
}

Application::Application(std::vector<LevelDefinition> levels) : levels_(std::move(levels)) {
    if (levels_.empty()) throw std::invalid_argument("New Game needs at least one level.");
}

void Application::run(bool selectDemo, std::optional<std::filesystem::path> scoreFile) {
    menuSelection_ = selectDemo ? 1 : 0;
    // Declared first so Allegro outlives the display, canvas, timer and event queue.
    const AllegroSystem allegro;
    if (!scoreFile) {
        al_set_org_name("CSE3150");
        al_set_app_name("CPP-Kong");
        const std::unique_ptr<ALLEGRO_PATH, decltype(&al_destroy_path)> directory(
            al_get_standard_path(ALLEGRO_USER_DATA_PATH), al_destroy_path);
        if (directory) {
            scoreFile = std::filesystem::u8path(al_path_cstr(directory.get(), '/')) / "high-score.txt";
        }
    }
    highScore_ = ui::HighScore(scoreFile.value_or(std::filesystem::path{}));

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
    refreshAudioSettings(audio);
    render(display.get(), canvas.get());
    al_start_timer(timer.get());

    bool redraw = false;
    while (state_ != State::Exiting) {
        ALLEGRO_EVENT event{};
        al_wait_for_event(queue.get(), &event);
        handleEvent(event, display.get(), director, audio);
        refreshAudioSettings(audio);
        director.setPaused(audioPaused());

        if (event.type == ALLEGRO_EVENT_TIMER) {
            // An OS stall can queue old ticks. Keep recent fixed steps and process input in order.
            if (event.timer.count > al_get_timer_count(timer.get()) - maxQueuedTicks) {
                const auto before = state_;
                update(secondsPerTick, director);
                director.setPaused(audioPaused());
                if (before == State::Cinematic && state_ == State::Playing && !demoMode_) {
                    al_set_window_title(display.get(), stageTitle());
                }
                redraw = true;
            }
        } else if (event.type == ALLEGRO_EVENT_DISPLAY_RESIZE ||
                   event.type == ALLEGRO_EVENT_DISPLAY_EXPOSE) {
            redraw = true;
        }

        // Process pending updates before presenting another frame.
        if (state_ != State::Exiting && redraw && al_is_event_queue_empty(queue.get())) {
            render(display.get(), canvas.get());
            if (state_ == State::Playing && showCollision_ && !spritePreview_ && !demoStageBeforePreview_) {
                refreshDebugTitle(display.get());
            }
            redraw = false;
        }
    }
    al_stop_timer(timer.get());
    highScore_.save();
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
        } else if (state_ == State::DemoSelect) {
            const int row = ui::developerRowAt(point, 11);
            if (row >= 0) chooseDemo(row, director, display);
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
        if (demoMode_ && handleDemoKey(key, director, display)) break;
        if (state_ == State::Cinematic) {
            if (key == ALLEGRO_KEY_ESCAPE) {
                highScore_.save();
                cinematic_.reset();
                state_ = State::MainMenu;
                director.showScreen(AudioScreen::Silent);
                keys_.fill(false);
                al_set_window_title(display, windowTitle);
            }
            break;
        }
        if (state_ == State::GameOver || state_ == State::StageClear) {
            if (key == ALLEGRO_KEY_ENTER) startGame(director, display, demoMode_);
            else if (key == ALLEGRO_KEY_ESCAPE) state_ = State::MainMenu;
            break;
        }
        if (!demoMode_ && (gameplay_.objectives().sequence().started() ||
                           gameplay_.player().deathCause() != DeathCause::None) &&
            key != ALLEGRO_KEY_ESCAPE) break;
        if ((labPaused_ || gameplay_.objectives().sequence().started()) &&
            key != ALLEGRO_KEY_ESCAPE && key != ALLEGRO_KEY_P &&
            key != ALLEGRO_KEY_R) {
            break;
        }
        if (key == ALLEGRO_KEY_ESCAPE) {
            highScore_.save();
            state_ = State::MainMenu;
            menuSelection_ = 0;
            spritePreview_ = false;
            keys_.fill(false);
            jumpPending_ = false;
            director.showScreen(AudioScreen::Silent);
            al_set_window_title(display, windowTitle);
        } else if (key == ALLEGRO_KEY_SPACE) {
            jumpPending_ = true;
        } else if (key == ALLEGRO_KEY_R) {
            if (demoMode_) resetPending_ = true;
            else startGame(director, display, false);
            jumpPending_ = false;
        } else if (key == ALLEGRO_KEY_P) {
            labPaused_ = !labPaused_;
            jumpPending_ = false;
            demoSteps_ = 0;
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
    if (!focused_) return;
    if (demoStageBeforePreview_) {
        updateCinematicPreview(seconds, audio);
        return;
    }
    if (state_ == State::Cinematic) {
        advanceScreen(audio);
        if (cinematic_->finished()) {
            if (cinematic_->screen() == ui::CinematicScreen::Opening) beginScreen(ui::CinematicScreen::Height, audio);
            else {
                cinematic_.reset();
                state_ = State::Playing;
                resetStage(audio);
            }
        }
        return;
    }
    if (state_ != State::Playing) return;
    if (spritePreview_) {
        if (!previewPaused_) previewTime_ += seconds;
        return;
    }
    if (demoPanel_ != DemoPanel::None) return;
    events_.clear();
    if (std::exchange(resetPending_, false)) {
        resetStage(audio);
        return;
    }
    if (labPaused_) {
        if (demoSteps_ == 0) return;
        --demoSteps_;
    }
    scorePopups_.update(seconds);
    if (labRespawnDelay_ > 0.0) {
        labRespawnDelay_ -= seconds;
        if (labRespawnDelay_ <= 0.0) {
            if (demoMode_) resetStage(audio);
            else if (session_.lives() == 0) {
                state_ = State::GameOver;
                highScore_.save();
                audio.showScreen(AudioScreen::GameOver);
            } else beginScreen(ui::CinematicScreen::Height, audio);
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
    if (!demoMode_) {
        hazardInput_.difficulty = session_.hazardDifficulty();
        hazardInput_.remainingBonusFraction = session_.remainingBonusFraction();
    }
    gameplay_.update(level, course, input, hazardInput_, seconds, events_,
                     StageTickMode::Active, gameplay_.barrels().enabled());
    if (!gameplay_.barrels().enabled() && gameplay_.player().hitbox().y >= level.playfield.y + level.playfield.height) {
        resetStage(audio);
        return;
    }
    const bool won = gameplay_.player().deathCause() == DeathCause::None &&
        std::any_of(events_.begin(), events_.end(), [](const GameplayEvent& event) {
            return event.type == GameplayEventType::StageGoalReached ||
                   event.type == GameplayEventType::RequiredRivetsCleared;
        });
    if (!demoMode_ && gameplay_.player().deathCause() == DeathCause::None &&
        session_.advanceBoardClock(events_, gameplay_.player().grounded(), won)) {
        gameplay_.killPlayer(DeathCause::BonusExpired, events_);
    }
    auto& scoring = demoMode_ ? demoSession_ : session_;
    for (const auto& award : scoring.consumeTick(events_)) {
        scorePopups_.add(award.points, award.type, gameplay_.player().feet());
    }
    if (!demoMode_) {
        if (won) session_.awardCompletionBonus();
        if (highScore_.observe(session_.score())) runSetRecord_ = true;
        if (won) highScore_.save();
        audio.setBonusWarning(!won && session_.remainingBonus() <= 1000);
    }
    bool advanceBoard = false;
    for (const auto& event : events_) {
        if (event.type != GameplayEventType::SpringBounced &&
            (event.type != GameplayEventType::BarrelSpawned ||
            !lastEvent_ || lastEvent_->type == GameplayEventType::PlayerReset ||
            lastEvent_->type == GameplayEventType::BarrelSpawned)) {
            lastEvent_ = event;
        }
        if (event.type == GameplayEventType::PlayerDeathAnimationCompleted) {
            labRespawnDelay_ = 0.20;
        } else if (won && event.type == GameplayEventType::StageGoalReached) {
            if (!gameplay_.startSequence(stageCompletion(), course) &&
                !gameplay_.objectives().sequence().started()) advanceBoard = true;
        } else if (event.type == GameplayEventType::CharacterSequenceCompleted && !demoMode_) {
            advanceBoard = true;
        } else if (won && event.type == GameplayEventType::RequiredRivetsCleared) {
            if (!currentLevel().defeat || !gameplay_.startRivetDefeat(*currentLevel().defeat)) advanceBoard = true;
        }
    }
    audio.consume(++audioTick_, seconds, AudioFrame::observe(gameplay_), events_);
    if (advanceBoard && !demoMode_) completeBoard(audio);
}

bool Application::audioPaused() const {
    if (demoStageBeforePreview_) return !focused_ || previewPaused_;
    if (state_ == State::Cinematic) return !focused_;
    return state_ != State::Playing || labPaused_ || !focused_ || spritePreview_ ||
           demoPanel_ != DemoPanel::None;
}

void Application::beginScreen(ui::CinematicScreen screen, AudioDirector& audio) {
    cinematic_.emplace(screen);
    state_ = State::Cinematic;
    keys_.fill(false);
    jumpPending_ = false;
    audio.showScreen(screen == ui::CinematicScreen::Opening ? AudioScreen::Opening : AudioScreen::Introduction);
}

void Application::advanceScreen(AudioDirector& audio) {
    if (const auto cue = cinematic_->advance()) {
        switch (*cue) {
        case ui::OpeningCue::Rung: audio.playOpeningEffect(SoundEffect::Step); break;
        case ui::OpeningCue::Latch: audio.playOpeningEffect(SoundEffect::KongThud); break;
        case ui::OpeningCue::Settle: audio.playOpeningEffect(SoundEffect::Collapse); break;
        }
    }
}

void Application::completeBoard(AudioDirector& audio) {
    if (campaign_ ? session_.advanceLevel(*campaign_) : session_.advanceLevel(levels_.size())) {
        beginScreen(ui::CinematicScreen::Height, audio);
    } else {
        state_ = State::StageClear;
        audio.showScreen(AudioScreen::Silent);
    }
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
    highScore_.save();
    leaveDemo();
    demoMode_ = demo;
    if (!demoMode_) {
        if (campaign_) session_.reset(*campaign_);
        else session_.reset();
        runSetRecord_ = false;
    } else demoSession_.reset();
    state_ = State::DemoSelect;
    lab_ = Lab::Movement;
    hazardInput_ = {};
    keys_.fill(false);
    resetPending_ = false;
    spritePreview_ = false;
    showCollision_ = false;
    gameplay_.barrels().setEnabled(true);
    if (demo) {
        audio.showScreen(AudioScreen::Silent);
        al_set_window_title(display, "C++ Kong | Developer Demo");
    }
    else {
        beginScreen(ui::CinematicScreen::Opening, audio);
        al_set_window_title(display, windowTitle);
    }
}

void Application::resetStage(AudioDirector& audio) {
    scorePopups_.clear();
    if (demoMode_ && !demoLevel_ && lab_ == Lab::Elevator) {
        auto definition = laboratory(lab_);
        definition.elevators.seed += elevatorAttempts_++;
        definition.load(gameplay_, events_, hazardInput_.automaticStageSpawns);
    } else {
        currentLevel().load(gameplay_, events_, hazardInput_.automaticStageSpawns);
    }
    if (demoMode_) demoSession_.beginLife();
    else session_.beginBoard(currentLevel().board);
    labRespawnDelay_ = 0.0;
    labPaused_ = false;
    demoSteps_ = 0;
    keys_.fill(false);
    resetPending_ = false;
    jumpPending_ = false;
    lastEvent_ = events_.back();
    const auto audioFrame = AudioFrame::observe(gameplay_);
    audio.beginStage(currentLevel().music, audioFrame);
    audio.setPaused(state_ != State::Playing || !focused_ || spritePreview_);
    audio.consume(++audioTick_, 0.0, audioFrame, events_);
}

const LevelDefinition& Application::currentLevel() const {
    if (previewStage_) return *previewStage_;
    if (demoMode_) return demoLevel_ ? levels_.at(*demoLevel_) : laboratory(lab_);
    return levels_.at(session_.levelIndex());
}

const char* Application::stageTitle() const {
    return currentLevel().name.c_str();
}

const LevelGeometry& Application::stageGeometry() const {
    return currentLevel().geometry;
}

const BarrelCourse& Application::stageBarrels() const {
    return currentLevel().barrels;
}

const CharacterCue& Application::stageCompletion() const {
    return currentLevel().completion;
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
    const auto releaseEstimate = hazardInput_.automaticSpawn ? gameplay_.barrels().releaseEstimate() : std::nullopt;
    char timing[40] = "Release disabled";
    if (releaseEstimate) {
        std::snprintf(timing, sizeof(timing), "Release in %.2fs if slot free", *releaseEstimate);
    }
    const char* labMode = labPaused_ ? "PAUSED" : sequence.completed() ? "COMPLETE" :
                          sequence.started() ? "SEQUENCE" : "PLAYING";
    char title[620];
    if (currentLevel().board == BoardType::Rivets) {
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
                      "%s | %s | %s X%.1f Y%.1f Floor %td | Remaining %zu [%s ] Armed %td"
                      " | Firefox %zu +%zu %s %s | Victory %s | %s",
                      stageTitle(), labMode, stateName(gameplay_.player().state()), feet.x, feet.y,
                      support ? support - live.platforms.data() : std::ptrdiff_t{-1}, stage.requiredRemaining(), states.c_str(),
                      stage.armed() ? static_cast<std::ptrdiff_t>(*stage.armed()) : -1,
                      gameplay_.combat().firefoxCount(), gameplay_.combat().pendingFirefoxes(),
                      !side ? "-" : *side == SpawnSide::Left ? "left" : "right", fireballLabel, moment, eventLabel);
        al_set_window_title(display, title);
        return;
    }
    if (currentLevel().board == BoardType::Elevators) {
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
                      "%s | %s | %s X%.1f Y%.1f | Ground %s Floor %td Rider %td Fall %.1f %s"
                      " | %s | D%d seed %lu Springs %zu %s | %s",
                      stageTitle(), labMode, stateName(gameplay_.player().state()), feet.x, feet.y,
                      gameplay_.player().grounded() ? "yes" : "no",
                      floor ? floor - level.platforms.data() : std::ptrdiff_t{-1},
                      ride ? static_cast<std::ptrdiff_t>(*ride) : std::ptrdiff_t{-1},
                      gameplay_.player().fallDistance(), deathName(gameplay_.player().deathCause()),
                      liftLabel, hazardInput_.difficulty, static_cast<unsigned long>(stage.springs().seed()),
                      springs.size(), springLabel, eventLabel);
        al_set_window_title(display, title);
        return;
    }
    if (currentLevel().board == BoardType::Conveyors) {
        const auto& conveyors = gameplay_.conveyors();
        const auto& level = gameplay_.geometry(stageGeometry());
        const auto* surface = gameplay_.player().grounded() ? surface_collision::supportAt(level, feet) : nullptr;
        const auto& movingLadders = conveyors.course().ladders;
        const auto ladder = gameplay_.player().activeLadder().value_or(movingLadders.empty() ? 0 : movingLadders.front().ladder);
        const auto* connection = ladder < level.ladders.size() ? &level.ladders[ladder] : nullptr;
        const auto& tubs = conveyors.tubs();
        const auto route = tubs.empty() ? -1 : static_cast<int>(tubs.front().route);
        std::snprintf(title, sizeof(title),
                      "%s | %s | %s X%.1f Y%.1f | Floor %td Belt %+.1f Walk %+.1f Xvel %+.1f"
                      " | Tub %zu route %d | L%zu %s Y%.1f | Kong %s | Oil %s | %s",
                      stageTitle(), labMode, stateName(gameplay_.player().state()), feet.x, feet.y,
                      surface ? surface - level.platforms.data() : std::ptrdiff_t{-1},
                      surface ? surface->surfaceVelocity : 0.0, gameplay_.player().walkingVelocity(), velocity.x,
                      tubs.size(), route, ladder, !connection ? "-" : connection->connected() ? "linked" : "gap",
                      connection ? connection->accessibleTopY() : 0.0,
                      !conveyors.kong() ? "-" : conveyors.kong()->beating ? "beat" : "ride",
                      oilLabel, eventLabel);
        al_set_window_title(display, title);
        return;
    }
    std::snprintf(title, sizeof(title),
                  "%s | %s | D%d oil %s | Fireballs %zu +%zu %s | Hammer %s %.1fs | %s | Fall %.1f death %s"
                  " | auto %s seed %lu | %s | %s"
                  " | %s Grounded %s Feet %.1f, %.1f Velocity %.1f, %.1f | %s %.1fs | Barrels %zu Slots %zu | %s",
                  stageTitle(), labMode, hazardInput_.difficulty, oilLabel, gameplay_.combat().fireballs().size(), gameplay_.combat().pendingFireballs(),
                  fireballLabel, !hammer.active() ? "off" :
                      hammer.pose() == HammerPose::Raised ? "raised" : "forward", hammer.remaining(),
                  eventLabel, gameplay_.player().fallDistance(), deathName(gameplay_.player().deathCause()),
                  hazardInput_.automaticSpawn ? "on" : "off", static_cast<unsigned long>(gameplay_.barrels().seed()),
                  decisionLabel, barrelLabel,
                  stateName(gameplay_.player().state()), gameplay_.player().grounded() ? "yes" : "no",
                  feet.x, feet.y, velocity.x, velocity.y,
                  gameplay_.barrels().enabled() && !emitters.empty() ? poseName(emitters.front().thrower.pose()) : "No active thrower",
                  gameplay_.barrels().enabled() && !emitters.empty() ? emitters.front().thrower.timeRemaining() : 0.0,
                  gameplay_.barrels().barrels().size(), gameplay_.barrels().occupiedSlots(), timing);
    al_set_window_title(display, title);
}

void Application::render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const {
    al_set_target_bitmap(canvas);
    const bool showingBoard = state_ == State::Playing || state_ == State::StageClear || state_ == State::GameOver;
    const bool darkBoard = showingBoard && currentLevel().environment != StageEnvironment::Girders;
    al_clear_to_color(darkBoard ? al_map_rgb(0, 0, 0) : al_map_rgb(11, 12, 24));
    if (state_ == State::MainMenu) ui::drawMainMenu(menuSelection_);
    else if (state_ == State::AudioOptions) ui::drawAudioOptions(audioSelection_, audioVolumes_, audioMuted_);
    else if (state_ == State::DemoSelect) drawDemo();
    else if (demoStageBeforePreview_) renderCinematicPreview();
    else if (state_ == State::Cinematic) renderScreen();
    else if (spritePreview_) drawSpritePreview(previewTime_, showCollision_, previewLeft_);
    else {
        renderWorld();
        ui::drawScorePopups(scorePopups_);
        if (demoMode_) drawDemo();
        else {
            ui::drawHud(session_.score(), highScore_.best(), session_.progress().cycle,
                        session_.lives(), session_.remainingBonus());
        }
        if (state_ == State::GameOver) ui::drawGameOver(session_.score(), runSetRecord_);
        else if (state_ == State::StageClear) ui::drawStageClear(session_.hasNextLevel(levels_.size()));
        else if (labPaused_ && demoPanel_ == DemoPanel::None) ui::drawPaused();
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

void Application::renderScreen() const {
    if (cinematic_->screen() == ui::CinematicScreen::Opening) {
        const auto girders = productionIndex(BoardType::Barrels);
        ui::drawOpening(*cinematic_, girders ? levels_[*girders].geometry : levels_.front().geometry,
                        demoMode_ && showCollision_);
    } else {
        auto progress = session_.progress();
        std::string_view label = currentLevel().name;
        if (demoStageBeforePreview_) {
            progress = {previewCycle_, 0, previewHeight_};
            const auto& order = ui::usBoardOrder(previewCycle_);
            const auto board = order[std::min<std::size_t>(previewHeight_, order.size() - 1)];
            if (const auto index = productionIndex(board)) label = levels_[*index].name;
            else if (board == BoardType::Conveyors) label = "Conveyor Unavailable";
        }
        ui::drawHeight(progress, label);
    }
}

void Application::renderWorld() const {
    const auto& authored = stageGeometry();
    const auto& level = gameplay_.geometry(authored);
    const auto& sequence = gameplay_.objectives().sequence();
    const bool showGuides = demoMode_ && showCollision_;
    const auto& course = stageBarrels();
    const bool mixingYard = currentLevel().environment == StageEnvironment::MixingYard;
    if (currentLevel().environment == StageEnvironment::HoistYard) {
        drawHoistYard(level, gameplay_.elevators().course());
    } else if (mixingYard) {
        drawMixingYard(level, course.oilDrums);
    } else {
        drawMovementLab(level, currentLevel().environment == StageEnvironment::Boltworks);
    }
    // Each renderer reads its own course; empty courses draw nothing.
    drawConveyors(level, gameplay_.conveyors(), showGuides, mixingYard);
    drawElevatorStage(level, gameplay_.elevators(), showGuides);
    drawRivets(gameplay_.rivets(), level, showGuides);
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
        if (const auto anchor = demoAnchor()) {
            al_draw_circle(anchor->x, anchor->y - 4, 4, al_map_rgb(96, 225, 248), 1);
        }
        for (std::size_t i = 0; i < course.oilDrums.size(); ++i) {
            const auto area = gameplay_.combat().oilFlameRegion(i);
            if (area && gameplay_.combat().oilDrums()[i].lit()) {
                al_draw_rectangle(area->x, area->y, area->x + area->width, area->y + area->height,
                                  al_map_rgb(255, 130, 160), 1);
            }
        }
    }
}
