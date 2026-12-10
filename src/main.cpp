#include <allegro5/allegro.h>

#include "core/Application.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    const std::string_view option = argc == 2 ? argv[1] : "";
    if (option == "--help") {
        std::cout << "Usage: arcade_foundation --lab\n"
                     "Production startup is unavailable in this checkout.\n"
                     "--lab opens the developer gameplay fixtures.\n";
        return EXIT_SUCCESS;
    }
    if (option != "--lab") {
        std::cerr << (argc == 1 ? "Production startup is unavailable in this checkout.\n" :
                                  "Unknown startup arguments.\n")
                  << "Run arcade_foundation --lab for the developer fixtures.\n";
        return EXIT_FAILURE;
    }
    try {
        Application app;
        app.run();
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Arcade foundation: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
