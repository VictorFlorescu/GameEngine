# GameEngine Rewrite — Rendering & Asset Pipeline

## Rendering Architecture
```
RenderSystem
├── DrawList (sorted by pipeline, material, depth)
├── PipelineCache (PSO management)
├── ResourcePool (buffers, textures, samplers)
└── Backend (raylib for now; Vulkan/DX12 later)
```

## Draw Submission (Immediate-Mode Style)
```cpp
Renderer.BeginFrame(camera);
Renderer.DrawMesh(mesh, transform, material);
Renderer.DrawSprite(texture, rect, color, transform);
Renderer.DrawLine(start, end, color);
Renderer.EndFrame();
```

## Shaders
- **Format**: `.hlsl` → compiled to DXBC/SPIRV at build
- **Built-in**: PBR, Unlit, Sprite, Particle, Debug
- **Custom**: Drop `.hlsl` in `Assets/Shaders/`, reference by name in Material

## Asset Pipeline (Background Import)
```
Source Asset (.png, .fbx, .wav, .glsl)
       │
       ▼
AssetImporter (per type)
       │
       ▼
Intermediate Format
  Textures → KTX2 (BC7/ASTC, mipmaps)
  Models   → Custom binary (vertex/index buffers, morph, skeleton)
  Audio    → Ogg Opus (streaming) / PCM (SFX)
  Shaders  → DXIL + SPIRV + reflection JSON
  Fonts    → SDF atlas + metadata
       │
       ▼
AssetDatabase (SQLite: guid → metadata + hash)
       │
       ▼
Runtime Package (.gepak — mounted at runtime)
```

## Importers
| Type | Tool | Output |
|------|------|--------|
| Texture | `ktx` / `basisu` | KTX2 (BC7/ASTC), mipmaps |
| Model | `assimp` + custom | Vertex/index buffers, morph targets, skeletons |
| Audio | `miniaudio` / `opusenc` | Ogg Opus (streaming), PCM (SFX) |
| Shader | `dxc` | DXIL + SPIRV, reflection JSON |
| Font | `stb_truetype` | SDF atlas + metadata |

## Asset Registry (Runtime)
```cpp
AssetHandle Load(AssetType type, const char* path);  // Returns immediately if cached
void Reload(AssetHandle);  // Hot reload: swap GPU resource, notify users
```

## Data Formats

### Scene (`.scene` — binary + JSON sidecar)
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

### Project (`.geproj`)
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

### Asset Metadata (`.asset.json` per file)
```json
{
  "guid": "a1b2c3d4...",
  "type": "Texture2D",
  "importSettings": { "format": "BC7", "mipmaps": true, "srgb": true, "maxSize": 2048 },
  "dependencies": [],
  "hash": "sha256:..."
}
```