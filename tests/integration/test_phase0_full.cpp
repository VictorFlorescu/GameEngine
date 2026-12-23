// tests/integration/test_phase0_full.cpp
#include <Engine/Engine.h>
#include <Engine/ECS.h>
#include <Engine/Scripting.h>
#include <cassert>
#include <iostream>

int main() {
    std::cout << "=== Phase 0 Full Stack Test ===\n";

    // 1. Engine init
    EngineConfig cfg = {"Phase0Test", 640, 480, 60, false, true, 0};
    assert(Engine_Init(&cfg));
    std::cout << "[PASS] Engine_Init\n";

    // 2. ECS basic ops
    EngineEntity e = Entity_Create();
    assert(e != 0);
    std::cout << "[PASS] Entity_Create: " << e << "\n";

    // Add Transform3D (type ID 2)
    void* transformPtr = Entity_Add(e, 2);
    assert(transformPtr != nullptr);
    std::cout << "[PASS] Entity_Add Transform3D\n";

    // Get it back
    void* getPtr = Entity_Get(e, 2);
    assert(getPtr == transformPtr);
    std::cout << "[PASS] Entity_Get returns same pointer\n";

    Entity_Destroy(e);
    std::cout << "[PASS] Entity_Destroy\n";

    // Stale handle after destroy must be rejected, not alias a recycled slot
    assert(Entity_Add(e, 2) == nullptr);
    assert(Entity_Get(e, 2) == nullptr);
    assert(!Entity_Has(e, 2));
    Entity_Remove(e, 2);
    EngineEntity e2 = Entity_Create();
    assert(e2 != 0 && e2 != e);
    Entity_Destroy(e2);
    assert(Entity_Get(e2, 2) == nullptr);
    std::cout << "[PASS] Stale handles rejected\n";

    // 3. Load Game.dll
    assert(Script_LoadAssembly("Game.dll"));
    std::cout << "[PASS] Script_LoadAssembly(Game.dll)\n";

    // 4. Run 5 frames
    for (int i = 0; i < 5; ++i) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }
    std::cout << "[PASS] 5 frames with Script_Update\n";

    // 5. Cleanup
    Script_UnloadAssembly();
    Engine_Shutdown();
    std::cout << "[PASS] Cleanup\n";

    std::cout << "=== ALL TESTS PASSED ===\n";
    return 0;
}
