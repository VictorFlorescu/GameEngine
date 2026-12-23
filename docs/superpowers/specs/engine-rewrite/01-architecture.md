# GameEngine Rewrite — Architecture

## Process Model
```
Game.exe (Host)          Editor.exe (Separate Process)
    │                          │
    ▼                          ▼
Engine.dll              Engine.dll
    │                          │
    ├── Embedded .NET 8      ├── Embedded .NET 8
    │   ├── Game.dll         │   ├── Editor.dll (Avalonia)
    │   └── (scripts)        │   └── (editor UI)
    └── Native deps          └── Native deps
        (raylib, Jolt,       (raylib, Jolt,
         Box2D, miniaudio)    Box2D, miniaudio)
```

- **Game.exe**: Thin host → loads `Engine.dll` + .NET → loads `Game.dll` → calls `Engine_Run()`
- **Editor.exe**: Loads `Engine.dll` + .NET → loads `Editor.dll` → talks via same C API
- **Hot Reload**: Editor compiles `Game.dll` → signals engine → engine unloads old assembly, loads new → calls `OnReload()`

## Engine.dll Modules (C++ Core)

| Module | Responsibility | C API |
|--------|---------------|-------|
| Core | Memory, logging, math, containers, time | `Engine_Init/Shutdown` |
| ECS | Entity/Component/System storage, queries | `Entity_Create`, `Add/Get/RemoveComponent`, `Query` |
| Scene | Scene graph, serialization, prefabs | `Scene_Load/Save` |
| Render | 2D/3D draw queues, materials, cameras | `SubmitDraw`, `Present` |
| Physics2D | Box2D wrapper | `Body_Create`, `Raycast2D` |
| Physics3D | Jolt wrapper | `Body_Create`, `Raycast3D` |
| Audio | miniaudio: streaming, spatial, mixing | `Sound_Play`, `SetVolume` |
| Input | Keyboard, mouse, gamepad, action mapping | `IsActionPressed` |
| Animation | Skeletal, sprite sheet, blend trees | `PlayAnimation` |
| Particles | GPU/CPU emitters | `Emitter_Spawn` |
| Scripting | .NET embed, marshaling, callbacks | `Script_LoadAssembly`, `Script_Update`, `Script_Reload` |
| Asset | Import pipeline, registry, hot reload | `Asset_Load`, `Asset_Reload` |

## Opaque Handles (C API)
```c
typedef uint64_t Entity;
typedef uint64_t SceneHandle;
typedef uint64_t AssetHandle;
typedef uint64_t BodyId;
typedef uint64_t SoundHandle;
typedef uint64_t EmitterHandle;
```

## Key C API Functions
```c
// Lifecycle
bool Engine_Init(EngineConfig* config);
void Engine_Shutdown();
void Engine_Tick(float dt);

// ECS
Entity Entity_Create();
void Entity_Destroy(Entity);
template<T> T* Entity_Add(Entity);
template<T> T* Entity_Get(Entity);

// Scene
SceneHandle Scene_Load(const char* path);
void Scene_Save(SceneHandle, const char* path);

// Physics (unified)
BodyId Physics_CreateBody(BodyDesc* desc);
bool Physics_Raycast(RaycastInput* in, RaycastOutput* out);

// Scripting
bool Script_LoadAssembly(const char* path);
void Script_Update(float dt);
void Script_Reload();

// Assets
AssetHandle Asset_Load(AssetType type, const char* path);
void Asset_Reload(AssetHandle);
```