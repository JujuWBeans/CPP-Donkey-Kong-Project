#include "core/Application.hpp"

#include "CinematicPreviews.hpp"
#include "ui/ArcadeUI.hpp"

#include <algorithm>
#include <array>
#include <utility>

void Application::startCinematicPreview(AudioDirector& audio) {
    if (!demoStageBeforePreview_) {
        demoStageBeforePreview_.emplace(std::move(gameplay_));
        previewPaused_ = false;
    }
    gameplay_ = StageGameplay{};
    cinematicPreviewTicks_ = 0;
    cinematicPreviewSteps_ = 0;
    cinematicPreviewDone_ = false;
    keys_.fill(false);
    jumpPending_ = false;
    audio.setPaused(audioPaused());
    if (panelSelection_ == Opening || panelSelection_ == Height) {
        beginScreen(panelSelection_ == Opening ? ui::CinematicScreen::Opening : ui::CinematicScreen::Height, audio);
        return;
    }
    state_ = State::Playing;
    if (panelSelection_ >= BarrelClear && panelSelection_ <= RivetVictory) {
        const int board = panelSelection_ - BarrelClear;
        constexpr std::array boardTypes{BoardType::Barrels, BoardType::Conveyors, BoardType::Elevators, BoardType::Rivets};
        const auto index = productionIndex(boardTypes[board]);
        previewStage_ = index ? &levels_[*index] : &laboratory(static_cast<Lab>(board));
    } else if (panelSelection_ == Reunion) {
        const auto index = productionIndex(BoardType::Rivets);
        previewStage_ = index ? &levels_[*index] : &laboratory(Lab::Rivet);
    }
    auto definition = currentLevel();
    if (panelSelection_ == ConveyorClear && definition.conveyors.kong) {
        auto& kong = *definition.conveyors.kong;
        kong.startX = std::clamp(kong.startX + previewKongOffset_, kong.minX, kong.maxX);
    }
    definition.load(gameplay_, events_, false);
    if (panelSelection_ != Death && !definition.markers.goals.empty()) {
        const auto& goal = definition.markers.goals.front();
        if (goal.supportSurface && *goal.supportSurface < definition.geometry.platforms.size()) {
            const auto& deck = definition.geometry.platforms[*goal.supportSurface];
            const double x = std::clamp(goal.region.x + goal.region.width / 2.0, deck.left.x, deck.right.x);
            gameplay_.movePlayerForTest(definition.geometry, {x, deck.heightAt(x)});
        }
    }
    audio.beginStage(Music::Silent, AudioFrame::observe(gameplay_));
    events_.clear();
    if (panelSelection_ == Death) {
        cinematicPreviewDone_ = !gameplay_.killPlayer(DeathCause::Other, events_);
    } else if (panelSelection_ == RivetVictory || panelSelection_ == Reunion) {
        auto defeat = definition.defeat;
        if (defeat && panelSelection_ == Reunion) {
            defeat->hold = 0;
            defeat->fall = 1.0 / 60.0;
            defeat->impactHold = 0;
        }
        cinematicPreviewDone_ = !defeat || !gameplay_.startRivetDefeat(*defeat, true);
    } else if (panelSelection_ == Rescue) {
        const auto actor = definition.markers.paulineAnchors.empty() ? std::nullopt : std::optional<std::size_t>{0};
        cinematicPreviewDone_ = !gameplay_.startSequence({CharacterSequenceKind::FinalRescue, 1.2, actor},
                                                        definition.barrels);
    } else {
        cinematicPreviewDone_ = !gameplay_.startSequence(definition.completion, definition.barrels);
    }
    audio.consume(++audioTick_, 0.0, AudioFrame::observe(gameplay_), events_);
}

void Application::stopCinematicPreview(AudioDirector& audio, bool returnToList) {
    gameplay_ = std::move(*demoStageBeforePreview_);
    demoStageBeforePreview_.reset();
    previewStage_ = nullptr;
    previewPaused_ = false;
    cinematic_.reset();
    state_ = State::Playing;
    demoPanel_ = returnToList ? DemoPanel::Sequences : DemoPanel::None;
    keys_.fill(false);
    audio.beginStage(currentLevel().music, {});
    audio.setPaused(audioPaused());
    if (!audioPaused()) audio.consume(++audioTick_, 0.0, AudioFrame::observe(gameplay_), {});
}

