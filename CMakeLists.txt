cmake_minimum_required(VERSION 3.16)
project(ArcadeFoundation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS NO)

option(ARCADE_WARNINGS "Enable additional warnings for project targets" OFF)
set(ARCADE_SANITIZERS "" CACHE STRING "Comma-separated development sanitizers, such as address,undefined")
if(ARCADE_WARNINGS AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()
if(ARCADE_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        message(FATAL_ERROR "ARCADE_SANITIZERS requires a GCC or Clang toolchain")
    endif()
    include(CheckCXXSourceCompiles)
    include(CMakePushCheckState)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=${ARCADE_SANITIZERS}")
    set(CMAKE_REQUIRED_LINK_OPTIONS "-fsanitize=${ARCADE_SANITIZERS}")
    unset(ARCADE_SANITIZERS_SUPPORTED CACHE)
    check_cxx_source_compiles("int main() { return 0; }" ARCADE_SANITIZERS_SUPPORTED)
    cmake_pop_check_state()
    if(NOT ARCADE_SANITIZERS_SUPPORTED)
        message(FATAL_ERROR "Compiler or runtime cannot link the requested sanitizers: ${ARCADE_SANITIZERS}")
    endif()
    add_compile_options("-fsanitize=${ARCADE_SANITIZERS}" -fno-omit-frame-pointer)
    add_link_options("-fsanitize=${ARCADE_SANITIZERS}")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(ALLEGRO REQUIRED IMPORTED_TARGET allegro-5>=5.2 allegro_primitives-5)
pkg_check_modules(ALLEGRO_AUDIO REQUIRED IMPORTED_TARGET allegro_audio-5 allegro_acodec-5)

add_library(arcade_gameplay STATIC
    src/levels/ConveyorBoard.cpp
    src/levels/ElevatorBoard.cpp
    src/levels/RivetBoard.cpp
    src/levels/GirderStage.cpp
    src/levels/NewGameLevels.cpp
    src/gameplay/Barrel.cpp
    src/gameplay/BarrelHazards.cpp
    src/gameplay/BarrelSteering.cpp
    src/gameplay/BarrelThrower.cpp
    src/gameplay/ConveyorStage.cpp
    src/gameplay/ConveyorLabLayout.cpp
    src/gameplay/ElevatorStage.cpp
    src/gameplay/ElevatorLabLayout.cpp
    src/gameplay/Fireball.cpp
    src/gameplay/Hammer.cpp
    src/gameplay/HitboxCollision.cpp
    src/gameplay/MovementLabLayout.cpp
    src/gameplay/OilDrum.cpp
    src/gameplay/Player.cpp
    src/gameplay/RivetStage.cpp
    src/gameplay/RivetLabLayout.cpp
    src/gameplay/SurfaceCollision.cpp
    src/gameplay/SpringHazards.cpp
    src/gameplay/StageCombat.cpp
    src/gameplay/StageGameplay.cpp
    src/gameplay/StageObjectives.cpp
    src/gameplay/StageValidation.cpp
    src/ui/CinematicTimeline.cpp
    src/ui/GameSession.cpp
    src/ui/HighScore.cpp
)
target_include_directories(arcade_gameplay PUBLIC include)

add_library(arcade_audio_cues STATIC src/audio/AudioDirector.cpp)
target_link_libraries(arcade_audio_cues PUBLIC arcade_gameplay)

add_library(arcade_audio STATIC src/audio/AudioManager.cpp)
target_link_libraries(arcade_audio PUBLIC arcade_audio_cues PRIVATE PkgConfig::ALLEGRO_AUDIO)

add_executable(arcade_foundation
    src/main.cpp
    src/core/Application.cpp
    src/core/CinematicPreviews.cpp
    src/core/DeveloperDemo.cpp
    src/gameplay/CombatSprites.cpp
    src/gameplay/ConveyorSprites.cpp
    src/gameplay/ElevatorSprites.cpp
    src/gameplay/HazardSprites.cpp
    src/gameplay/ObjectiveSprites.cpp
    src/gameplay/MovementLab.cpp
    src/gameplay/PlayerSprite.cpp
    src/gameplay/RivetSprites.cpp
    src/gameplay/SpritePreview.cpp
    src/ui/PlatformRenderer.cpp
    src/ui/ArcadeUI.cpp
)

# On macOS Allegro's main addon starts the platform event loop before calling our main.
if(APPLE)
    pkg_check_modules(ALLEGRO_MAIN REQUIRED IMPORTED_TARGET allegro_main-5)
    target_link_libraries(arcade_foundation PRIVATE PkgConfig::ALLEGRO_MAIN)
endif()
target_link_libraries(arcade_foundation PRIVATE arcade_audio PkgConfig::ALLEGRO)

set(ARCADE_RUNTIME_DIR "${CMAKE_CURRENT_BINARY_DIR}")
if(CMAKE_CONFIGURATION_TYPES)
    string(APPEND ARCADE_RUNTIME_DIR "/$<CONFIG>")
endif()
set_target_properties(arcade_foundation PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${ARCADE_RUNTIME_DIR}")
add_custom_target(arcade_audio_assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio"
            "${ARCADE_RUNTIME_DIR}/assets/audio"
    VERBATIM
)
add_dependencies(arcade_foundation arcade_audio_assets)

include(CTest)
if(BUILD_TESTING)
    add_executable(score_popup_tests tests/ScorePopupTests.cpp)
    target_link_libraries(score_popup_tests PRIVATE arcade_gameplay)
    add_test(NAME score_popups COMMAND score_popup_tests)
    add_executable(new_game_levels_tests tests/NewGameLevelsTests.cpp)
    target_link_libraries(new_game_levels_tests PRIVATE arcade_gameplay)
    add_test(NAME new_game_levels COMMAND new_game_levels_tests)
    add_executable(girder_stage_tests tests/GirderStageTests.cpp)
    target_link_libraries(girder_stage_tests PRIVATE arcade_gameplay)
    add_test(NAME girder_stage COMMAND girder_stage_tests)
    add_executable(ui_session_tests tests/UISessionTests.cpp)
    target_link_libraries(ui_session_tests PRIVATE arcade_gameplay)
    add_test(NAME ui_session COMMAND ui_session_tests)
    add_executable(run_scoring_tests tests/RunScoringTests.cpp)
    target_link_libraries(run_scoring_tests PRIVATE arcade_gameplay)
    add_test(NAME run_scoring COMMAND run_scoring_tests)
    add_executable(high_score_tests tests/HighScoreTests.cpp)
    target_link_libraries(high_score_tests PRIVATE arcade_gameplay)
    add_test(NAME high_score COMMAND high_score_tests)
    add_test(NAME lab_help COMMAND arcade_foundation --help)
    set_tests_properties(lab_help PROPERTIES PASS_REGULAR_EXPRESSION "developer gameplay fixtures")
    add_executable(player_tests tests/PlayerTests.cpp)
    target_link_libraries(player_tests PRIVATE arcade_gameplay)
    add_test(NAME player_movement COMMAND player_tests)
    add_executable(barrel_tests tests/BarrelTests.cpp)
    target_link_libraries(barrel_tests PRIVATE arcade_gameplay)
    add_test(NAME barrel_hazards COMMAND barrel_tests)
    add_executable(combat_tests tests/CombatTests.cpp)
    target_link_libraries(combat_tests PRIVATE arcade_gameplay)
    add_test(NAME stage_combat COMMAND combat_tests)
    add_executable(stage_integration_tests tests/StageIntegrationTests.cpp)
    target_link_libraries(stage_integration_tests PRIVATE arcade_gameplay)
    add_test(NAME stage_integration COMMAND stage_integration_tests)
    add_executable(stage_lifecycle_tests tests/StageLifecycleTests.cpp)
    target_link_libraries(stage_lifecycle_tests PRIVATE arcade_audio_cues)
    add_test(NAME stage_lifecycle COMMAND stage_lifecycle_tests)
    add_executable(cinematic_tests tests/CinematicTests.cpp)
    target_link_libraries(cinematic_tests PRIVATE arcade_audio_cues)
    add_test(NAME cinematics COMMAND cinematic_tests)
    add_executable(conveyor_tests tests/ConveyorTests.cpp)
    target_link_libraries(conveyor_tests PRIVATE arcade_gameplay)
    add_test(NAME conveyor_stage COMMAND conveyor_tests)
    add_executable(conveyor_board_tests tests/ConveyorBoardTests.cpp)
    target_link_libraries(conveyor_board_tests PRIVATE arcade_gameplay)
    add_test(NAME conveyor_board COMMAND conveyor_board_tests)
    add_executable(elevator_tests tests/ElevatorTests.cpp)
    target_link_libraries(elevator_tests PRIVATE arcade_gameplay)
    add_test(NAME elevator_stage COMMAND elevator_tests)
    add_executable(elevator_board_tests tests/ElevatorBoardTests.cpp)
    target_link_libraries(elevator_board_tests PRIVATE arcade_gameplay)
    add_test(NAME elevator_board COMMAND elevator_board_tests)
    add_executable(rivet_tests tests/RivetTests.cpp)
    target_link_libraries(rivet_tests PRIVATE arcade_gameplay)
    add_test(NAME rivet_stage COMMAND rivet_tests)
    add_executable(rivet_board_tests tests/RivetBoardTests.cpp)
    target_link_libraries(rivet_board_tests PRIVATE arcade_gameplay)
    add_test(NAME rivet_board COMMAND rivet_board_tests)
    add_executable(developer_tools_tests tests/DeveloperToolsTests.cpp)
    target_link_libraries(developer_tools_tests PRIVATE arcade_gameplay)
    add_test(NAME developer_tools COMMAND developer_tools_tests)
    add_executable(audio_cue_tests tests/AudioCueTests.cpp)
    target_link_libraries(audio_cue_tests PRIVATE arcade_audio_cues)
    add_test(NAME audio_cues COMMAND audio_cue_tests)
    add_executable(audio_manager_tests tests/AudioManagerTests.cpp)
    target_link_libraries(audio_manager_tests PRIVATE arcade_audio PkgConfig::ALLEGRO_AUDIO)
    if(APPLE)
        target_link_libraries(audio_manager_tests PRIVATE PkgConfig::ALLEGRO_MAIN)
    endif()
    add_dependencies(audio_manager_tests arcade_audio_assets)
    add_test(NAME audio_manager_silent COMMAND audio_manager_tests)
endif()
