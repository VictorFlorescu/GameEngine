#pragma once
#include "Types.h"

#ifdef __cplusplus
extern "C" {
#endif

ENGINE_API bool Input_IsActionPressed(const char* actionName);
ENGINE_API float Input_GetAxis(const char* axisName);
ENGINE_API void Input_RegisterAction(const char* actionName, int keyCode);
ENGINE_API void Input_RegisterAxis(const char* axisName, int negativeKey, int positiveKey);

#ifdef __cplusplus
}
#endif