bool Application::handleCinematicPreviewKey(int key, AudioDirector& audio) {
    if (key == ALLEGRO_KEY_V) stopCinematicPreview(audio, true);
    else if (key == ALLEGRO_KEY_ESCAPE) stopCinematicPreview(audio, false);
    else if (key == ALLEGRO_KEY_R) startCinematicPreview(audio);
    else if (key == ALLEGRO_KEY_F3) showCollision_ = !showCollision_;
    else if (key == ALLEGRO_KEY_P) {
        previewPaused_ = !previewPaused_;
        cinematicPreviewSteps_ = 0;
    } else if (key == ALLEGRO_KEY_F5 && previewPaused_) ++cinematicPreviewSteps_;
    return true;
}

void Application::updateCinematicPreview(double seconds, AudioDirector& audio) {
    if (cinematicPreviewDone_) return;
    if (previewPaused_) {
        if (cinematicPreviewSteps_ == 0) return;
        --cinematicPreviewSteps_;
    }
    ++cinematicPreviewTicks_;
    if (cinematic_) {
        advanceScreen(audio);
        cinematicPreviewDone_ = cinematic_->finished();
        return;
    }
    events_.clear();
    gameplay_.update(stageGeometry(), stageBarrels(), {}, {0, 1, false, false}, seconds, events_,
        panelSelection_ == Death ? StageTickMode::Active : StageTickMode::Presentation, true);
    audio.consume(++audioTick_, seconds, AudioFrame::observe(gameplay_), events_);
    cinematicPreviewDone_ = std::any_of(events_.begin(), events_.end(), [](const GameplayEvent& event) {
        return event.type == GameplayEventType::PlayerDeathAnimationCompleted ||
               event.type == GameplayEventType::CharacterSequenceCompleted;
    });
}

void Application::renderCinematicPreview() const {
    std::string_view phase = "HEIGHT RECORD";
    std::optional<Point> kong;
    std::optional<Point> mario;
    std::optional<Point> pauline;
    if (cinematic_) {
        renderScreen();
        if (cinematic_->screen() == ui::CinematicScreen::Opening) {
            const auto frame = cinematic_->opening();
            constexpr std::array phases{"ARRIVAL", "SIDE LADDER", "TRANSFER", "RELEASE", "REVEAL"};
            phase = phases[static_cast<std::size_t>(frame.phase)];
            kong = frame.kong;
            pauline = frame.pauline;
        }
    } else {
        renderWorld();
        const auto& objectives = gameplay_.objectives();
        const auto& sequence = objectives.sequence();
        phase = panelSelection_ == Death ? "MARIO DEATH" : "REACTION";
        if (const auto defeat = sequence.defeatPhase()) {
            constexpr std::array phases{"HOLD", "COLLAPSE AND FALL", "IMPACT", "REUNION"};
            phase = phases[static_cast<std::size_t>(*defeat)];
        } else if (sequence.carriedFeet(0)) phase = "ESCAPE";
        else if (sequence.rescueSignal()) phase = "RESCUE SIGNAL";
        kong = sequence.throwerFeet(0);
        if (!kong && !stageBarrels().throwers.empty()) kong = stageBarrels().throwers.front().feet;
        if (!kong && gameplay_.rivets().kong()) kong = gameplay_.rivets().kong()->feet;
        mario = sequence.reunionPlayerFeet().value_or(gameplay_.player().feet());
        if (!objectives.actors().empty()) {
            pauline = sequence.carriedFeet(0).value_or(
                sequence.reunionActorFeet(0).value_or(objectives.actors().front().feet()));
        }
    }
    const std::string label = std::string(phase) + (cinematicPreviewDone_ ? " END" : "");
    ui::drawCinematicDebug(label, cinematicPreviewTicks_, previewPaused_,
                          showCollision_ ? kong : std::nullopt, showCollision_ ? mario : std::nullopt,
                          showCollision_ ? pauline : std::nullopt);
}
