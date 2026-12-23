#include <Engine/Engine.h>
#include <Engine/Scripting.h>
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

    // Editor.dll will be created in Phase 4
    if (!Script_LoadAssembly("Editor.dll")) {
        std::cerr << "Script_LoadAssembly failed (Editor.dll not built yet)\n";
    }

    while (Engine_IsRunning()) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
