#include "audio/AudioDirector.hpp"
#include "gameplay/ConveyorLab.hpp"
#include "levels/NewGameLevels.hpp"
#include "ui/CinematicTimeline.hpp"
#include "ui/GameSession.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr double tick = 1.0 / 60.0;
using Event = GameplayEventType;
using Board = BoardType;

void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

bool same(Point a, Point b) {
    return std::abs(a.x - b.x) < 0.00001 && std::abs(a.y - b.y) < 0.00001;
}

void openingAndHeightTimelines() {
    using namespace ui;
    CinematicTimeline timeline(CinematicScreen::Opening);
    const auto initial = timeline.opening();
    check(timeline.ticks() == 0 && initial.phase == OpeningPhase::Arrival && initial.carried,
          "new opening starts with the arrival pose");
    std::array<bool, 5> phases{};
    std::array<int, 3> effects{};
    std::array<double, 6> previous{};
    bool staggered = false;
    while (!timeline.finished()) {
        if (const auto cue = timeline.advance()) ++effects[static_cast<std::size_t>(*cue)];
        const auto frame = timeline.opening();
        phases[static_cast<std::size_t>(frame.phase)] = true;
        if (frame.carried) {
            check(same(frame.pauline, {frame.kong.x + 8, frame.kong.y - 13}), "the carried pose follows Kong");
        }
        for (std::size_t i = 0; i < previous.size(); ++i) {
            const auto fraction = timeline.girderSettle(i, previous.size());
            check(fraction >= previous[i] && fraction <= 1.0, "girders settle monotonically");
            previous[i] = fraction;
        }
        staggered = staggered || (previous[1] > 0 && previous[0] == 0);
    }
    check(std::all_of(phases.begin(), phases.end(), [](bool seen) { return seen; }) && staggered &&
          std::all_of(previous.begin(), previous.end(), [](double value) { return value == 1; }),
          "all five phases and the staggered girder release are represented");
    check(effects == std::array<int, 3>{5, 1, 1} && timeline.ticks() == 306 && !timeline.advance() &&
          timeline.ticks() == 306, "finish holds and every opening effect has a fixed trigger");
    timeline = CinematicTimeline(CinematicScreen::Opening);
    check(same(timeline.opening().kong, initial.kong), "replay restores the opening state");
    timeline = CinematicTimeline(CinematicScreen::Height);
    for (unsigned i = 0; i < 108; ++i) {
        check(!timeline.finished() && !timeline.advance(), "height runs independently without opening effects");
    }
    check(timeline.finished() && timeline.ticks() == 108, "height hands off at the fixed duration");
}

void campaignUsesIdentitiesAndPreservesRetries() {
    using namespace ui;
    const std::array<std::vector<Board>, 6> expected{{
        {Board::Barrels, Board::Rivets},
        {Board::Barrels, Board::Elevators, Board::Rivets},
        {Board::Barrels, Board::Conveyors, Board::Elevators, Board::Rivets},
        {Board::Barrels, Board::Conveyors, Board::Barrels, Board::Elevators, Board::Rivets},
        {Board::Barrels, Board::Conveyors, Board::Barrels, Board::Elevators, Board::Barrels, Board::Rivets},
        {Board::Barrels, Board::Conveyors, Board::Barrels, Board::Elevators, Board::Barrels, Board::Rivets}
    }};
    const BoardProviders providers{7, 3, 11, 5};
    GameSession session;
    session.reset(providers);
    std::size_t arrivals = 0;
    for (unsigned cycle = 1; cycle <= expected.size(); ++cycle) {
        for (unsigned slot = 0; slot < expected[cycle - 1].size(); ++slot) {
            const auto progress = session.progress();
            const auto provider = providers[static_cast<std::size_t>(expected[cycle - 1][slot])];
            check(session.levelIndex() == provider && progress.cycle == cycle && progress.slot == slot &&
                  progress.boardsAdvanced == arrivals && progress.heightIndex() == std::min<std::size_t>(arrivals, 5),
                  "provider order, cycle and height follow separate coordinator values");
            check(session.advanceLevel(providers), "campaign continues automatically after each cleared board");
            ++arrivals;
        }
    }
    session.reset(providers);
    check(session.advanceLevel(providers) && session.levelIndex() == 5 && session.progress().heightIndex() == 1,
          "the first campaign clear leads to rivets at the second display height");
    session.consume({Event::PlayerDeathStarted});
    session.beginLife();
    check(session.lives() == 2 && session.levelIndex() == 5 && session.progress().slot == 1 &&
          session.progress().heightIndex() == 1, "same-board retry preserves height, slot and spent life");
    check(session.advanceLevel(providers) && session.levelIndex() == 7 && session.progress().cycle == 2,
          "first rivet victory starts cycle two without resetting the height");
    auto available = providers;
    available[static_cast<std::size_t>(Board::Conveyors)].reset();
    session.reset(available);
    for (int i = 0; i < 6; ++i) check(session.advanceLevel(available), "missing provider does not block the campaign");
    check(session.progress().cycle == 3 && session.progress().slot == 2 && session.levelIndex() == 11,
          "missing conveyor is skipped without substituting a lab");
}

