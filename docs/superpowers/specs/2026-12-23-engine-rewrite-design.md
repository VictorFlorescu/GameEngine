# GameEngine Rewrite — Design Document

**Date:** 2026-12-23
**Commit Baseline:** `a2a3421`
**Status:** Draft — awaiting approval

---

## 1. Intent & Why

Build a **commercial-grade game engine** capable of shipping 2D/3D games on Windows (later Linux/macOS/consoles), with:
- **C++ core** for performance-critical systems (rendering, physics, ECS, audio)
- **C# scripting** via embedded .NET 8 for gameplay logic
- **Avalonia editor** for visual scene editing, asset management, debugging
- **Hot reload** of C# scripts (deferred)
- **Physics**: Jolt (3D) + Box2D (2D)

**Target:** Solo developer shipping multiple commercial games. Engine must be maintainable, extensible, and not require engine recompilation for game logic changes.

---

## 2. Goals / Non-Goals / Anti-Goals

### Goals
| Goal | Success Metric |
|------|----------------|
| Engine as loadable DLL (`Engine.dll`) | Game exe links only Engine.dll + .NET runtime |
| C# scripts compile to `Game.dll`, loaded by engine | Zero C++ recompile for gameplay changes |
| Avalonia editor runs standalone, edits scenes | Drag-drop entities, edit components, save `.scene` |
| Jolt + Box2D integrated behind unified Physics API | Same raycast/query code works 2D/3D |
| Asset pipeline: import → runtime format | Textures → GPU, Models → mesh buffers, Audio → streams |
| Scene serialization (binary + text) | Fast load, diffable text for git |
| Headless test runner | CI runs physics/logic tests without GPU |

### Non-Goals (v1)
- Linux/macOS editor (Windows only)
- Console targets
- Visual scripting (nodes)
- Networking/multiplayer
- Asset store / marketplace
- Custom shader graph (code-only shaders)

### Anti-Goals (would make project fail)
- Writing own UI framework (use Avalonia)
- Writing own physics (use Jolt/Box2D)
- Writing own C# binder (use .NET embedding API)
- Supporting multiple scripting languages
- Premature optimization (SIMD, job system) before profiling

---

## 3. Constraints

| Constraint | Impact |
|------------|--------|
| Solo dev | Architecture must minimize context switching; clear module boundaries |
| Windows first | Can use Win32 for windowing initially; abstract behind interface |
| .NET 8 embedding | Requires `nethost` / `hostfxr` API; AOT compilation for shipping |
| Existing C++ codebase | ECS, SceneManager, Application, 7 systems — wrap, don't rewrite |
| Commercial games | No GPL dependencies; MIT/BSD/zlib only |
| 60 FPS minimum | Frame budget ~16ms; systems must be cache-friendly |

---

## 4. Architecture Overview

```
┌─────────────────────────────────────────────────────────────────┐
│                      Game.exe (Host)                            │
│  ┌─────────────┐  ┌─────────────────────────────────────────┐  │
│  │  Engine.dll │  │           Embedded .NET 8               │  │
│  │  (C++ Core) │◄─►│  ┌─────────────┐  ┌─────────────────┐  │  │
│  └──────▲──────┘  │  │  Game.dll   │  │  Editor.dll     │  │  │
│         │         │  │  (Scripts)  │  │  (Avalonia UI)  │  │  │
│         │ C API   │  └─────────────┘  └─────────────────┘  │  │
│         │         └─────────────────────────────────────────┘  │
└─────────│───────────────────────────────────────────────────────┘
          │
          ▼
┌─────────────────────────────────────────────────────────────────┐
│                    Native Dependencies                          │
│  raylib  │  Jolt Physics  │  Box2D  │  miniaudio  │  imgui     │
└─────────────────────────────────────────────────────────────────┘
```

### Process Model
- **Game.exe**: Thin host → loads `Engine.dll` + initializes .NET runtime → loads `Game.dll` (compiled scripts) → calls `Engine_Run()`
- **Editor.exe**: Separate process → loads `Engine.dll` + .NET → loads `Editor.dll` (Avalonia) → talks to engine via same C API
- **Hot Reload**: Editor compiles `Game.dll` → signals engine → engine unloads old assembly, loads new → calls `OnReload()` on scripts

---

## 5. Module Breakdown

### 5.1 Engine.dll (C++ Core)

