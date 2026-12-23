#include <Engine/Engine.h>
#include <Engine/ECS.h>
#include <Engine/Scene.h>
#include <Engine/Render.h>
#include <Engine/Physics.h>
#include <Engine/Input.h>
#include <Engine/Audio.h>
#include <Engine/Assets.h>
#include "core/Application.h"
#include "scenes/Sandbox3DScene.h"
#include "raylib.h"

static Application* g_app = nullptr;

// C-layout transform components stored in the engine Registry.
// EngineCAPI owns these wrappers so C# blittable structs keep their exact layout
// without touching the engine's internal Spatial component.
struct ApiTransform2D { Transform2D value{}; };
struct ApiTransform3D { Transform3D value{}; };

// C handle encoding: low 32 bits = index + 1, high 32 bits = generation.
// Keeps handle 0 invalid so the first entity (index 0, gen 0) is non-zero.
static EngineEntity ToHandle(Entity e) {
    return (uint64_t(e.Generation()) << 32) | uint64_t(e.Index() + 1);
}

static Entity FromHandle(EngineEntity h) {
    if (h == 0) return Entity::Null;
    uint32_t raw = uint32_t(h & 0xffffffffu);
    if (raw == 0) return Entity::Null;
    return Entity::Make(raw - 1, uint32_t(h >> 32));
}

