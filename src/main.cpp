#include <allegro5/allegro.h>

#include "core/Application.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>

int main(int, char**) {
    try {
        Application app;
        app.run();
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Arcade foundation: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
