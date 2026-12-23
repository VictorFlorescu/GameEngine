# GameEngine Rewrite — Physics

## Unified Physics API (C++)
```cpp
enum class BodyType { Static, Dynamic, Kinematic };
enum class ShapeType { Box, Sphere, Capsule, ConvexHull, Mesh, Terrain };

struct BodyDesc {
    BodyType type;
    Transform transform;
    ShapeDesc shape;
    float mass = 1.0f;
    float friction = 0.5f;
    float restitution = 0.0f;
    uint32_t layer = 0;
    uint32_t mask = 0xFFFFFFFF;
};

struct RaycastInput { Vec3 origin; Vec3 dir; float maxDist; uint32_t mask; };
struct RaycastOutput { bool hit; float dist; Vec3 point; Vec3 normal; Entity entity; };
```

## Backend Selection
| Dimension | Backend | License | Reason |
|-----------|---------|---------|--------|
| 2D | Box2D v3 | MIT | Fast, deterministic, great for platformers |
| 3D | Jolt Physics | BSD-3 | Multithreaded, character controller, vehicle, soft bodies |
| Bridge | Custom `PhysicsSystem` | — | Single API, routes to 2D/3D based on component |

## Character Controllers
- **2D**: Kinematic body + custom sweep (platformer feel: slopes, one-way platforms, moving platforms)
- **3D**: Jolt `CharacterVirtual` (stairs, slopes, moving platforms, jumping)

## Physics Debug Draw
- ImGui overlay in editor viewport
- Draw: colliders, contact points, normals, AABBs, broadphase
- Toggle per-layer

## Integration Points
- ECS: `Rigidbody2D`/`Rigidbody3D` components → create/destroy physics bodies on add/remove
- Scene: Serialize `BodyDesc` → restore on load
- Scripting: `Physics.Raycast()`, `Physics.Overlap()` exposed to C#
- Animation: Root motion → apply to physics body velocity