extern "C" {

ENGINE_API bool Engine_Init(const EngineConfig* config) {
    if (g_app) return true;

    AppConfig appConfig;
    if (config) {
        if (config->windowTitle) appConfig.title = config->windowTitle;
        if (config->width > 0) appConfig.width = config->width;
        if (config->height > 0) appConfig.height = config->height;
        if (config->targetFPS > 0) appConfig.fps = config->targetFPS;
    }

    g_app = new Application(appConfig);
    g_app->Init();

    // Preserve the original main.cpp Game::OnStart setup until project/scene
    // loading exists (Phase 1).
    g_app->GetRegistry().RegisterComponents<
        Spatial,
        Sprite,
        MeshRenderer,
        Rigidbody,
        AudioSource,
        BoxCollider,
        Camera2DComponent,
        Camera3DComponent,
        Animator2D,
        ParticleEmitter,
        Particle,
        ApiTransform2D,
        ApiTransform3D
    >();
    g_app->GetSceneManager().Push<Sandbox3DScene>(g_app->GetRegistry(), g_app->GetAssets());

    return true;
}

ENGINE_API void Engine_Shutdown() {
    if (!g_app) return;
    g_app->Shutdown();
    delete g_app;
    g_app = nullptr;
}

ENGINE_API void Engine_Tick(float deltaTime) {
    if (g_app) g_app->Tick(deltaTime);
}

ENGINE_API bool Engine_IsRunning() {
    return g_app && g_app->IsRunning();
}

ENGINE_API float Engine_GetFrameTime() {
    return g_app ? g_app->GetFrameTime() : 0.0f;
}

ENGINE_API void Engine_SetTargetFPS(int fps) {
    ::SetTargetFPS(fps);
}

// --- ECS forwarding ---

ENGINE_API EngineEntity Entity_Create() {
    if (!g_app) return 0;
    return ToHandle(g_app->GetRegistry().Create());
}

ENGINE_API void Entity_Destroy(EngineEntity entity) {
    if (!g_app) return;
    Registry& reg = g_app->GetRegistry();
    Entity e = FromHandle(entity);
    if (reg.IsAlive(e)) reg.Destroy(e);
}

ENGINE_API void* Entity_Add(EngineEntity entity, uint32_t componentTypeId) {
    if (!g_app) return nullptr;
    Registry& reg = g_app->GetRegistry();
    Entity e = FromHandle(entity);
    if (!reg.IsAlive(e)) return nullptr;
    switch (componentTypeId) {
        case COMPONENT_TRANSFORM2D: return &reg.Emplace<ApiTransform2D>(e).value;
        case COMPONENT_TRANSFORM3D: return &reg.Emplace<ApiTransform3D>(e).value;
        default: return nullptr; // Only C-layout transforms are exposed in Phase 0
    }
}

ENGINE_API void* Entity_Get(EngineEntity entity, uint32_t componentTypeId) {
    if (!g_app) return nullptr;
    Registry& reg = g_app->GetRegistry();
    Entity e = FromHandle(entity);
    switch (componentTypeId) {
        case COMPONENT_TRANSFORM2D: {
            ApiTransform2D* c = reg.TryGet<ApiTransform2D>(e);
            return c ? &c->value : nullptr;
        }
        case COMPONENT_TRANSFORM3D: {
            ApiTransform3D* c = reg.TryGet<ApiTransform3D>(e);
            return c ? &c->value : nullptr;
        }
        default: return nullptr;
    }
}

ENGINE_API bool Entity_Has(EngineEntity entity, uint32_t componentTypeId) {
    if (!g_app) return false;
    Registry& reg = g_app->GetRegistry();
    Entity e = FromHandle(entity);
    switch (componentTypeId) {
        case COMPONENT_TRANSFORM2D: return reg.Has<ApiTransform2D>(e);
        case COMPONENT_TRANSFORM3D: return reg.Has<ApiTransform3D>(e);
        default: return false;
    }
}

ENGINE_API void Entity_Remove(EngineEntity entity, uint32_t componentTypeId) {
    if (!g_app) return;
    Registry& reg = g_app->GetRegistry();
    Entity e = FromHandle(entity);
    if (!reg.IsAlive(e)) return;
    switch (componentTypeId) {
        case COMPONENT_TRANSFORM2D: if (reg.Has<ApiTransform2D>(e)) reg.Remove<ApiTransform2D>(e); break;
        case COMPONENT_TRANSFORM3D: if (reg.Has<ApiTransform3D>(e)) reg.Remove<ApiTransform3D>(e); break;
        default: break;
    }
}

// --- Scene (placeholder: engine scenes are still C++ classes; Phase 1 adds serialization) ---

ENGINE_API SceneHandle Scene_Load(const char* path) { (void)path; return 0; }
ENGINE_API void Scene_Save(SceneHandle scene, const char* path) { (void)scene; (void)path; }
ENGINE_API void Scene_Unload(SceneHandle scene) { (void)scene; }
ENGINE_API EngineEntity Scene_GetRootEntity(SceneHandle scene) { (void)scene; return 0; }

// --- Render (placeholder: rendering is driven inside Application::Tick) ---

ENGINE_API void Render_BeginFrame(EngineEntity cameraEntity) { (void)cameraEntity; }
ENGINE_API void Render_DrawMesh(MeshHandle mesh, const Transform3D* transform, MaterialHandle material) { (void)mesh; (void)transform; (void)material; }
ENGINE_API void Render_DrawSprite(TextureHandle texture, const Rect* srcRect, const EngineColor* color, const Transform2D* transform) { (void)texture; (void)srcRect; (void)color; (void)transform; }
ENGINE_API void Render_EndFrame() {}

// --- Physics (placeholder: engine uses its own physics system until Box2D/Jolt land) ---

ENGINE_API BodyId Physics_CreateBody(const BodyDesc* desc) { (void)desc; return 0; }
ENGINE_API void Physics_DestroyBody(BodyId body) { (void)body; }
ENGINE_API bool Physics_Raycast(const RaycastInput* input, RaycastOutput* output) { (void)input; if (output) *output = {}; return false; }

// --- Input (placeholder until action map exists) ---

ENGINE_API bool Input_IsActionPressed(const char* actionName) { (void)actionName; return false; }
ENGINE_API float Input_GetAxis(const char* axisName) { (void)axisName; return 0.0f; }
ENGINE_API void Input_RegisterAction(const char* actionName, int keyCode) { (void)actionName; (void)keyCode; }
ENGINE_API void Input_RegisterAxis(const char* axisName, int negativeKey, int positiveKey) { (void)axisName; (void)negativeKey; (void)positiveKey; }

// --- Audio (placeholder until AudioSystem exposes handles) ---

ENGINE_API SoundHandle Audio_Play(const char* assetPath, const Vec3* position, float volume) { (void)assetPath; (void)position; (void)volume; return 0; }
ENGINE_API void Audio_Stop(SoundHandle handle) { (void)handle; }
ENGINE_API void Audio_SetVolume(SoundHandle handle, float volume) { (void)handle; (void)volume; }

// --- Assets (placeholder until AssetManager exposes handle table) ---

ENGINE_API AssetHandle Asset_Load(AssetType type, const char* path) { (void)type; (void)path; return 0; }
ENGINE_API void Asset_Unload(AssetHandle handle) { (void)handle; }
ENGINE_API void Asset_Reload(AssetHandle handle) { (void)handle; }

}
