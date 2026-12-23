#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

ENGINE_API SoundHandle Audio_Play(const char* assetPath, const Vec3* position, float volume);
ENGINE_API void Audio_Stop(SoundHandle handle);
ENGINE_API void Audio_SetVolume(SoundHandle handle, float volume);

#ifdef __cplusplus
}
#endif
