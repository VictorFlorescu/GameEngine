# GameEngine Rewrite — Overview

**Date:** 2026-12-23
**Commit Baseline:** `a2a3421`
**Approach:** A — C++ Engine DLL + Embedded .NET 8 + Avalonia Editor

## Intent
Build a commercial-grade 2D/3D game engine for solo dev shipping games on Windows (later Linux/macOS/consoles).
- C++ core for perf-critical systems (render, physics, ECS, audio)
- C# scripting via embedded .NET 8 for gameplay logic
- Avalonia editor for visual scene editing, asset management, debugging
- Physics: Jolt (3D) + Box2D (2D)

## Goals / Non-Goals / Anti-Goals

### Goals (v1)
| Goal | Metric |
|------|--------|
| Engine as loadable `Engine.dll` | Game exe links only Engine.dll + .NET runtime |
| C# scripts compile to `Game.dll` | Zero C++ recompile for gameplay changes |
| Avalonia editor edits scenes | Drag-drop entities, edit components, save `.scene` |
| Jolt + Box2D behind unified Physics API | Same raycast/query code works 2D/3D |
| Asset pipeline: import → runtime format | Textures→GPU, Models→mesh buffers, Audio→streams |
| Scene serialization (binary + text) | Fast load, diffable text for git |
| Headless test runner | CI runs physics/logic tests without GPU |

### Non-Goals (v1)
- Linux/macOS editor, consoles, visual scripting, networking, asset store, custom shader graph

### Anti-Goals
- Writing own UI framework, physics, C# binder, multiple scripting languages, premature optimization

## Constraints
- Solo dev → clear module boundaries
- Windows first → Win32 windowing initially, abstract behind interface
- .NET 8 embedding → `nethost`/`hostfxr`, AOT for shipping
- Existing C++ codebase → wrap, don't rewrite (ECS, SceneManager, Application, 7 systems)
- Commercial games → MIT/BSD/zlib deps only
- 60 FPS minimum → 16ms frame budget