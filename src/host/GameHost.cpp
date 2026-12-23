#include <Engine/Engine.h>
#include <Engine/Scripting.h>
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

    // Load scripts assembly
    if (!Script_LoadAssembly("Game.dll")) {
        std::cerr << "Script_LoadAssembly failed (continuing without scripts)\n";
    }

    // Main loop
    while (Engine_IsRunning()) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
