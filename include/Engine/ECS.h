#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

ENGINE_API EngineEntity Entity_Create();
ENGINE_API void Entity_Destroy(EngineEntity entity);
ENGINE_API void* Entity_Add(EngineEntity entity, uint32_t componentTypeId);
ENGINE_API void* Entity_Get(EngineEntity entity, uint32_t componentTypeId);
ENGINE_API bool Entity_Has(EngineEntity entity, uint32_t componentTypeId);
ENGINE_API void Entity_Remove(EngineEntity entity, uint32_t componentTypeId);

// Component type IDs (must match C# ScriptingApi)
#define COMPONENT_TRANSFORM2D 1
#define COMPONENT_TRANSFORM3D 2
#define COMPONENT_SPRITE 3
#define COMPONENT_RIGIDBODY2D 4
#define COMPONENT_RIGIDBODY3D 5
#define COMPONENT_BOXCOLLIDER2D 6
#define COMPONENT_BOXCOLLIDER3D 7
#define COMPONENT_CAMERA2D 8
#define COMPONENT_CAMERA3D 9
#define COMPONENT_MESHRENDERER 10
#define COMPONENT_AUDIOSOURCE 11
#define COMPONENT_ANIMATOR2D 12
#define COMPONENT_PARTICLEEMITTER 13

#ifdef __cplusplus
}
#endif
