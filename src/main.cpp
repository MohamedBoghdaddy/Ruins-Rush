#include "core/Application.h"
#include <iostream>
using namespace std;

int main() {
    std::cout << "===== TempleRun3D =====" << std::endl;

    Application app;
    if (!app.initialize(1920, 1080, "TempleRun3D")) {
        std::cerr << "Failed to initialize application" << std::endl;
        return -1;
    }

    app.run();
    app.shutdown();

    std::cout << "Application closed successfully" << std::endl;
    return 0;
}
