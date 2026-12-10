#include <allegro5/allegro.h>

#include "core/Application.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    const std::string_view option = argc == 2 ? argv[1] : "";
    if (option == "--help") {
        std::cout << "Usage: arcade_foundation [--lab]\n"
                     "New Game starts Girder Climb. Demo opens production boards and developer gameplay fixtures.\n"
                     "--lab selects Demo in the main menu.\n";
        return EXIT_SUCCESS;
    }
    if (argc != 1 && option != "--lab") {
        std::cerr << "Unknown startup arguments.\n"
                  << "Run arcade_foundation --help for launch options.\n";
        return EXIT_FAILURE;
    }
    try {
        Application app;
        app.run(option == "--lab");
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Arcade foundation: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
