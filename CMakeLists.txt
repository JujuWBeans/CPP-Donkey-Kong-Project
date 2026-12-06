cmake_minimum_required(VERSION 3.16)
project(ArcadeFoundation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS NO)

find_package(PkgConfig REQUIRED)
pkg_check_modules(ALLEGRO REQUIRED IMPORTED_TARGET allegro-5>=5.2 allegro_primitives-5)

add_library(player_controller STATIC src/gameplay/Player.cpp)
target_include_directories(player_controller PUBLIC include)

add_executable(arcade_foundation
    src/main.cpp
    src/core/Application.cpp
    src/gameplay/MovementLab.cpp
    src/gameplay/PlayerSprite.cpp
)

# On macOS Allegro's main addon starts the platform event loop before calling our main.
if(APPLE)
    pkg_check_modules(ALLEGRO_MAIN REQUIRED IMPORTED_TARGET allegro_main-5)
    target_link_libraries(arcade_foundation PRIVATE PkgConfig::ALLEGRO_MAIN)
endif()
target_link_libraries(arcade_foundation PRIVATE player_controller PkgConfig::ALLEGRO)

include(CTest)
if(BUILD_TESTING)
    add_executable(player_tests tests/PlayerTests.cpp)
    target_link_libraries(player_tests PRIVATE player_controller)
    add_test(NAME player_movement COMMAND player_tests)
endif()
