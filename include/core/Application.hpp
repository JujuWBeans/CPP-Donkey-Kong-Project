#pragma once

#include "gameplay/StageGameplay.hpp"
#include "levels/NewGameLevels.hpp"
#include "ui/GameSession.hpp"
#include "ui/CinematicTimeline.hpp"
#include "ui/HighScore.hpp"
#include "ui/ScorePopups.hpp"

#include <allegro5/allegro.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

class AudioDirector;
class AudioManager;

class Application {
public:
    Application();
    explicit Application(std::vector<LevelDefinition> levels);
    void run(bool selectDemo = false, std::optional<std::filesystem::path> scoreFile = std::nullopt);

private:
    enum class State { MainMenu, AudioOptions, DemoSelect, Cinematic, Playing, GameOver, StageClear, Exiting };
    enum class Lab { Movement, Conveyor, Elevator, Rivet };
    enum class DemoPanel { None, Help, Spawn, Sequences };

    void handleEvent(const ALLEGRO_EVENT& event, ALLEGRO_DISPLAY* display,
                     AudioDirector& director, AudioManager& audio);
    void update(double seconds, AudioDirector& audio);
    void startGame(AudioDirector& audio, ALLEGRO_DISPLAY* display, bool demo);
    void activateMenu(AudioDirector& audio, ALLEGRO_DISPLAY* display);
    void refreshAudioSettings(const AudioManager& audio);
    void resetStage(AudioDirector& audio);
    bool audioPaused() const;
    void beginScreen(ui::CinematicScreen screen, AudioDirector& audio);
    void advanceScreen(AudioDirector& audio);
    void completeBoard(AudioDirector& audio);
    void renderScreen() const;
    void render(ALLEGRO_DISPLAY* display, ALLEGRO_BITMAP* canvas) const;
    void renderWorld() const;
    void refreshDebugTitle(ALLEGRO_DISPLAY* display);
    const LevelDefinition& currentLevel() const;
    const char* stageTitle() const;
    const LevelGeometry& stageGeometry() const;
    const BarrelCourse& stageBarrels() const;
    const CharacterCue& stageCompletion() const;
    static const LevelDefinition& laboratory(Lab lab);
    std::optional<std::size_t> productionIndex(BoardType type) const;
    void chooseDemo(int row, AudioDirector& audio, ALLEGRO_DISPLAY* display);
    bool handleDemoKey(int key, AudioDirector& audio, ALLEGRO_DISPLAY* display);
    void drawDemo() const;
    std::optional<Point> demoAnchor() const;
    void spawnForDemo(TestObject kind, std::optional<Point> anchor, AudioDirector& audio);
    void leaveDemo();
    void startCinematicPreview(AudioDirector& audio);
    void stopCinematicPreview(AudioDirector& audio, bool returnToList);
    bool handleCinematicPreviewKey(int key, AudioDirector& audio);
    void updateCinematicPreview(double seconds, AudioDirector& audio);
    void renderCinematicPreview() const;

    std::vector<LevelDefinition> levels_;
    std::optional<ui::BoardProviders> campaign_;
    std::optional<ui::CinematicTimeline> cinematic_;
    State state_ = State::MainMenu;
    ui::GameSession session_;
    ui::GameSession demoSession_{0, true};
    ui::HighScore highScore_;
    bool runSetRecord_ = false;
    ui::ScorePopups scorePopups_;
    int menuSelection_ = 0;
    int audioSelection_ = 0;
    std::array<float, 3> audioVolumes_{};
    std::array<bool, 3> audioMuted_{};
    std::array<bool, ALLEGRO_KEY_MAX> keys_{};
    StageGameplay gameplay_;
    std::vector<GameplayEvent> events_;
    std::optional<GameplayEvent> lastEvent_;
    HazardInput hazardInput_;
    bool resetPending_ = false;
    bool labPaused_ = false;
    bool jumpPending_ = false;
    bool showCollision_ = false;
    bool spritePreview_ = false;
    bool previewPaused_ = false;
    bool focused_ = true;
    double previewTime_ = 0.0;
    bool demoMode_ = false;
    std::optional<std::size_t> demoLevel_;
    DemoPanel demoPanel_ = DemoPanel::None;
    int demoSelection_ = 0;
    int panelSelection_ = 0;
    int spawnSurface_ = -1;
    int spawnFacing_ = 1;
    bool previewLeft_ = false;
    unsigned demoSteps_ = 0;
    std::string demoStatus_;
    std::optional<StageGameplay> demoStageBeforePreview_;
    const LevelDefinition* previewStage_ = nullptr;
    unsigned cinematicPreviewTicks_ = 0;
    unsigned cinematicPreviewSteps_ = 0;
    unsigned previewHeight_ = 0;
    unsigned previewCycle_ = 1;
    int previewKongOffset_ = 0;
    bool cinematicPreviewDone_ = false;
    bool demoStageLoaded_ = false;
    Lab lab_ = Lab::Movement;
    std::uint32_t elevatorAttempts_ = 0;
    double nextDebugTitleUpdate_ = 0.0;
    double labRespawnDelay_ = 0.0;
    std::uint64_t audioTick_ = 0;
};
