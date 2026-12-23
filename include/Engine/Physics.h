#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum EngineBodyType { BodyType_Static = 0, BodyType_Dynamic = 1, BodyType_Kinematic = 2 } EngineBodyType;
typedef struct BodyDesc { EngineBodyType type; Transform3D transform; /* shape desc */ float mass; float friction; float restitution; uint32_t layer; uint32_t mask; } BodyDesc;
typedef struct RaycastInput { Vec3 origin; Vec3 dir; float maxDist; uint32_t mask; } RaycastInput;
typedef struct RaycastOutput { bool hit; float dist; Vec3 point; Vec3 normal; EngineEntity entity; } RaycastOutput;

ENGINE_API BodyId Physics_CreateBody(const BodyDesc* desc);
ENGINE_API void Physics_DestroyBody(BodyId body);
ENGINE_API bool Physics_Raycast(const RaycastInput* input, RaycastOutput* output);

#ifdef __cplusplus
}
#endif
