#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EngineConfig {
    const char* windowTitle;
    int width;
    int height;
    int targetFPS;
    bool editMode;
    bool vsync;
    int msaaSamples;
} EngineConfig;

ENGINE_API bool Engine_Init(const EngineConfig* config);
ENGINE_API void Engine_Shutdown();
ENGINE_API void Engine_Tick(float deltaTime);
ENGINE_API bool Engine_IsRunning();
ENGINE_API float Engine_GetFrameTime();
ENGINE_API void Engine_SetTargetFPS(int fps);

#ifdef __cplusplus
}
#endif
