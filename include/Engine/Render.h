#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

ENGINE_API void Render_BeginFrame(EngineEntity cameraEntity);
ENGINE_API void Render_DrawMesh(MeshHandle mesh, const Transform3D* transform, MaterialHandle material);
ENGINE_API void Render_DrawSprite(TextureHandle texture, const Rect* srcRect, const EngineColor* color, const Transform2D* transform);
ENGINE_API void Render_EndFrame();

#ifdef __cplusplus
}
#endif
