#include <Engine/Engine.h>
#include <Engine/Scripting.h>
#include <cassert>
#include <chrono>
#include <thread>

// EditorHost flow without Editor.dll (created in Phase 4): engine starts in
// editMode, script load fails gracefully, frames tick, shutdown is clean.
int main() {
    EngineConfig cfg = {"Editor", 640, 480, 60, true, true, 0};
    assert(Engine_Init(&cfg));

    bool loaded = Script_LoadAssembly("Editor.dll");
    assert(!loaded && "Editor.dll should not exist in Phase 0");

    for (int i = 0; i < 2; ++i) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
