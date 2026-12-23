#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

ENGINE_API SceneHandle Scene_Load(const char* path);
ENGINE_API void Scene_Save(SceneHandle scene, const char* path);
ENGINE_API void Scene_Unload(SceneHandle scene);
ENGINE_API EngineEntity Scene_GetRootEntity(SceneHandle scene);

#ifdef __cplusplus
}
#endif
