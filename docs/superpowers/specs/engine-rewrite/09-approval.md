# GameEngine Rewrite — Approval

## Review This Document

**Respond with one of:**
- `approved` — I'll write the implementation plan (invoke `superpowers:writing-plans`)
- `changes: <specific feedback>` — I'll update and re-send
- `split: <topic>` — Break off a sub-design (e.g., "physics only")

## What Gets Built After Approval

Once approved, this design is committed to:
```
docs/superpowers/specs/engine-rewrite/
├── 00-overview.md
├── 01-architecture.md
├── 02-scripting.md
├── 03-physics.md
├── 04-rendering-assets.md
├── 05-editor.md
├── 06-project-structure.md
├── 07-phased-plan.md
├── 08-risks.md
└── 09-approval.md
```

Then I invoke `superpowers:writing-plans` to create the detailed task breakdown for Phase 0.

---

## Quick Reference: Key Decisions Locked In

| Decision | Choice |
|----------|--------|
| Architecture | C++ Engine.dll + Embedded .NET 8 + Avalonia Editor |
| Physics 2D | Box2D v3 (MIT) |
| Physics 3D | Jolt Physics (BSD-3) |
| Scripting | C# via .NET 8 embedding (`hostfxr`) |
| Editor UI | Avalonia (cross-platform, native) |
| Hot Reload | AssemblyLoadContext swap (deferred to Phase 5) |
| Asset Format | Loose files dev → `.gepak` shipping |
| Scene Format | Binary + JSON sidecar |
| Shader Language | HLSL → DXIL/SPIRV |
| Platforms | Windows first, Linux/macOS later |
| License | MIT/BSD/zlib deps only |

---

**Your call:** `approved` / `changes: ...` / `split: ...`