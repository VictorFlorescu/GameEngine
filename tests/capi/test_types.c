#include <Engine/Types.h>
#include <Engine/Engine.h>
#include <Engine/ECS.h>
#include <Engine/Scene.h>
#include <Engine/Render.h>
#include <Engine/Physics.h>
#include <Engine/Input.h>
#include <Engine/Audio.h>
#include <Engine/Scripting.h>
#include <Engine/Assets.h>
#include <assert.h>

int main(void) {
    // Verify opaque handle sizes
    static_assert(sizeof(EngineEntity) == 8, "EngineEntity must be uint64_t");
    static_assert(sizeof(SceneHandle) == 8, "SceneHandle must be uint64_t");
    static_assert(sizeof(AssetHandle) == 8, "AssetHandle must be uint64_t");
    static_assert(sizeof(BodyId) == 8, "BodyId must be uint64_t");

    // Verify function declarations exist (compile-time check)
    EngineConfig cfg = {0};
    assert(Engine_Init(&cfg) == false || Engine_Init(&cfg) == true);
    Engine_Shutdown();
    EngineEntity e = Entity_Create();
    Entity_Destroy(e);
    SceneHandle s = Scene_Load("test.scene");
    Scene_Save(s, "out.scene");
    return 0;
}
