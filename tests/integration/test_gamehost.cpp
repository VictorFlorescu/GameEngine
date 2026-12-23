#include <Engine/Engine.h>
#include <Engine/Scripting.h>
#include <cassert>
#include <chrono>
#include <thread>

int main() {
    EngineConfig cfg = {"Test", 640, 480, 60, false, true, 0};
    assert(Engine_Init(&cfg));

    // Load Game.dll (built by Task 4)
    bool loaded = Script_LoadAssembly("Game.dll");
    assert(loaded && "Script_LoadAssembly failed");

    // Run 3 frames
    for (int i = 0; i < 3; ++i) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