| Module | Responsibility | Public API |
|--------|---------------|------------|
| **Core** | Memory, logging, math, containers, time | `Engine_Init()`, `Engine_Shutdown()` |
| **ECS** | Entity/Component/System storage, queries | `Entity CreateEntity()`, `void AddComponent()` |
| **Scene** | Scene graph, serialization, prefab system | `SceneHandle LoadScene(path)`, `SaveScene()` |
| **Render** | 2D/3D draw queues, materials, cameras, lights | `SubmitDraw(cmd)`, `Present()` |
| **Physics2D** | Box2D wrapper: bodies, colliders, queries | `BodyId CreateBody()`, `Raycast2D()` |
| **Physics3D** | Jolt wrapper: bodies, shapes, queries | `BodyId CreateBody()`, `Raycast3D()` |
| **Audio** | miniaudio: streaming, spatial, mixing | `SoundHandle Play(sound, pos)` |
| **Input** | Keyboard, mouse, gamepad, action mapping | `bool IsActionPressed(name)` |
| **Animation** | Skeletal, sprite sheet, blend trees | `PlayAnimation(entity, clip)` |
| **Particles** | GPU/CPU emitters, forces, trails | `EmitterHandle Spawn(prefab)` |
| **Scripting** | .NET embed: assembly load, marshal, callbacks | `LoadAssembly(path)`, `CallUpdate(dt)` |
| **Asset** | Import pipeline, runtime registry, hot reload | `AssetHandle Load(type, path)` |

**C API Surface** (exposed to .NET):
```c
// Opaque handles
typedef uint64_t Entity;
typedef uint64_t SceneHandle;
typedef uint64_t AssetHandle;
typedef uint64_t BodyId;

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

### 5.2 Game.dll (C# Scripts)

```
Game.dll
├── Components (plain structs, [Component] attribute)
│   ├── Transform2D / Transform3D
│   ├── SpriteRenderer
│   ├── Rigidbody2D / Rigidbody3D
│   ├── Camera
│   ├── AudioSource
│   ├── Animator
│   └── Custom user components
├── Systems (classes inheriting ScriptSystem)
│   ├── PlayerControllerSystem
│   ├── EnemyAISystem
│   ├── GameplayManager
│   └── Custom user systems
├── Scene Hooks
│   ├── OnSceneLoad(SceneHandle)
│   ├── OnSceneUnload(SceneHandle)
│   └── OnHotReload()
└── Entry Point
    └── [EngineEntry] class Game : IGame { void Initialize(); void Update(float dt); void Shutdown(); }
```

**Marshaling Strategy:**
- Blittable structs (Transform, Rigidbody) → direct memory copy
- Strings/arrays → pinned GCHandle + native wrapper
- Delegates → function pointers via `Marshal.GetFunctionPointerForDelegate`

### 5.3 Editor.dll (Avalonia)

```
Editor.dll (Avalonia MVVM)
├── Views
│   ├── SceneView (viewport with gizmos)
│   ├── HierarchyView (entity tree)
│   ├── InspectorView (component editors)
│   ├── AssetBrowserView
│   ├── ConsoleView (logs, script errors)
│   └── DebugView (profiler, physics viz)
├── ViewModels
│   ├── SceneViewModel (selection, undo/redo)
│   ├── EntityViewModel (component list)
│   ├── AssetViewModel (import settings)
│   └── ProjectViewModel (settings, build)
├── Commands
│   ├── CreateEntity, DeleteEntity, DuplicateEntity
│   ├── AddComponent, RemoveComponent
│   ├── SaveScene, LoadScene, NewScene
│   ├── BuildGame, RunGame, HotReloadScripts
│   └── ImportAsset, ReimportAsset
└── Services
    ├── EngineHost (P/Invoke to Engine.dll)
    ├── ProjectService (serialization, .geproj format)
    ├── AssetPipeline (import queue, background workers)
    └── BuildService (MSBuild → Game.dll + publish)
