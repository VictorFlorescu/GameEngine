#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum AssetType { AssetType_Texture, AssetType_Mesh, AssetType_Audio, AssetType_Shader, AssetType_Material, AssetType_Prefab, AssetType_Scene } AssetType;
ENGINE_API AssetHandle Asset_Load(AssetType type, const char* path);
ENGINE_API void Asset_Unload(AssetHandle handle);
ENGINE_API void Asset_Reload(AssetHandle handle);

#ifdef __cplusplus
}
#endif
