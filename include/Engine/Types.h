#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef _WIN32
  #ifdef ENGINE_EXPORTS
    #define ENGINE_API __declspec(dllexport)
  #else
    #define ENGINE_API __declspec(dllimport)
  #endif
#else
  #define ENGINE_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Opaque handles
typedef uint64_t EngineEntity;
typedef uint64_t SceneHandle;
typedef uint64_t AssetHandle;
typedef uint64_t BodyId;
typedef uint64_t SoundHandle;
typedef uint64_t EmitterHandle;
typedef uint64_t PipelineHandle;
typedef uint64_t MaterialHandle;
typedef uint64_t TextureHandle;
typedef uint64_t MeshHandle;
typedef uint64_t ShaderHandle;

// Math types (blittable, layout-matched to C# side)
typedef struct Vec2 { float x, y; } Vec2;
typedef struct Vec3 { float x, y, z; } Vec3;
typedef struct Vec4 { float x, y, z, w; } Vec4;
typedef struct Quat { float x, y, z, w; } Quat;
typedef struct Mat4 { float m[16]; } Mat4;

typedef struct Transform2D {
    Vec2 position;
    float rotation;
    Vec2 scale;
} Transform2D;

typedef struct Transform3D {
    Vec3 position;
    Quat rotation;
    Vec3 scale;
} Transform3D;

typedef struct EngineColor { uint8_t r, g, b, a; } EngineColor;
typedef struct Rect { float x, y, w, h; } Rect;

#ifdef __cplusplus
}
#endif

// Compile-time layout verification (must match Engine/Components.cs)
#if defined(__cplusplus)
static_assert(sizeof(Vec3) == 12, "Vec3 layout changed");
static_assert(sizeof(Quat) == 16, "Quat layout changed");
static_assert(sizeof(Transform3D) == 40, "Transform3D layout changed");
static_assert(offsetof(Transform3D, position) == 0, "Transform3D.position offset");
static_assert(offsetof(Transform3D, rotation) == 12, "Transform3D.rotation offset");
static_assert(offsetof(Transform3D, scale) == 28, "Transform3D.scale offset");
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Static_assert(sizeof(Vec3) == 12, "Vec3 layout changed");
_Static_assert(sizeof(Quat) == 16, "Quat layout changed");
_Static_assert(sizeof(Transform3D) == 40, "Transform3D layout changed");
_Static_assert(offsetof(Transform3D, position) == 0, "Transform3D.position offset");
_Static_assert(offsetof(Transform3D, rotation) == 12, "Transform3D.rotation offset");
_Static_assert(offsetof(Transform3D, scale) == 28, "Transform3D.scale offset");
#endif