```

**Editor-Engine Communication:**
- Same C API as Game.exe
- Editor runs engine in **edit mode** (no game Update, only Scene/Asset/Render)
- Viewport renders via `Engine_RenderFrame()` to shared texture (D3D11 interop or CPU copy)

---

## 6. Data Formats

### 6.1 Scene Format (`.scene` — binary + JSON sidecar)
```json
{
  "version": 2,
  "entities": [
    {
      "id": 42,
      "name": "Player",
      "components": {
        "Transform3D": { "position": [0,1,0], "rotation": [0,0,0,1], "scale": [1,1,1] },
        "MeshRenderer": { "mesh": "assets/models/player.glb", "material": "assets/mats/player.mat" },
        "Rigidbody3D": { "mass": 80, "bodyType": "Dynamic", "collider": "Capsule" },
        "PlayerController": { "moveSpeed": 5, "jumpForce": 12 }
      },
      "children": [43, 44]
    }
  ]
}
```
Binary blob: flat component arrays for fast load. JSON for git diff/human edit.

### 6.2 Project Format (`.geproj`)
```json
{
  "name": "MyGame",
  "version": "1.0.0",
  "engineVersion": "0.2.0",
  "startScene": "scenes/main.scene",
  "scripts": "Scripts/Game.csproj",
  "layers": ["Default", "Player", "Enemy", "UI"],
  "physics": { "gravity3D": [0,-9.81,0], "gravity2D": [0,-9.81] },
  "render": { "shadows": true, "msaa": 4 }
}
```

### 6.3 Asset Metadata (`.asset.json` per file)
```json
{
  "guid": "a1b2c3d4...",
  "type": "Texture2D",
  "importSettings": {
    "format": "BC7",
    "mipmaps": true,
    "srgb": true,
    "maxSize": 2048
  },
  "dependencies": [],
  "hash": "sha256:..."
}
```

---

## 7. Physics Integration

### 7.1 Unified Physics API (C++)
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

### 7.2 Backend Selection
| Dimension | Backend | Reason |
|-----------|---------|--------|
| 2D | Box2D v3 (header-only, MIT) | Fast, deterministic, great for platformers |
| 3D | Jolt Physics (BSD-3) | Multithreaded, character controller, vehicle, soft bodies |
| Bridge | Custom `PhysicsSystem` | Single API, routes to 2D/3D based on component |

### 7.3 Character Controllers
- **2D**: Kinematic body + custom sweep (platformer feel)
- **3D**: Jolt `CharacterVirtual` (stairs, slopes, moving platforms)

---

## 8. Rendering Architecture

### 8.1 Abstraction Layer (Backend-Agnostic)
```
RenderSystem
├── DrawList (sorted by pipeline, material, depth)
├── PipelineCache (PSO management)
├── ResourcePool (buffers, textures, samplers)
└── Backend (raylib for now; Vulkan/DX12 later)
```

### 8.2 Draw Submission (Immediate-Mode Style)
```cpp
// In ScriptSystem or RenderSystem
Renderer.BeginFrame(camera);
Renderer.DrawMesh(mesh, transform, material);
Renderer.DrawSprite(texture, rect, color, transform);
Renderer.DrawLine(start, end, color);
Renderer.EndFrame();
```

### 8.3 Shaders
- **Format**: `.hlsl` (compiled to DXBC/SPIRV at build)
- **Built-in**: PBR, Unlit, Sprite, Particle, Debug
- **Custom**: Drop `.hlsl` in `Assets/Shaders/`, reference by name in Material

---

## 9. Scripting — Embedded .NET 8 Details

### 9.1 Hosting Model
```cpp
// Engine startup
hostfxr_initialize_for_runtime_config(L"Engine.runtimeconfig.json", ...);
hostfxr_get_runtime_delegate(..., hdt_load_assembly_and_get_function_pointer, ...);

// Load Game.dll
load_assembly_and_get_function_pointer(L"Game.dll", "Game.EngineEntry", "Initialize", ...);
load_assembly_and_get_function_pointer(L"Game.dll", "Game.EngineEntry", "Update", ...);
load_assembly_and_get_function_pointer(L"Game.dll", "Game.EngineEntry", "Shutdown", ...);
```

### 9.2 Marshaling Layer (C++ → C#)
```csharp
// Native interop
internal static class Native {
    [DllImport("Engine.dll")] public static extern Entity Entity_Create();
    [DllImport("Engine.dll")] public static extern Transform3D* Entity_GetTransform(Entity e);
    [DllImport("Engine.dll")] public static extern void Physics_Raycast3D(RaycastInput* input, RaycastOutput* output);
}