void checkDeparture(const LevelDefinition& board, Point kong) {
    StageGameplay stage;
    std::vector<GameplayEvent> events;
    board.load(stage, events);
    const auto mario = stage.player().feet();
    const auto geometry = stage.geometry(board.geometry);
    check(stage.startSequence(board.completion, board.barrels), "shared play path starts the authored completion");
    const auto& sequence = stage.objectives().sequence();
    check(sequence.throwerFeet(0) && same(*sequence.throwerFeet(0), kong), "first cinematic frame uses the live Kong origin");
    bool joined = false;
    bool parted = false;
    bool carried = false;
    events.clear();
    for (int i = 0; i < 240; ++i) {
        stage.update(board.geometry, board.barrels, {1, -1, true}, {}, tick, events);
        joined |= sequence.rescueSignal() == RescueSignal::Joined;
        parted |= sequence.rescueSignal() == RescueSignal::Parted;
        carried |= sequence.carriedFeet(0).has_value();
    }
    check(joined && parted && carried, "the ordinary sequence includes rescue, separation and escape");
    check(events.size() == 1 && events.front().type == Event::CharacterSequenceCompleted &&
          same(stage.player().feet(), mario) && stage.barrels().occupiedSlots() == 0 &&
          stage.elevators().springs().springs().empty(), "input, new hazard activity and duplicate completions are suspended");
    const auto& current = stage.geometry(board.geometry);
    for (std::size_t i = 0; i < geometry.platforms.size(); ++i) {
        check(same(geometry.platforms[i].left, current.platforms[i].left), "ordinary clear freezes moving supports");
    }
}

void ordinaryBoardsUseTheirOwnAnchors() {
    for (const auto& board : newGameLevels()) {
        if (board.board == Board::Barrels) checkDeparture(board, board.barrels.throwers.front().feet);
        if (board.board == Board::Elevators) checkDeparture(board, board.elevators.kong->feet);
        if (board.board == Board::Conveyors) {
            const auto& placement = *board.conveyors.kong;
            checkDeparture(board, {placement.startX, board.geometry.platforms[placement.platform].heightAt(placement.startX)});
        }
    }
    const auto& lab = conveyorLab();
    LevelDefinition conveyor;
    conveyor.geometry = lab.geometry;
    conveyor.barrels = lab.barrels;
    conveyor.conveyors = lab.conveyors;
    conveyor.markers = lab.markers;
    conveyor.completion = lab.departure;
    auto& kong = *conveyor.conveyors.kong;
    for (const double x : {kong.minX, kong.maxX}) {
        kong.startX = x;
        checkDeparture(conveyor, {x, conveyor.geometry.platforms[kong.platform].heightAt(x)});
    }

    StageGameplay stage;
    std::vector<GameplayEvent> events;
    kong.startX = (kong.minX + kong.maxX) / 2.0;
    conveyor.load(stage, events);
    const auto authored = stage.conveyors().kong()->feet;
    for (int i = 0; i < 30; ++i) stage.update(conveyor.geometry, conveyor.barrels, {}, {}, tick, events);
    const auto live = stage.conveyors().kong()->feet;
    check(!same(live, authored), "fixture moves the conveyor actor before the trigger");
    check(stage.startSequence(conveyor.completion, conveyor.barrels) &&
          same(*stage.objectives().sequence().throwerFeet(0), live),
          "conveyor departure captures the current runtime position");
}

class AudioLog : public AudioOutput {
public:
    void play(SoundEffect effect) override { effects.push_back(effect); }
    void selectMusic(Music music) override { tracks.push_back(music); }
    void clearEffects() override {}
    void setPaused(bool) override {}
    std::vector<SoundEffect> effects;
    std::vector<Music> tracks;
};

void audioUsesScreenAndSequenceEdges() {
    AudioLog log;
    AudioDirector audio(log);
    audio.showScreen(AudioScreen::Opening);
    audio.playOpeningEffect(SoundEffect::Step);
    audio.showScreen(AudioScreen::Introduction);
    audio.playOpeningEffect(SoundEffect::Step);
    audio.beginStage(Music::Girders, {});
    AudioFrame frame;
    frame.hammer = true;
    audio.consume(1, tick, frame, {});
    frame.sequence = CharacterSequenceKind::KongDeparture;
    frame.rescueSignal = RescueSignal::Joined;
    audio.consume(2, tick, frame, {});
    audio.consume(3, tick, frame, {});
    frame.rescueSignal = RescueSignal::Parted;
    audio.consume(4, tick, frame, {});
    audio.consume(5, tick, frame, {});
    check(log.tracks == std::vector<Music>{Music::Opening, Music::Silent, Music::Introduction,
          Music::Silent, Music::Girders, Music::Hammer, Music::StageClear},
          "screen music hands off to stage and a completion interrupts the hammer loop");
    check(log.effects == std::vector<SoundEffect>{SoundEffect::Step, SoundEffect::Clearance, SoundEffect::KongThud},
          "effects trigger once per screen or visual cue without a playing audio backend");
}
} // namespace

int main() {
    try {
        openingAndHeightTimelines();
        campaignUsesIdentitiesAndPreservesRetries();
        ordinaryBoardsUseTheirOwnAnchors();
        audioUsesScreenAndSequenceEdges();
        std::cout << "Cinematic timeline, campaign, completion and audio checks passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
