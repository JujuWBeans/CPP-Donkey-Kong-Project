cmake_minimum_required(VERSION 3.16)
project(ArcadeFoundation LANGUAGES CXX)

find_package(PkgConfig REQUIRED)
pkg_check_modules(ALLEGRO REQUIRED IMPORTED_TARGET allegro-5>=5.2 allegro_primitives-5)

add_executable(arcade_foundation
    src/main.cpp
    src/core/Application.cpp
)
set_target_properties(arcade_foundation PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
target_include_directories(arcade_foundation PRIVATE include)

# On macOS Allegro's main addon starts the platform event loop before calling our main.
if(APPLE)
    pkg_check_modules(ALLEGRO_MAIN REQUIRED IMPORTED_TARGET allegro_main-5)
    target_link_libraries(arcade_foundation PRIVATE PkgConfig::ALLEGRO_MAIN)
endif()
target_link_libraries(arcade_foundation PRIVATE PkgConfig::ALLEGRO)