// High-level wrapper
public static class Engine {
    public static Entity CreateEntity() => Native.Entity_Create();
    public static ref Transform3D GetTransform(Entity e) => ref Unsafe.AsRef<Transform3D>(Native.Entity_GetTransform(e));
    public static bool Raycast(Ray ray, float maxDist, out Hit hit) { ... }
}
```

### 9.3 Hot Reload (Deferred)
1. Editor detects script change → `dotnet build Game.csproj`
2. Editor calls `Engine_ScriptReload()` via C API
3. Engine:
   - Calls `OnBeforeReload()` on all active scripts
   - Unloads `AssemblyLoadContext` for `Game.dll`
   - Loads new `Game.dll` into new `AssemblyLoadContext`
   - Re-creates script system instances
   - Calls `OnAfterReload()` with entity mapping

---

## 10. Asset Pipeline

### 10.1 Import Process (Background)
```
Source Asset (.png, .fbx, .wav, .glsl)
       │
       ▼
AssetImporter (per type)
       │
       ▼
Intermediate Format (textures→KTX2, meshes→custom binary, audio→Ogg/Opus)
       │
       ▼
AssetDatabase (SQLite: guid → metadata + hash)
       │
       ▼
Runtime Package (.gepak — mounted at runtime)
```

### 10.2 Importers
| Type | Tool | Output |
|------|------|--------|
| Texture | `ktx` / `basisu` | KTX2 (BC7/ASTC), mipmaps |
| Model | `assimp` + custom | Vertex/index buffers, morph targets, skeletons |
| Audio | `miniaudio` / `opusenc` | Ogg Opus (streaming), PCM (SFX) |
| Shader | `dxc` | DXIL + SPIRV, reflection JSON |
| Font | `stb_truetype` | SDF atlas + metadata |

### 10.3 Asset Registry (Runtime)
```cpp
AssetHandle Load(AssetType type, const char* path);  // Returns immediately if cached
void Reload(AssetHandle);  // Hot reload: swap GPU resource, notify users
```

---

## 11. Build & Deployment

### 11.1 Development Build
```
Game.exe (thin host)
Engine.dll
Game.dll (scripts)
dotnet/ (shared framework)
assets/ (loose files for iteration)
```

### 11.2 Shipping Build (AOT)
```
Game.exe (thin host, native AOT)
Engine.dll
Game.dll (AOT compiled via `dotnet publish -r win-x64 --self-contained`)
assets.gepak (encrypted, single file)
```

### 11.3 Editor Build
```
Editor.exe (Avalonia, self-contained)
Engine.dll
Editor.dll
dotnet/
```

---

## 12. Project Structure (Post-Rewrite)

```
GameEngine/
├── src/
│   ├── engine/              # Engine.dll (C++)
│   │   ├── core/            # Memory, math, logging, containers
│   │   ├── ecs/             # Registry, Entity, ComponentStore, Query
│   │   ├── scene/           # SceneManager, Scene, Prefab, Serialization
│   │   ├── render/          # RenderSystem, Pipeline, Resources, Shaders
│   │   ├── physics2d/       # Box2D wrapper
│   │   ├── physics3d/       # Jolt wrapper
│   │   ├── audio/           # miniaudio wrapper
│   │   ├── input/           # Action map, devices
│   │   ├── animation/       # Skeletal, sprite, blend tree
│   │   ├── particles/       # GPU/CPU emitters
│   │   ├── scripting/       # .NET embed, marshaling, hot reload
│   │   ├── assets/          # AssetManager, Importers, Package
│   │   └── public/          # C API headers (Engine.h)
│   ├── editor/              # Editor.dll (C# Avalonia)
│   │   ├── Views/
│   │   ├── ViewModels/
│   │   ├── Commands/
│   │   ├── Services/
│   │   └── Converters/
│   ├── host/                # Game.exe / Editor.exe entry points
│   └── scripting-api/       # Game.dll C# wrapper (Engine.csproj)
├── thirdparty/
│   ├── raylib/
│   ├── jolt/
│   ├── box2d/
│   ├── miniaudio/
│   ├── imgui/
│   ├── assimp/
│   ├── ktx/
│   └── dxc/
├── tools/
│   ├── AssetPacker/         # Creates .gepak
│   ├── ShaderCompiler/      # HLSL → DXIL/SPIRV
│   └── SceneConverter/      # Binary ↔ JSON
├── runtime/
│   ├── Engine.runtimeconfig.json
│   └── dotnet/              # Bundled .NET (shipping)
├── docs/
├── tests/
│   ├── engine/              # C++ unit tests (Catch2)
│   ├── physics/             # Determinism tests
│   └── scripting/           # C# integration tests
└── CMakeLists.txt
```

---

## 13. Phased Implementation Plan

### Phase 0: Foundation (Weeks 1-2)
- [ ] CMake: split into `Engine.dll` + `Game.exe` + `Editor.exe`
- [ ] C API surface in `include/Engine/` (opaque handles, no C++ types)
- [ ] Embed .NET 8 host (`nethost` + `hostfxr`)
- [ ] Basic marshaling: Entity, Transform, primitive components
- [ ] Smoke test: `Game.dll` with empty `Update(dt)` runs

### Phase 1: Core Systems Port (Weeks 3-6)
- [ ] ECS → C API (Create/Destroy, Add/Get/Remove component, Query)
- [ ] Scene → C API (Load/Save, entity hierarchy, prefabs)
- [ ] Render → C API (DrawMesh, DrawSprite, Camera, Material)
- [ ] Input → C API (Action map, IsPressed, GetAxis)
- [ ] Audio → C API (Play, Stop, SetVolume, Spatial)
- [ ] Asset → C API (Load, Reload, Watch for changes)

### Phase 2: Physics Integration (Weeks 7-9)
- [ ] Box2D v3 wrapper (2D bodies, colliders, queries, contacts)
- [ ] Jolt wrapper (3D bodies, shapes, character controller, raycasts)
- [ ] Unified Physics C API (BodyDesc, Raycast, Overlap)
- [ ] Physics debugging draw (ImGui → Editor viewport)

### Phase 3: Animation & Particles (Weeks 10-11)
- [ ] Skeletal animation (glTF import, blend tree, IK)
- [ ] Sprite animation (atlas, frame rate, events)
- [ ] Particle system (GPU compute emitters, forces, trails)

### Phase 4: Editor MVP (Weeks 12-16)
- [ ] Avalonia project setup + Engine.dll P/Invoke
- [ ] SceneView (viewport, gizmos, camera controls)
- [ ] Hierarchy + Inspector (component editing, undo/redo)
- [ ] Asset Browser (import, preview, drag-drop to scene)
- [ ] Project settings + Build/Run buttons
- [ ] Console + Log view
- [ ] Scene save/load → `.scene` format

### Phase 5: Scripting Polish (Weeks 17-18)
- [ ] Component attributes (`[Component]`, `[SerializeField]`)
- [ ] System base class (`ScriptSystem`, `OnUpdate`, `Query`)
- [ ] Hot reload: AssemblyLoadContext swap, state preservation
- [ ] Debug: breakpoints, watch, call stack (via .NET debugging API)

### Phase 6: Asset Pipeline (Weeks 19-21)
- [ ] Background import queue (thread pool)
- [ ] Texture → KTX2 (BC7/ASTC), Model → custom binary, Audio → Opus
- [ ] AssetDatabase (SQLite, guid-based, dependency tracking)
- [ ] `.gepak` packer + runtime mount
- [ ] Shader compiler (HLSL → DXIL/SPIRV + reflection)

### Phase 7: Shipping & Polish (Weeks 22-24)
- [ ] AOT publishing pipeline (`dotnet publish --self-contained`)
- [ ] Profiler integration (Tracy / custom)
- [ ] Crash reporter (minidump + upload)
- [ ] Documentation + samples (2D platformer, 3D FPS)
- [ ] CI: Windows build, test, package

---

## 14. Risk Register

| Risk | Likelihood | Impact | Mitigation |
|------|------------|--------|------------|
| .NET embedding API changes | Low | High | Pin .NET 8 LTS; abstract behind `ScriptingHost` interface |
| Jolt/Box2D API mismatch | Medium | Medium | Thin wrapper; integration tests for each feature |
| Avalonia rendering in engine viewport | Medium | High | Prototype D3D11 interop in Phase 0; fallback: CPU copy |
| Hot reload state corruption | High | High | Explicit `OnBeforeReload`/`OnAfterReload`; serialization round-trip test |
| Solo dev burnout | High | Fatal | Time-box phases; ship playable demo every 4 weeks |
| C++/C# marshaling perf | Medium | Medium | Blittable structs; batch calls; profile before optimize |

---

## 15. Approval

**Review this document. Respond with:**
- `approved` — I'll write the implementation plan (invoke `superpowers:writing-plans`)
- `changes: <specific feedback>` — I'll update and re-send
- `split: <topic>` — Break off a sub-design (e.g., "physics only")

Once approved, this doc is committed to `docs/superpowers/specs/2026-12-23-engine-rewrite-design.md` and becomes the source of truth.