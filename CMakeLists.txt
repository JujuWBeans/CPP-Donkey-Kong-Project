cmake_minimum_required(VERSION 3.16)
project(ArcadeFoundation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS NO)

find_package(PkgConfig REQUIRED)
pkg_check_modules(ALLEGRO REQUIRED IMPORTED_TARGET allegro-5>=5.2 allegro_primitives-5)

add_library(arcade_gameplay STATIC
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
)
target_include_directories(arcade_gameplay PUBLIC include)

add_executable(arcade_foundation
    src/main.cpp
    src/core/Application.cpp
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
)

# On macOS Allegro's main addon starts the platform event loop before calling our main.
if(APPLE)
    pkg_check_modules(ALLEGRO_MAIN REQUIRED IMPORTED_TARGET allegro_main-5)
    target_link_libraries(arcade_foundation PRIVATE PkgConfig::ALLEGRO_MAIN)
endif()
target_link_libraries(arcade_foundation PRIVATE arcade_gameplay PkgConfig::ALLEGRO)

include(CTest)
if(BUILD_TESTING)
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
    add_executable(conveyor_tests tests/ConveyorTests.cpp)
    target_link_libraries(conveyor_tests PRIVATE arcade_gameplay)
    add_test(NAME conveyor_stage COMMAND conveyor_tests)
    add_executable(elevator_tests tests/ElevatorTests.cpp)
    target_link_libraries(elevator_tests PRIVATE arcade_gameplay)
    add_test(NAME elevator_stage COMMAND elevator_tests)
    add_executable(rivet_tests tests/RivetTests.cpp)
    target_link_libraries(rivet_tests PRIVATE arcade_gameplay)
    add_test(NAME rivet_stage COMMAND rivet_tests)
endif()
