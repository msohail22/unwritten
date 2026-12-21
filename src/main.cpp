#include "app/app.hpp"

#include <SDL3/SDL_main.h>

using namespace uw;

int main(int argc, char** argv) {
    App app{};
    if (!app.boot(argc, argv)) {
        return 1;
    }
    app.run();
    app.shutdown();
    return 0;
}
