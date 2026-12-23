#include <Engine/Engine.h>
#include <iostream>

int main(int argc, char** argv) {
    EngineConfig config = {};
    config.windowTitle = "Game";
    config.width = 1280;
    config.height = 720;
    config.targetFPS = 60;

    if (!Engine_Init(&config)) {
        std::cerr << "Engine_Init failed\n";
        return 1;
    }

    while (Engine_IsRunning()) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
    }

    Engine_Shutdown();
    return 0;
}
