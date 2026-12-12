#include "app/Application.h"
#include <cstdio>

int main(int, char**) {
    ve::Application app;
    if (!app.init()) {
        std::fprintf(stderr, "Failed to initialize application.\n");
        return 1;
    }
    return app.run();
}
