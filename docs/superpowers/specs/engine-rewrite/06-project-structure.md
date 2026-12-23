# GameEngine Rewrite — Project Structure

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

## Build Outputs

### Development
```
build/
├── Game.exe                 # Thin host
├── Engine.dll               # Core engine
├── Game.dll                 # Scripts (debug)
├── dotnet/                  # Shared framework
└── assets/                  # Loose files for iteration
```

### Shipping (AOT)
```
publish/
├── Game.exe                 # Thin host, native AOT
├── Engine.dll
├── Game.dll                 # AOT compiled
└── assets.gepak             # Encrypted, single file
```

### Editor
```
build/
├── Editor.exe               # Avalonia, self-contained
├── Engine.dll
├── Editor.dll
└── dotnet/
```