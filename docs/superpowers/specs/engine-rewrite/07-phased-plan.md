# GameEngine Rewrite — Phased Implementation Plan

## Phase 0: Foundation (Weeks 1-2)
- [ ] CMake: split into `Engine.dll` + `Game.exe` + `Editor.exe`
- [ ] C API surface in `include/Engine/` (opaque handles, no C++ types)
- [ ] Embed .NET 8 host (`nethost` + `hostfxr`)
- [ ] Basic marshaling: Entity, Transform, primitive components
- [ ] Smoke test: `Game.dll` with empty `Update(dt)` runs

## Phase 1: Core Systems Port (Weeks 3-6)
- [ ] ECS → C API (Create/Destroy, Add/Get/Remove component, Query)
- [ ] Scene → C API (Load/Save, entity hierarchy, prefabs)
- [ ] Render → C API (DrawMesh, DrawSprite, Camera, Material)
- [ ] Input → C API (Action map, IsPressed, GetAxis)
- [ ] Audio → C API (Play, Stop, SetVolume, Spatial)
- [ ] Asset → C API (Load, Reload, Watch for changes)

## Phase 2: Physics Integration (Weeks 7-9)
- [ ] Box2D v3 wrapper (2D bodies, colliders, queries, contacts)
- [ ] Jolt wrapper (3D bodies, shapes, character controller, raycasts)
- [ ] Unified Physics C API (BodyDesc, Raycast, Overlap)
- [ ] Physics debugging draw (ImGui → Editor viewport)

## Phase 3: Animation & Particles (Weeks 10-11)
- [ ] Skeletal animation (glTF import, blend tree, IK)
- [ ] Sprite animation (atlas, frame rate, events)
- [ ] Particle system (GPU compute emitters, forces, trails)

## Phase 4: Editor MVP (Weeks 12-16)
- [ ] Avalonia project setup + Engine.dll P/Invoke
- [ ] SceneView (viewport, gizmos, camera controls)
- [ ] Hierarchy + Inspector (component editing, undo/redo)
- [ ] Asset Browser (import, preview, drag-drop to scene)
- [ ] Project settings + Build/Run buttons
- [ ] Console + Log view
- [ ] Scene save/load → `.scene` format

## Phase 5: Scripting Polish (Weeks 17-18)
- [ ] Component attributes (`[Component]`, `[SerializeField]`)
- [ ] System base class (`ScriptSystem`, `OnUpdate`, `Query`)
- [ ] Hot reload: AssemblyLoadContext swap, state preservation
- [ ] Debug: breakpoints, watch, call stack (via .NET debugging API)

## Phase 6: Asset Pipeline (Weeks 19-21)
- [ ] Background import queue (thread pool)
- [ ] Texture → KTX2 (BC7/ASTC), Model → custom binary, Audio → Opus
- [ ] AssetDatabase (SQLite, guid-based, dependency tracking)
- [ ] `.gepak` packer + runtime mount
- [ ] Shader compiler (HLSL → DXIL/SPIRV + reflection)

## Phase 7: Shipping & Polish (Weeks 22-24)
- [ ] AOT publishing pipeline (`dotnet publish --self-contained`)
- [ ] Profiler integration (Tracy / custom)
- [ ] Crash reporter (minidump + upload)
- [ ] Documentation + samples (2D platformer, 3D FPS)
- [ ] CI: Windows build, test, package

## Milestone Gates
| Milestone | Demo |
|-----------|------|
| Phase 0 | Empty `Game.exe` runs, prints "Hello from C#" |
| Phase 1 | Spinning cube with C# script controlling transform |
| Phase 2 | 2D platformer physics + 3D character controller |
| Phase 4 | Editor opens, edits scene, saves, runs game |
| Phase 5 | Hot reload works: change script, see change live |
| Phase 7 | `dotnet publish` → standalone `.exe` + `.gepak` runs |