# Phase 0: Foundation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Split the monolithic executable into `Engine.dll` + `Game.exe` + `Editor.exe`, establish C API surface in `include/Engine/`, embed .NET 8 host (`nethost` + `hostfxr`), and implement basic marshaling for Entity/Transform — proving the architecture with a smoke test where `Game.dll` (C#) runs an empty `Update(dt)`.

**Architecture:** C++ core as shared library (`Engine.dll`) exposing opaque-handle C API. Thin C++ host (`Game.exe`) loads Engine.dll, initializes embedded .NET 8 runtime, loads `Game.dll` (compiled C# scripts), and calls into it each frame. Editor follows same pattern. CMake produces three targets.

**Tech Stack:** CMake 3.16+, C++20, MSVC (Windows), .NET 8 SDK (embedding API: `nethost`, `hostfxr`), raylib 5.0 (existing), future: Box2D, Jolt, Avalonia.

**Spec:** `docs/superpowers/specs/engine-rewrite/01-architecture.md` (modules, C API, process model), `02-scripting.md` (hosting model, marshaling), `00-overview.md` (goals, constraints)

## Global Constraints
- C++20, MSVC on Windows (Phase 0 target)
- .NET 8 LTS (8.0.x) — pin exact version in `Engine.runtimeconfig.json`
- MIT/BSD/zlib dependencies only
- Opaque handles in C API: `typedef uint64_t Entity;` — no C++ types across boundary
- Existing `src/` code wraps into Engine.dll; no logic rewrite yet
- 60 FPS budget (16ms) — Phase 0 just proves plumbing

## Review Focus
1. **C API handle lifetime** — caller must not use `Entity` after `Entity_Destroy`; test: use-after-free detection (ASan)
2. **.NET runtime init failure** — missing `dotnet` runtime on target machine; test: graceful error message, non-zero exit
3. **Assembly load failure** — `Game.dll` missing/corrupt; test: clear error log, engine continues in "no scripts" mode
4. **Marshaling alignment** — `Transform3D` struct layout mismatch between C++ and C#; test: `sizeof(Transform3D)` equality assert
5. **Hot reload not implemented yet** — `Script_Reload()` returns `false` with "not implemented"; test: call returns false, no crash

---

### Task 1: CMake Restructure — Engine.dll + Game.exe + Editor.exe Targets

**Files:**
- Modify: `CMakeLists.txt`
- Create: `cmake/EngineTargets.cmake`
- Create: `cmake/DotNetEmbedding.cmake`
- Test: `tests/cmake/test_targets.cmake` (CMake script test)

**Interfaces:**
- Consumes: existing `src/` sources, `thirdparty/raylib-5.0`, `thirdparty/imgui-docking`, `thirdparty/rlImGui`
- Produces: three targets — `Engine` (SHARED), `GameHost` (EXECUTABLE), `EditorHost` (EXECUTABLE); `Engine` exports C API from `include/Engine/`

- [ ] **Step 1: Write failing CMake test**

```cmake
# tests/cmake/test_targets.cmake
cmake_minimum_required(VERSION 3.16)
project(TestTargets)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/EngineTargets.cmake)
# Verify targets exist
if(NOT TARGET Engine)
  message(FATAL_ERROR "Engine target not found")
endif()
if(NOT TARGET GameHost)
  message(FATAL_ERROR "GameHost target not found")
endif()
if(NOT TARGET EditorHost)
  message(FATAL_ERROR "EditorHost target not found")
endif()
# Verify Engine is SHARED
get_target_property(engine_type Engine TYPE)
if(NOT engine_type STREQUAL "SHARED_LIBRARY")
  message(FATAL_ERROR "Engine is not SHARED_LIBRARY: ${engine_type}")
endif()
message(STATUS "All targets verified")
```

- [ ] **Step 2: Run test to verify it fails**

Run: `cmake -S tests/cmake -B tests/cmake/build && cmake --build tests/cmake/build`
Expected: FAIL — targets don't exist yet

- [ ] **Step 3: Restructure `CMakeLists.txt`**

Replace monolithic `add_executable(mygame ...)` with:
```cmake
# Engine.dll (shared library)
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/ecs/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/scene/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/systems/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/assets/*.cpp"
)
add_library(Engine SHARED ${ENGINE_SOURCES})
target_include_directories(Engine PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/nlohmann"
)
target_link_libraries(Engine PRIVATE raylib_static imgui rlimgui)
target_compile_definitions(Engine PRIVATE ENGINE_EXPORTS)
set_target_properties(Engine PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  POSITION_INDEPENDENT_CODE ON
)

# GameHost.exe (thin host)
add_executable(GameHost src/host/GameHost.cpp)
target_link_libraries(GameHost PRIVATE Engine)
target_compile_definitions(GameHost PRIVATE ENGINE_IMPORTS)

# EditorHost.exe (thin host)
add_executable(EditorHost src/host/EditorHost.cpp)
target_link_libraries(EditorHost PRIVATE Engine)
target_compile_definitions(EditorHost PRIVATE ENGINE_IMPORTS)

# Install Engine headers
install(DIRECTORY include/Engine/ DESTINATION include/Engine)
install(TARGETS Engine LIBRARY DESTINATION bin)
install(TARGETS GameHost EditorHost RUNTIME DESTINATION bin)
```

Create `src/host/GameHost.cpp` and `src/host/EditorHost.cpp` as minimal stubs (Step 4).

Move `src/main.cpp` → `src/host/GameHost.cpp` (rename `main` → `GameHostMain` temporarily).

- [ ] **Step 4: Create minimal host stubs**

```cpp
// src/host/GameHost.cpp
#include <Engine/Engine.h>
#include <Engine/Scripting.h>
#include <iostream>

int main(int argc, char** argv) {
    EngineConfig config = {};
    config.windowTitle = "Game";
    config.width = 1280;
    config.height = 720;
    config.targetFPS = 60;

    if (!Engine_Init(&config)) {
        std::cerr << "Engine_Init failed\n";
        return 1;
    }

    // Load scripts assembly
    if (!Script_LoadAssembly("Game.dll")) {
        std::cerr << "Script_LoadAssembly failed (continuing without scripts)\n";
    }

    // Main loop
    while (Engine_IsRunning()) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
```

```cpp
// src/host/EditorHost.cpp
#include <Engine/Engine.h>
#include <Engine/Scripting.h>
#include <iostream>

int main(int argc, char** argv) {
    EngineConfig config = {};
    config.windowTitle = "Editor";
    config.width = 1600;
    config.height = 900;
    config.targetFPS = 60;
    config.editMode = true;

    if (!Engine_Init(&config)) {
        std::cerr << "Engine_Init failed\n";
        return 1;
    }

    if (!Script_LoadAssembly("Editor.dll")) {
        std::cerr << "Script_LoadAssembly failed (Editor.dll)\n";
    }

    while (Engine_IsRunning()) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
```

- [ ] **Step 5: Run CMake test to verify targets exist**

Run: `cmake -S tests/cmake -B tests/cmake/build && cmake --build tests/cmake/build`
Expected: PASS — all three targets configured, Engine is SHARED_LIBRARY

- [ ] **Step 6: Build and run GameHost (smoke test)**

Run: `cmake --build build --target GameHost && build/bin/Debug/GameHost.exe`
Expected: Window opens, runs at 60 FPS, closes cleanly (no scripts yet)

- [ ] **Step 7: Commit**

```bash
git add CMakeLists.txt cmake/ src/host/ tests/cmake/
git commit -m "cmake: split into Engine.dll + GameHost.exe + EditorHost.exe"
```

---

### Task 2: C API Surface — Opaque Handles + Core Function Declarations

**Files:**
- Create: `include/Engine/Engine.h`
- Create: `include/Engine/ECS.h`
- Create: `include/Engine/Scene.h`
- Create: `include/Engine/Render.h`
- Create: `include/Engine/Physics.h`
- Create: `include/Engine/Input.h`
- Create: `include/Engine/Audio.h`
- Create: `include/Engine/Scripting.h`
- Create: `include/Engine/Assets.h`
- Create: `include/Engine/Types.h` (common types: Vec2, Vec3, Quat, Transform, Color, etc.)
- Modify: `src/core/Application.h` → wrap existing methods for C API
- Test: `tests/capi/test_types.c` (compile-only test)

**Interfaces:**
- Consumes: existing `Application`, `Registry`, `SceneManager`, system classes
- Produces: C API headers with opaque handles, `extern "C"` functions, `ENGINE_API` macro for dllimport/dllexport

- [ ] **Step 1: Write failing compile test**

```c
// tests/capi/test_types.c
#include <Engine/Types.h>
#include <Engine/Engine.h>
#include <Engine/ECS.h>
#include <Engine/Scene.h>
#include <Engine/Render.h>
#include <Engine/Physics.h>
#include <Engine/Input.h>
#include <Engine/Audio.h>
#include <Engine/Scripting.h>
#include <Engine/Assets.h>
#include <assert.h>

int main() {
    // Verify opaque handle sizes
    static_assert(sizeof(Entity) == 8, "Entity must be uint64_t");
    static_assert(sizeof(SceneHandle) == 8, "SceneHandle must be uint64_t");
    static_assert(sizeof(AssetHandle) == 8, "AssetHandle must be uint64_t");
    static_assert(sizeof(BodyId) == 8, "BodyId must be uint64_t");

    // Verify function declarations exist (compile-time check)
    EngineConfig cfg = {0};
    assert(Engine_Init(&cfg) == false || Engine_Init(&cfg) == true);
    Engine_Shutdown();
    Entity e = Entity_Create();
    Entity_Destroy(e);
    SceneHandle s = Scene_Load("test.scene");
    Scene_Save(s, "out.scene");
    return 0;
}
```

- [ ] **Step 2: Run compile test to verify it fails**

Run: `cl tests/capi/test_types.c /I include /c /Fo tests/capi/test_types.obj`
Expected: FAIL — headers don't exist

- [ ] **Step 3: Create `include/Engine/Types.h`**

```c
#pragma once
#include <stdint.h>
#include <stdbool.h>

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
typedef uint64_t Entity;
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

// Math types (match C++ exactly for blittable marshaling)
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

typedef struct Color { uint8_t r, g, b, a; } Color;
typedef struct Rect { float x, y, w, h; } Rect;

#ifdef __cplusplus
}
#endif
```

- [ ] **Step 4: Create `include/Engine/Engine.h`**

```c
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
```

- [ ] **Step 5: Create remaining C API headers (ECS.h, Scene.h, Render.h, Physics.h, Input.h, Audio.h, Scripting.h, Assets.h)**

Each follows pattern: opaque handles + `ENGINE_API` functions. Key signatures:

```c
// ECS.h
ENGINE_API Entity Entity_Create();
ENGINE_API void Entity_Destroy(Entity entity);
ENGINE_API void* Entity_Add(Entity entity, uint32_t componentTypeId);
ENGINE_API void* Entity_Get(Entity entity, uint32_t componentTypeId);
ENGINE_API bool Entity_Has(Entity entity, uint32_t componentTypeId);
ENGINE_API void Entity_Remove(Entity entity, uint32_t componentTypeId);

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

// Scene.h
ENGINE_API SceneHandle Scene_Load(const char* path);
ENGINE_API void Scene_Save(SceneHandle scene, const char* path);
ENGINE_API void Scene_Unload(SceneHandle scene);
ENGINE_API Entity Scene_GetRootEntity(SceneHandle scene);

// Render.h
ENGINE_API void Render_BeginFrame(uint64_t cameraEntity);
ENGINE_API void Render_DrawMesh(MeshHandle mesh, const Transform3D* transform, MaterialHandle material);
ENGINE_API void Render_DrawSprite(TextureHandle texture, const Rect* srcRect, const Color* color, const Transform2D* transform);
ENGINE_API void Render_EndFrame();

// Physics.h
typedef enum BodyType { BodyType_Static = 0, BodyType_Dynamic = 1, BodyType_Kinematic = 2 } BodyType;
typedef struct BodyDesc { BodyType type; Transform3D transform; /* shape desc */ float mass; float friction; float restitution; uint32_t layer; uint32_t mask; } BodyDesc;
typedef struct RaycastInput { Vec3 origin; Vec3 dir; float maxDist; uint32_t mask; } RaycastInput;
typedef struct RaycastOutput { bool hit; float dist; Vec3 point; Vec3 normal; Entity entity; } RaycastOutput;

ENGINE_API BodyId Physics_CreateBody(const BodyDesc* desc);
ENGINE_API void Physics_DestroyBody(BodyId body);
ENGINE_API bool Physics_Raycast(const RaycastInput* input, RaycastOutput* output);

// Input.h
ENGINE_API bool Input_IsActionPressed(const char* actionName);
ENGINE_API float Input_GetAxis(const char* axisName);
ENGINE_API void Input_RegisterAction(const char* actionName, int keyCode);
ENGINE_API void Input_RegisterAxis(const char* axisName, int negativeKey, int positiveKey);

// Audio.h
ENGINE_API SoundHandle Audio_Play(const char* assetPath, const Vec3* position, float volume);
ENGINE_API void Audio_Stop(SoundHandle handle);
ENGINE_API void Audio_SetVolume(SoundHandle handle, float volume);

// Scripting.h
ENGINE_API bool Script_LoadAssembly(const char* path);
ENGINE_API void Script_UnloadAssembly();
ENGINE_API void Script_Update(float deltaTime);
ENGINE_API bool Script_Reload();

// Assets.h
typedef enum AssetType { AssetType_Texture, AssetType_Mesh, AssetType_Audio, AssetType_Shader, AssetType_Material, AssetType_Prefab, AssetType_Scene } AssetType;
ENGINE_API AssetHandle Asset_Load(AssetType type, const char* path);
ENGINE_API void Asset_Unload(AssetHandle handle);
ENGINE_API void Asset_Reload(AssetHandle handle);
```

- [ ] **Step 6: Implement C API wrappers in `src/core/Application.cpp` (and new `src/capi/` files)**

Create `src/capi/EngineCAPI.cpp` that forwards to `Application` singleton:
```cpp
#include <Engine/Engine.h>
#include <Engine/ECS.h>
#include <core/Application.h>

extern "C" {

ENGINE_API bool Engine_Init(const EngineConfig* config) {
    Application::AppConfig appConfig;
    appConfig.title = config->windowTitle;
    appConfig.width = config->width;
    appConfig.height = config->height;
    appConfig.fps = config->targetFPS;
    Application::Get().Init(appConfig);
    return true;
}

ENGINE_API void Engine_Shutdown() { Application::Get().Shutdown(); }
ENGINE_API void Engine_Tick(float dt) { Application::Get().Tick(dt); }
ENGINE_API bool Engine_IsRunning() { return Application::Get().IsRunning(); }
ENGINE_API float Engine_GetFrameTime() { return Application::Get().GetFrameTime(); }

// ECS forwarding
ENGINE_API Entity Entity_Create() { return Application::Get().GetRegistry().Create(); }
ENGINE_API void Entity_Destroy(Entity e) { Application::Get().GetRegistry().Destroy(e); }
ENGINE_API void* Entity_Add(Entity e, uint32_t typeId) {
    // Switch on typeId, call Registry::Emplace<T>()
    // Return pointer to component
}
ENGINE_API void* Entity_Get(Entity e, uint32_t typeId) {
    // Switch on typeId, call Registry::TryGet<T>()
}
}
```

- [ ] **Step 7: Run compile test**

Run: `cl tests/capi/test_types.c /I include /c /Fo tests/capi/test_types.obj`
Expected: PASS — all headers compile, function signatures match

- [ ] **Step 8: Build Engine.dll and verify exports**

Run: `cmake --build build --target Engine && dumpbin /exports build/bin/Debug/Engine.dll`
Expected: PASS — all `ENGINE_API` functions listed

- [ ] **Step 9: Commit**

```bash
git add include/Engine/ src/capi/ tests/capi/
git commit -m "capi: add Engine.h, ECS.h, Scene.h, Render.h, Physics.h, Input.h, Audio.h, Scripting.h, Assets.h, Types.h"
```

---

### Task 3: Embed .NET 8 Host — nethost + hostfxr Initialization

**Files:**
- Create: `src/scripting/DotNetHost.h`
- Create: `src/scripting/DotNetHost.cpp`
- Create: `src/scripting/AssemblyLoadContext.h`
- Create: `src/scripting/AssemblyLoadContext.cpp`
- Create: `runtime/Engine.runtimeconfig.json`
- Create: `runtime/Engine.deps.json` (minimal)
- Modify: `CMakeLists.txt` — link `nethost` library, copy .NET runtime files
- Test: `tests/scripting/test_dnethost.cpp`

**Interfaces:**
- Consumes: .NET 8 SDK installed on build machine (`nethost.lib`, `hostfxr.h`)
- Produces: `DotNetHost` class managing `hostfxr` initialization, assembly loading, function pointer retrieval

- [ ] **Step 1: Write failing test**

```cpp
// tests/scripting/test_dnethost.cpp
#include <scripting/DotNetHost.h>
#include <cassert>

int main() {
    DotNetHost host;
    bool ok = host.Initialize(L"runtime/Engine.runtimeconfig.json");
    assert(ok && "DotNetHost::Initialize failed");

    // Load a test assembly (will create minimal Game.dll in Step 4)
    void* initFn = nullptr;
    ok = host.LoadAssemblyAndGetFunction(L"Game.dll", L"Game.EngineEntry", L"Initialize", &initFn);
    assert(ok && "LoadAssemblyAndGetFunction failed");
    assert(initFn != nullptr);

    // Call Initialize
    using InitFn = void(*)();
    reinterpret_cast<InitFn>(initFn)();

    host.Shutdown();
    return 0;
}
```

- [ ] **Step 2: Run test to verify it fails**

Run: `cmake --build build --target test_dnethost`
Expected: FAIL — `DotNetHost` doesn't exist

- [ ] **Step 3: Create `runtime/Engine.runtimeconfig.json`**

```json
{
  "runtimeOptions": {
    "tfm": "net8.0",
    "framework": {
      "name": "Microsoft.NETCore.App",
      "version": "8.0.0"
    },
    "configProperties": {
      "System.GC.Server": true,
      "System.Threading.ThreadPool.MinThreads": 4
    }
  }
}
```

- [ ] **Step 4: Implement `DotNetHost.h/cpp`**

```cpp
// src/scripting/DotNetHost.h
#pragma once
#include <string>
#include <hostfxr.h>

class DotNetHost {
public:
    DotNetHost() = default;
    ~DotNetHost() { Shutdown(); }

    bool Initialize(const wchar_t* runtimeConfigPath);
    void Shutdown();

    // Load assembly and get function pointer
    bool LoadAssemblyAndGetFunction(const wchar_t* assemblyPath,
                                    const wchar_t* typeName,
                                    const wchar_t* methodName,
                                    void** functionPointer);

    // For hot reload: unload current AssemblyLoadContext
    bool UnloadAssemblyContext();

private:
    hostfxr_handle m_context = nullptr;
    using LoadAssemblyFn = int(*)(const wchar_t*, const wchar_t*, const wchar_t*, void**);
    LoadAssemblyFn m_loadAssemblyFunc = nullptr;
};
```

```cpp
// src/scripting/DotNetHost.cpp
#include "DotNetHost.h"
#include <nethost.h>
#include <coreclr_delegates.h>
#include <hostfxr.h>
#include <vector>
#include <string>
#include <iostream>

bool DotNetHost::Initialize(const wchar_t* runtimeConfigPath) {
    // 1. Get hostfxr path
    char_t buffer[2048];
    size_t bufferSize = sizeof(buffer) / sizeof(char_t);
    int rc = get_hostfxr_path(buffer, &bufferSize, nullptr);
    if (rc != 0) {
        std::cerr << "get_hostfxr_path failed: " << rc << "\n";
        return false;
    }

    // 2. Load hostfxr library
    void* lib = load_library(buffer);
    if (!lib) {
        std::cerr << "load_library failed for hostfxr\n";
        return false;
    }

    // 3. Get hostfxr_initialize_for_runtime_config
    using InitFn = int(*)(const char_t*, const hostfxr_initialize_parameters*, hostfxr_handle*);
    InitFn initFn = (InitFn)get_export(lib, "hostfxr_initialize_for_runtime_config");
    if (!initFn) {
        std::cerr << "get_export hostfxr_initialize_for_runtime_config failed\n";
        return false;
    }

    // 4. Initialize hostfxr
    hostfxr_initialize_parameters params = { sizeof(hostfxr_initialize_parameters) };
    rc = initFn(runtimeConfigPath, &params, &m_context);
    if (rc != 0 || !m_context) {
        std::cerr << "hostfxr_initialize_for_runtime_config failed: " << rc << "\n";
        return false;
    }

    // 5. Get load_assembly_and_get_function_pointer delegate
    using GetDelegateFn = int(*)(hostfxr_handle, hostfxr_delegate_type, void**);
    GetDelegateFn getDelegate = (GetDelegateFn)get_export(lib, "hostfxr_get_runtime_delegate");
    if (!getDelegate) {
        std::cerr << "get_export hostfxr_get_runtime_delegate failed\n";
        return false;
    }

    rc = getDelegate(m_context, hdt_load_assembly_and_get_function_pointer, (void**)&m_loadAssemblyFunc);
    if (rc != 0 || !m_loadAssemblyFunc) {
        std::cerr << "get_delegate load_assembly_and_get_function_pointer failed: " << rc << "\n";
        return false;
    }

    return true;
}

bool DotNetHost::LoadAssemblyAndGetFunction(const wchar_t* assemblyPath,
                                            const wchar_t* typeName,
                                            const wchar_t* methodName,
                                            void** functionPointer) {
    if (!m_loadAssemblyFunc) return false;
    int rc = m_loadAssemblyFunc(assemblyPath, typeName, methodName, functionPointer);
    if (rc != 0) {
        std::cerr << "LoadAssemblyAndGetFunction failed: " << rc << " for " << methodName << "\n";
        return false;
    }
    return true;
}

bool DotNetHost::UnloadAssemblyContext() {
    if (!m_context) return true;
    using UnloadFn = int(*)(hostfxr_handle);
    // Note: Full unload requires AssemblyLoadContext management (Task 5)
    return true;
}

void DotNetHost::Shutdown() {
    if (m_context) {
        using CloseFn = int(*)(hostfxr_handle);
        // hostfxr_close not always available; rely on process exit for Phase 0
        m_context = nullptr;
    }
}
```

- [ ] **Step 5: Update `CMakeLists.txt` for .NET embedding**

```cmake
# Find .NET 8 hostfxr
find_path(HOSTFXR_INCLUDE_DIR hostfxr.h
  PATHS "$ENV{ProgramFiles}/dotnet/host/fxr" "$ENV{ProgramFiles}/dotnet/sdk"
  PATH_SUFFIXES "8.0.*"
)
find_library(HOSTFXR_LIBRARY nethost
  PATHS "$ENV{ProgramFiles}/dotnet/host/fxr" "$ENV{ProgramFiles}/dotnet/sdk"
  PATH_SUFFIXES "8.0.*"
)

if(NOT HOSTFXR_INCLUDE_DIR OR NOT HOSTFXR_LIBRARY)
  message(WARNING ".NET 8 hostfxr not found. Scripting will be disabled.")
else()
  target_include_directories(Engine PRIVATE ${HOSTFXR_INCLUDE_DIR})
  target_link_libraries(Engine PRIVATE ${HOSTFXR_LIBRARY})
  target_compile_definitions(Engine PRIVATE ENGINE_SCRIPTING_ENABLED)
endif()

# Copy runtime config to build output
configure_file(runtime/Engine.runtimeconfig.json ${CMAKE_CURRENT_BINARY_DIR}/bin/Engine.runtimeconfig.json COPYONLY)
configure_file(runtime/Engine.deps.json ${CMAKE_CURRENT_BINARY_DIR}/bin/Engine.deps.json COPYONLY)
```

- [ ] **Step 6: Run test**

Run: `cmake --build build --target test_dnethost && build/bin/Debug/test_dnethost.exe`
Expected: PASS — `DotNetHost` initializes, loads assembly (will fail until Task 4 creates `Game.dll`)

- [ ] **Step 7: Commit**

```bash
git add src/scripting/ runtime/ CMakeLists.txt tests/scripting/
git commit -m "scripting: embed .NET 8 host (nethost + hostfxr)"
```

---

### Task 4: Minimal C# Game.dll — Empty Update Loop

**Files:**
- Create: `src/scripting-api/Engine.csproj`
- Create: `src/scripting-api/Engine/Engine.cs` (marshaling layer)
- Create: `src/scripting-api/Engine/Components.cs` (blittable structs)
- Create: `src/scripting-api/Engine/ScriptSystem.cs` (base class)
- Create: `src/scripting-api/Game.csproj`
- Create: `src/scripting-api/Game/EngineEntry.cs` (entry point)
- Create: `src/scripting-api/Game/EmptySystem.cs` (test system)
- Test: `tests/scripting/test_gamedll.csproj` (build verification)

**Interfaces:**
- Consumes: `Engine.dll` C API (via P/Invoke)
- Produces: `Game.dll` with `[EngineEntry]` class implementing `IGame { Initialize, Update, Shutdown }`

- [ ] **Step 1: Write failing build test**

```xml
<!-- tests/scripting/test_gamedll.csproj -->
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <TargetFramework>net8.0</TargetFramework>
    <OutputType>Library</OutputType>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
  </PropertyGroup>
  <ItemGroup>
    <ProjectReference Include="../../src/scripting-api/Engine/Engine.csproj" />
  </ItemGroup>
</Project>
```

Run: `dotnet build tests/scripting/test_gamedll.csproj`
Expected: FAIL — projects don't exist

- [ ] **Step 2: Create `src/scripting-api/Engine/Engine.cs` (P/Invoke layer)**

```csharp
// Engine/Engine.cs
using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Engine {

    // Opaque handles (match C API)
    public readonly struct Entity : IEquatable<Entity> {
        public readonly ulong Value;
        public Entity(ulong value) => Value = value;
        public bool Equals(Entity other) => Value == other.Value;
        public override bool Equals(object obj) => obj is Entity e && Equals(e);
        public override int GetHashCode() => Value.GetHashCode();
        public static bool operator ==(Entity a, Entity b) => a.Value == b.Value;
        public static bool operator !=(Entity a, Entity b) => a.Value != b.Value;
        public static implicit operator ulong(Entity e) => e.Value;
        public static explicit operator Entity(ulong v) => new(v);
    }

    // Blittable math structs (exact layout match C++)
    [StructLayout(LayoutKind.Sequential)]
    public struct Vec2 { public float X, Y; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Vec3 { public float X, Y, Z; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Vec4 { public float X, Y, Z, W; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Quat { public float X, Y, Z, W; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Mat4 { public fixed float M[16]; }

    [StructLayout(LayoutKind.Sequential)]
    public struct Transform2D { public Vec2 Position; public float Rotation; public Vec2 Scale; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Transform3D { public Vec3 Position; public Quat Rotation; public Vec3 Scale; }

    [StructLayout(LayoutKind.Sequential)]
    public struct Color { public byte R, G, B, A; }
    [StructLayout(LayoutKind.Sequential)]
    public struct Rect { public float X, Y, W, H; }

    // P/Invoke signatures (match C API exactly)
    internal static class Native {
        private const string DllName = "Engine.dll";

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern Entity Entity_Create();

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Entity_Destroy(Entity entity);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr Entity_Add(Entity entity, uint componentTypeId);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr Entity_Get(Entity entity, uint componentTypeId);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool Entity_Has(Entity entity, uint componentTypeId);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Entity_Remove(Entity entity, uint componentTypeId);

        // Component type IDs (must match C++)
        public const uint COMPONENT_TRANSFORM2D = 1;
        public const uint COMPONENT_TRANSFORM3D = 2;
        // ... etc

        // Scripting
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool Script_LoadAssembly(string path);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Script_Update(float deltaTime);
    }

    // High-level wrappers
    public static class EngineAPI {
        public static Entity CreateEntity() => Native.Entity_Create();
        public static void DestroyEntity(Entity e) => Native.Entity_Destroy(e);

        public static ref T AddComponent<T>(Entity e) where T : unmanaged {
            uint typeId = ComponentTypeId<T>.Value;
            IntPtr ptr = Native.Entity_Add(e, typeId);
            return ref Unsafe.AsRef<T>(ptr.ToPointer());
        }

        public static ref T GetComponent<T>(Entity e) where T : unmanaged {
            uint typeId = ComponentTypeId<T>.Value;
            IntPtr ptr = Native.Entity_Get(e, typeId);
            return ref Unsafe.AsRef<T>(ptr.ToPointer());
        }

        public static bool HasComponent<T>(Entity e) where T : unmanaged {
            return Native.Entity_Has(e, ComponentTypeId<T>.Value);
        }

        public static void RemoveComponent<T>(Entity e) where T : unmanaged {
            Native.Entity_Remove(e, ComponentTypeId<T>.Value);
        }
    }

    // Component type ID registry (compile-time)
    public static class ComponentTypeId<T> {
        public static readonly uint Value = GetTypeId();
        private static uint GetTypeId() {
            if (typeof(T) == typeof(Transform2D)) return Native.COMPONENT_TRANSFORM2D;
            if (typeof(T) == typeof(Transform3D)) return Native.COMPONENT_TRANSFORM3D;
            // ... add all component types
            throw new NotSupportedException($"Component type {typeof(T)} not registered");
        }
    }

    // Base class for script systems
    public abstract class ScriptSystem {
        public virtual void OnSceneLoad(SceneHandle scene) { }
        public virtual void OnSceneUnload(SceneHandle scene) { }
        public virtual void OnUpdate(float dt) { }
        public virtual void OnHotReload() { }
    }

    public readonly struct SceneHandle { public readonly ulong Value; public SceneHandle(ulong v) => Value = v; }
}
```

- [ ] **Step 3: Create `src/scripting-api/Engine.csproj`**

```xml
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <TargetFramework>net8.0</TargetFramework>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
    <Nullable>enable</Nullable>
  </PropertyGroup>
</Project>
```

- [ ] **Step 4: Create `src/scripting-api/Game/EngineEntry.cs`**

```csharp
// Game/EngineEntry.cs
using Engine;
using System;
using System.Collections.Generic;

namespace Game {

    public interface IGame {
        void Initialize();
        void Update(float dt);
        void Shutdown();
    }

    [AttributeUsage(AttributeTargets.Class)]
    public class EngineEntryAttribute : Attribute { }

    [EngineEntry]
    public class GameEntry : IGame {
        private readonly List<ScriptSystem> _systems = new();

        public void Initialize() {
            Console.WriteLine("[Game] Initialize");
            // Register systems
            _systems.Add(new EmptySystem());
            foreach (var sys in _systems) {
                sys.OnSceneLoad(default);
            }
        }

        public void Update(float dt) {
            foreach (var sys in _systems) {
                sys.OnUpdate(dt);
            }
        }

        public void Shutdown() {
            Console.WriteLine("[Game] Shutdown");
            foreach (var sys in _systems) {
                sys.OnSceneUnload(default);
            }
        }
    }

    // Test system - does nothing, proves Update is called
    public class EmptySystem : ScriptSystem {
        public override void OnUpdate(float dt) {
            // Empty - just proves the call chain works
        }
    }
}
```

- [ ] **Step 5: Create `src/scripting-api/Game.csproj`**

```xml
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <TargetFramework>net8.0</TargetFramework>
    <OutputType>Library</OutputType>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
    <Nullable>enable</Nullable>
    <CopyLocalLockFileAssemblies>true</CopyLocalLockFileAssemblies>
  </PropertyGroup>
  <ItemGroup>
    <ProjectReference Include="../Engine/Engine.csproj" />
  </ItemGroup>
</Project>
```

- [ ] **Step 6: Build Game.dll**

Run: `dotnet build src/scripting-api/Game.csproj -c Debug -o build/bin/Debug/`
Expected: PASS — `Game.dll` produced in `build/bin/Debug/`

- [ ] **Step 7: Run integration test (Task 3 test_dnethost now works)**

Run: `build/bin/Debug/test_dnethost.exe`
Expected: PASS — prints "[Game] Initialize" then "[Game] Shutdown"

- [ ] **Step 8: Commit**

```bash
git add src/scripting-api/ tests/scripting/
git commit -m "scripting: minimal Game.dll with Engine.csproj marshaling layer"
```

---

### Task 5: Wire GameHost → DotNetHost → Game.dll Update Loop

**Files:**
- Modify: `src/host/GameHost.cpp`
- Modify: `src/scripting/Scripting.cpp` (new — C API implementation for Script_LoadAssembly/Update/Reload)
- Modify: `CMakeLists.txt` — link `DotNetHost` into `Engine`
- Test: `tests/integration/test_gamehost.cpp`

**Interfaces:**
- Consumes: `DotNetHost` class, `Game.dll` built in Task 4
- Produces: Working `GameHost.exe` that initializes .NET, loads `Game.dll`, calls `Update(dt)` each frame

- [ ] **Step 1: Write failing integration test**

```cpp
// tests/integration/test_gamehost.cpp
#include <Engine/Engine.h>
#include <Engine/Scripting.h>
#include <cassert>
#include <chrono>
#include <thread>

int main() {
    EngineConfig cfg = {"Test", 640, 480, 60, false, true, 0};
    assert(Engine_Init(&cfg));

    // Load Game.dll (built by Task 4)
    bool loaded = Script_LoadAssembly("Game.dll");
    assert(loaded && "Script_LoadAssembly failed");

    // Run 3 frames
    for (int i = 0; i < 3; ++i) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
```

- [ ] **Step 2: Run test to verify it fails**

Run: `cmake --build build --target test_gamehost`
Expected: FAIL — `Script_LoadAssembly` not implemented

- [ ] **Step 3: Implement `src/scripting/Scripting.cpp` (C API for scripting)**

```cpp
// src/scripting/Scripting.cpp
#include <scripting/DotNetHost.h>
#include <Engine/Scripting.h>
#include <string>
#include <iostream>

static DotNetHost g_dotnetHost;
static bool g_initialized = false;

extern "C" {

ENGINE_API bool Script_LoadAssembly(const char* path) {
    if (g_initialized) return true;

    // Convert to wide string
    int wlen = MultiByteToWideChar(CP_UTF8, 0, path, -1, nullptr, 0);
    std::wstring wpath(wlen, 0);
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath.data(), wlen);

    // Initialize .NET host with runtime config
    std::wstring configPath = L"Engine.runtimeconfig.json";
    if (!g_dotnetHost.Initialize(configPath.c_str())) {
        std::cerr << "DotNetHost initialization failed\n";
        return false;
    }

    // Load Game.dll and get Initialize function
    void* initFn = nullptr;
    std::wstring typeName = L"Game.GameEntry";
    std::wstring methodName = L"Initialize";
    if (!g_dotnetHost.LoadAssemblyAndGetFunction(wpath.c_str(), typeName.c_str(), methodName.c_str(), &initFn)) {
        std::cerr << "Failed to load Initialize from Game.dll\n";
        return false;
    }

    // Call Initialize
    using InitFn = void(*)();
    reinterpret_cast<InitFn>(initFn)();

    // Get Update function pointer
    void* updateFn = nullptr;
    methodName = L"Update";
    if (!g_dotnetHost.LoadAssemblyAndGetFunction(wpath.c_str(), typeName.c_str(), methodName.c_str(), &updateFn)) {
        std::cerr << "Failed to load Update from Game.dll\n";
        return false;
    }
    g_updateFn = reinterpret_cast<UpdateFn>(updateFn);

    // Get Shutdown function pointer
    void* shutdownFn = nullptr;
    methodName = L"Shutdown";
    g_dotnetHost.LoadAssemblyAndGetFunction(wpath.c_str(), typeName.c_str(), methodName.c_str(), &shutdownFn);
    g_shutdownFn = reinterpret_cast<ShutdownFn>(shutdownFn);

    g_initialized = true;
    return true;
}

using UpdateFn = void(*)(float);
using ShutdownFn = void(*)();
static UpdateFn g_updateFn = nullptr;
static ShutdownFn g_shutdownFn = nullptr;

ENGINE_API void Script_Update(float deltaTime) {
    if (g_updateFn) g_updateFn(deltaTime);
}

ENGINE_API void Script_UnloadAssembly() {
    if (g_shutdownFn) g_shutdownFn();
    g_dotnetHost.Shutdown();
    g_initialized = false;
}

ENGINE_API bool Script_Reload() {
    // Phase 0: not implemented
    return false;
}

}
```

- [ ] **Step 4: Update `GameHost.cpp` to use new Scripting API**

```cpp
// src/host/GameHost.cpp (updated)
#include <Engine/Engine.h>
#include <Engine/Scripting.h>
#include <iostream>

int main(int argc, char** argv) {
    EngineConfig config = {};
    config.windowTitle = "Game";
    config.width = 1280;
    config.height = 720;
    config.targetFPS = 60;

    if (!Engine_Init(&config)) {
        std::cerr << "Engine_Init failed\n";
        return 1;
    }

    // Load scripts assembly
    if (!Script_LoadAssembly("Game.dll")) {
        std::cerr << "Script_LoadAssembly failed (continuing without scripts)\n";
    }

    // Main loop
    while (Engine_IsRunning()) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
```

- [ ] **Step 5: Build and run GameHost.exe**

Run: `cmake --build build --target GameHost && build/bin/Debug/GameHost.exe`
Expected: Window opens, console prints "[Game] Initialize", runs 60 FPS, closes with "[Game] Shutdown"

- [ ] **Step 6: Run integration test**

Run: `cmake --build build --target test_gamehost && build/bin/Debug/test_gamehost.exe`
Expected: PASS — 3 frames execute, no crashes

- [ ] **Step 7: Commit**

```bash
git add src/scripting/Scripting.cpp src/host/GameHost.cpp tests/integration/
git commit -m "integration: GameHost.exe loads Game.dll, calls Update(dt) each frame"
```

---

### Task 6: Struct Layout Verification — C++/C# Blittable Assert

**Files:**
- Create: `tests/marshaling/test_layout.cpp`
- Create: `tests/marshaling/test_layout.csproj`
- Test: Both must pass, proving identical memory layout

**Interfaces:**
- Consumes: `Transform3D`, `Vec3`, `Quat` from both C++ (`include/Engine/Types.h`) and C# (`Engine/Components.cs`)

- [ ] **Step 1: Write C++ layout test**

```cpp
// tests/marshaling/test_layout.cpp
#include <Engine/Types.h>
#include <cassert>
#include <cstdio>

int main() {
    // Verify sizes
    assert(sizeof(Vec3) == 12);
    assert(sizeof(Quat) == 16);
    assert(sizeof(Transform3D) == 12 + 16 + 12); // 40 bytes

    // Verify offsets
    Transform3D t = {};
    assert(offsetof(Transform3D, position) == 0);
    assert(offsetof(Transform3D, rotation) == 12);
    assert(offsetof(Transform3D, scale) == 28);

    printf("C++ layout OK: Transform3D=%zu bytes\n", sizeof(Transform3D));
    return 0;
}
```

- [ ] **Step 2: Write C# layout test**

```csharp
// tests/marshaling/LayoutTest.cs
using System;
using System.Runtime.InteropServices;
using Engine;

class LayoutTest {
    static void Main() {
        // Verify sizes
        int vec3Size = Marshal.SizeOf<Vec3>();
        int quatSize = Marshal.SizeOf<Quat>();
        int transformSize = Marshal.SizeOf<Transform3D>();

        Console.WriteLine($"C# Vec3={vec3Size}, Quat={quatSize}, Transform3D={transformSize}");

        if (vec3Size != 12) throw new Exception($"Vec3 size mismatch: {vec3Size}");
        if (quatSize != 16) throw new Exception($"Quat size mismatch: {quatSize}");
        if (transformSize != 40) throw new Exception($"Transform3D size mismatch: {transformSize}");

        // Verify offsets
        var transformType = typeof(Transform3D);
        var posField = transformType.GetField("Position");
        var rotField = transformType.GetField("Rotation");
        var scaleField = transformType.GetField("Scale");

        int posOffset = Marshal.OffsetOf<Transform3D>("Position").ToInt32();
        int rotOffset = Marshal.OffsetOf<Transform3D>("Rotation").ToInt32();
        int scaleOffset = Marshal.OffsetOf<Transform3D>("Scale").ToInt32();

        if (posOffset != 0) throw new Exception($"Position offset: {posOffset}");
        if (rotOffset != 12) throw new Exception($"Rotation offset: {rotOffset}");
        if (scaleOffset != 28) throw new Exception($"Scale offset: {scaleOffset}");

        Console.WriteLine("C# layout OK");
    }
}
```

```xml
<!-- tests/marshaling/test_layout.csproj -->
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <TargetFramework>net8.0</TargetFramework>
    <OutputType>Exe</OutputType>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
  </PropertyGroup>
  <ItemGroup>
    <ProjectReference Include="../../src/scripting-api/Engine/Engine.csproj" />
  </ItemGroup>
</Project>
```

- [ ] **Step 3: Run both tests**

Run C++: `cmake --build build --target test_layout_cpp && build/bin/Debug/test_layout_cpp.exe`
Run C#: `dotnet run --project tests/marshaling/test_layout.csproj`
Expected: Both PASS, sizes/offsets match exactly

- [ ] **Step 4: Add static assert to C++ headers**

In `include/Engine/Types.h`, add:
```c
// Compile-time layout verification
static_assert(sizeof(Vec3) == 12, "Vec3 layout changed");
static_assert(sizeof(Quat) == 16, "Quat layout changed");
static_assert(sizeof(Transform3D) == 40, "Transform3D layout changed");
static_assert(offsetof(Transform3D, position) == 0, "Transform3D.position offset");
static_assert(offsetof(Transform3D, rotation) == 12, "Transform3D.rotation offset");
static_assert(offsetof(Transform3D, scale) == 28, "Transform3D.scale offset");
```

- [ ] **Step 5: Commit**

```bash
git add tests/marshaling/ include/Engine/Types.h
git commit -m "marshaling: verify C++/C# blittable struct layout match"
```

---

### Task 7: EditorHost Stub — Same Pattern as GameHost

**Files:**
- Modify: `src/host/EditorHost.cpp`
- Test: `tests/integration/test_editorhost.cpp`

**Interfaces:**
- Consumes: Same `Engine.dll` + `Scripting.cpp` C API
- Produces: `EditorHost.exe` that loads `Editor.dll` (placeholder) instead of `Game.dll`

- [ ] **Step 1: Update `EditorHost.cpp` to match `GameHost.cpp` pattern**

```cpp
// src/host/EditorHost.cpp
#include <Engine/Engine.h>
#include <Engine/Scripting.h>
#include <iostream>

int main(int argc, char** argv) {
    EngineConfig config = {};
    config.windowTitle = "Editor";
    config.width = 1600;
    config.height = 900;
    config.targetFPS = 60;
    config.editMode = true;

    if (!Engine_Init(&config)) {
        std::cerr << "Engine_Init failed\n";
        return 1;
    }

    // Editor.dll will be created in Phase 4
    if (!Script_LoadAssembly("Editor.dll")) {
        std::cerr << "Script_LoadAssembly failed (Editor.dll not built yet)\n";
    }

    while (Engine_IsRunning()) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }

    Script_UnloadAssembly();
    Engine_Shutdown();
    return 0;
}
```

- [ ] **Step 2: Build and run EditorHost (smoke test)**

Run: `cmake --build build --target EditorHost && build/bin/Debug/EditorHost.exe`
Expected: Window opens in edit mode, runs without scripts (Editor.dll not built yet), closes cleanly

- [ ] **Step 3: Commit**

```bash
git add src/host/EditorHost.cpp
git commit -m "host: EditorHost.exe stub with editMode config"
```

---

### Task 8: Phase 0 Integration Test — Full Stack Smoke Test

**Files:**
- Create: `tests/integration/test_phase0_full.cpp`

**Interfaces:**
- Consumes: All Phase 0 deliverables (Engine.dll, GameHost.exe, Game.dll, DotNetHost)

- [ ] **Step 1: Write comprehensive smoke test**

```cpp
// tests/integration/test_phase0_full.cpp
#include <Engine/Engine.h>
#include <Engine/ECS.h>
#include <Engine/Scripting.h>
#include <cassert>
#include <iostream>

int main() {
    std::cout << "=== Phase 0 Full Stack Test ===\n";

    // 1. Engine init
    EngineConfig cfg = {"Phase0Test", 640, 480, 60, false, true, 0};
    assert(Engine_Init(&cfg));
    std::cout << "[PASS] Engine_Init\n";

    // 2. ECS basic ops
    Entity e = Entity_Create();
    assert(e != 0);
    std::cout << "[PASS] Entity_Create: " << e << "\n";

    // Add Transform3D (type ID 2)
    void* transformPtr = Entity_Add(e, 2);
    assert(transformPtr != nullptr);
    std::cout << "[PASS] Entity_Add Transform3D\n";

    // Get it back
    void* getPtr = Entity_Get(e, 2);
    assert(getPtr == transformPtr);
    std::cout << "[PASS] Entity_Get returns same pointer\n";

    Entity_Destroy(e);
    std::cout << "[PASS] Entity_Destroy\n";

    // 3. Load Game.dll
    assert(Script_LoadAssembly("Game.dll"));
    std::cout << "[PASS] Script_LoadAssembly(Game.dll)\n";

    // 4. Run 5 frames
    for (int i = 0; i < 5; ++i) {
        float dt = Engine_GetFrameTime();
        Engine_Tick(dt);
        Script_Update(dt);
    }
    std::cout << "[PASS] 5 frames with Script_Update\n";

    // 5. Cleanup
    Script_UnloadAssembly();
    Engine_Shutdown();
    std::cout << "[PASS] Cleanup\n";

    std::cout << "=== ALL TESTS PASSED ===\n";
    return 0;
}
```

- [ ] **Step 2: Run full test**

Run: `cmake --build build --target test_phase0_full && build/bin/Debug/test_phase0_full.exe`
Expected: PASS — all assertions pass, console shows full pipeline working

- [ ] **Step 3: Commit**

```bash
git add tests/integration/test_phase0_full.cpp
git commit -m "test: Phase 0 full stack integration test"
```

---

### Task 9: CI Configuration — Windows Build + Test

**Files:**
- Create: `.github/workflows/phase0.yml`

**Interfaces:**
- Consumes: CMake build, `dotnet build`, all test targets

- [ ] **Step 1: Create GitHub Actions workflow**

```yaml
# .github/workflows/phase0.yml
name: Phase 0 - Foundation

on:
  push:
    branches: [master]
  pull_request:
    branches: [master]

env:
  DOTNET_VERSION: '8.0.x'
  CMAKE_VERSION: '3.16'

jobs:
  build-windows:
    runs-on: windows-latest
    timeout-minutes: 20

    steps:
    - uses: actions/checkout@v4

    - name: Setup .NET
      uses: actions/setup-dotnet@v4
      with:
        dotnet-version: ${{ env.DOTNET_VERSION }}

    - name: Setup CMake
      uses: jwlawson/actions-setup-cmake@v2
      with:
        cmake-version: ${{ env.CMAKE_VERSION }}

    - name: Configure CMake
      run: cmake -B build -DCMAKE_BUILD_TYPE=Debug

    - name: Build Engine.dll + GameHost.exe + EditorHost.exe
      run: cmake --build build --config Debug --parallel

    - name: Build Game.dll (C#)
      run: dotnet build src/scripting-api/Game.csproj -c Debug -o build/bin/Debug/

    - name: Run C++ Layout Test
      run: build/bin/Debug/test_layout_cpp.exe

    - name: Run C# Layout Test
      run: dotnet run --project tests/marshaling/test_layout.csproj

    - name: Run Phase 0 Full Integration Test
      run: build/bin/Debug/test_phase0_full.exe

    - name: Upload Artifacts
      uses: actions/upload-artifact@v4
      with:
        name: phase0-binaries
        path: build/bin/Debug/
        retention-days: 7
```

- [ ] **Step 2: Push and verify CI passes**

Run: `git push origin master`
Expected: GitHub Actions workflow completes green

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/phase0.yml
git commit -m "ci: Phase 0 Windows build + test pipeline"
```

---

## Phase 0 Completion Checklist

| Task | Deliverable | Verified |
|------|-------------|----------|
| 1 | CMake: Engine.dll, GameHost.exe, EditorHost.exe | `test_targets.cmake` PASS |
| 2 | C API headers (10 files) + wrappers | `test_types.c` compiles, `dumpbin /exports` shows all |
| 3 | DotNetHost (nethost + hostfxr) | `test_dnethost` PASS |
| 4 | Game.dll (C#) with Engine.csproj marshaling | `dotnet build` PASS, `test_dnethost` calls Initialize/Update |
| 5 | GameHost.exe → Script_LoadAssembly → Script_Update loop | `test_gamehost` PASS, manual run works |
| 6 | Blittable struct layout match (C++/C#) | Both layout tests PASS, static_assert in headers |
| 7 | EditorHost.exe stub | Builds, runs in editMode |
| 8 | Full stack integration test | `test_phase0_full` PASS |
| 9 | CI pipeline green | GitHub Actions PASS |

**Phase 0 Gate:** All 9 tasks complete, all tests pass, CI green → Ready for Phase 1.

---

## Execution Method Recommendation

**Plan complete and saved to `docs/superpowers/plans/2026-12-23-phase0-foundation.md`. Please review the plan. Which execution approach would you prefer?**

- **Subagent-driven** — A fresh subagent implements each task and a fresh reviewer checks it before the next one starts, then a whole-branch review at the end. Most thorough; costs a fresh context per task and per review.
- **Native** — I implement every task myself in this session, the way this harness runs work, then one fresh reviewer on the most capable model checks the whole branch. Cheapest and fastest; no independent review until the end.

**For this plan I recommend Native, because** the 9 tasks are tightly coupled (each produces interfaces the next consumes), the C++/C# marshaling requires consistent decisions across tasks, and a single context can hold the full Phase 0 architecture. Subagent handoffs would lose the marshaling layout invariants. Does the plan capture what you want, and which approach should we use?