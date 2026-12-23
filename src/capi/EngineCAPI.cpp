#include <Engine/Engine.h>
#include "core/Application.h"
#include "scenes/Sandbox3DScene.h"

static Application* g_app = nullptr;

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
        Particle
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

}
