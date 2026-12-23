#include <Engine/Engine.h>
#include <iostream>

int main(int argc, char** argv) {
    EngineConfig config = {};
    config.windowTitle = "Editor";
    config.width = 1600;
    config.height = 900;
    config.targetFPS = 60;
    config.editMode = true;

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
