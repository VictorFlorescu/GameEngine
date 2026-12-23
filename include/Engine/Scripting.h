#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

ENGINE_API bool Script_LoadAssembly(const char* path);
ENGINE_API void Script_UnloadAssembly();
ENGINE_API void Script_Update(float deltaTime);
ENGINE_API bool Script_Reload();

#ifdef __cplusplus
}
#endif
