# GameEngine Rewrite — Scripting (Embedded .NET 8)

## Game.dll Structure (C# Scripts)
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
    └── [EngineEntry] class Game : IGame { Initialize(); Update(float dt); Shutdown(); }
```

## Hosting Model (C++)
```cpp
// Engine startup
hostfxr_initialize_for_runtime_config(L"Engine.runtimeconfig.json", ...);
hostfxr_get_runtime_delegate(..., hdt_load_assembly_and_get_function_pointer, ...);

// Load Game.dll
load_assembly_and_get_function_pointer(L"Game.dll", "Game.EngineEntry", "Initialize", ...);
load_assembly_and_get_function_pointer(L"Game.dll", "Game.EngineEntry", "Update", ...);
load_assembly_and_get_function_pointer(L"Game.dll", "Game.EngineEntry", "Shutdown", ...);
```

## Marshaling Layer
```csharp
// Native interop (blittable structs = direct memory copy)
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

## Hot Reload (Deferred)
1. Editor detects script change → `dotnet build Game.csproj`
2. Editor calls `Engine_ScriptReload()` via C API
3. Engine:
   - Calls `OnBeforeReload()` on all active scripts
   - Unloads `AssemblyLoadContext` for `Game.dll`
   - Loads new `Game.dll` into new `AssemblyLoadContext`
   - Re-creates script system instances
   - Calls `OnAfterReload()` with entity mapping

## Marshaling Strategy
| Type | Method |
|------|--------|
| Blittable structs (Transform, Rigidbody) | Direct memory copy |
| Strings/arrays | Pinned `GCHandle` + native wrapper |
| Delegates | Function pointers via `Marshal.GetFunctionPointerForDelegate` |
| Complex objects | Serialize → native buffer → deserialize |