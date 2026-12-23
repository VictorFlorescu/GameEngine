# GameEngine Rewrite — Editor (Avalonia)

## Editor.dll Structure (C# Avalonia MVVM)
```
Editor.dll
├── Views
│   ├── SceneView (viewport with gizmos, camera controls)
│   ├── HierarchyView (entity tree, drag-drop reorder)
│   ├── InspectorView (component editors, property grid)
│   ├── AssetBrowserView (import, preview, drag-drop to scene)
│   ├── ConsoleView (logs, script errors, filter)
│   └── DebugView (profiler, physics viz, frame graph)
├── ViewModels
│   ├── SceneViewModel (selection, undo/redo, dirty tracking)
│   ├── EntityViewModel (component list, add/remove)
│   ├── AssetViewModel (import settings, preview)
│   └── ProjectViewModel (settings, build config)
├── Commands
│   ├── CreateEntity, DeleteEntity, DuplicateEntity
│   ├── AddComponent, RemoveComponent, ReorderComponent
│   ├── SaveScene, LoadScene, NewScene
│   ├── BuildGame, RunGame, HotReloadScripts
│   └── ImportAsset, ReimportAsset, DeleteAsset
└── Services
    ├── EngineHost (P/Invoke to Engine.dll)
    ├── ProjectService (serialization, .geproj format)
    ├── AssetPipeline (import queue, background workers)
    └── BuildService (MSBuild → Game.dll + publish)
```

## Editor-Engine Communication
- Same C API as Game.exe
- Editor runs engine in **edit mode** (no game `Update`, only Scene/Asset/Render)
- Viewport renders via `Engine_RenderFrame()` to shared texture
  - D3D11 interop (preferred) or CPU copy fallback

## Key Features (MVP)
| Feature | Description |
|---------|-------------|
| SceneView | 3D/2D viewport, orbit/pan/zoom, gizmos (translate/rotate/scale), grid, selection outline |
| Hierarchy | Entity tree, multi-select, drag-drop reparent, search filter |
| Inspector | Per-component property editor, custom editors for known types, undo/redo per property |
| Asset Browser | Folder tree, thumbnail preview, import settings dialog, drag to scene/hierarchy |
| Console | Engine logs, script errors/warnings, filter by level, double-click → open file |
| Build/Run | One-click: `dotnet build` → copy to output → launch `Game.exe` |
| Hot Reload | "Reload Scripts" button → calls `Engine_ScriptReload()` |

## Project Settings (`.geproj`)
- Engine version, start scene, script project path
- Physics: gravity 2D/3D, layer collision matrix
- Render: shadows, MSAA, vsync
- Layers/tags for collision filtering