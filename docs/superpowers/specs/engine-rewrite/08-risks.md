# GameEngine Rewrite — Risk Register

| Risk | Likelihood | Impact | Mitigation |
|------|------------|--------|------------|
| .NET embedding API changes | Low | High | Pin .NET 8 LTS; abstract behind `ScriptingHost` interface |
| Jolt/Box2D API mismatch | Medium | Medium | Thin wrapper; integration tests for each feature |
| Avalonia rendering in engine viewport | Medium | High | Prototype D3D11 interop in Phase 0; fallback: CPU copy |
| Hot reload state corruption | High | High | Explicit `OnBeforeReload`/`OnAfterReload`; serialization round-trip test |
| Solo dev burnout | High | Fatal | Time-box phases; ship playable demo every 4 weeks |
| C++/C# marshaling perf | Medium | Medium | Blittable structs; batch calls; profile before optimize |
| Asset pipeline complexity | Medium | High | Start simple (loose files); add `.gepak` last |
| CMake cross-platform later | Low | Medium | Abstract platform code behind interfaces from Day 1 |
| Shader backend migration | Low | Medium | Keep raylib backend swappable; data-driven pipeline |
| Editor-engine sync bugs | Medium | High | Same C API for both; integration tests for edit-mode |

## Burnout Prevention (Critical)
- **Hard stop**: 40h/week max on engine
- **Demo Fridays**: Every Friday, playable build showing that week's work
- **Scope creep**: New features go to backlog, not current phase
- **Pair with game dev**: Build a real game alongside (forces prioritization)

## Technical Debt Budget
- Max 20% time on refactoring per phase
- `TODO:` comments must have GitHub issue link
- No "fix later" without issue