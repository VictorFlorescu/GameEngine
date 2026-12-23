#pragma once
#include <string>
#include <hostfxr.h>
#include <coreclr_delegates.h>

class DotNetHost {
public:
    DotNetHost() = default;
    ~DotNetHost() { Shutdown(); }

    bool Initialize(const wchar_t* runtimeConfigPath);
    void Shutdown();

    // Load assembly and get a native-callable function pointer to a static method.
    bool LoadAssemblyAndGetFunction(const wchar_t* assemblyPath,
                                    const wchar_t* typeName,
                                    const wchar_t* methodName,
                                    void** functionPointer);

    // Hot reload hook (Phase 5): unload the current AssemblyLoadContext.
    bool UnloadAssemblyContext();

private:
    hostfxr_handle m_context = nullptr;
    void* m_hostfxrLib = nullptr;
    using HostFxrInitFn = int(*)(const char_t*, const hostfxr_initialize_parameters*, hostfxr_handle*);
    using HostFxrGetDelegateFn = int(*)(hostfxr_handle, hostfxr_delegate_type, void**);
    using HostFxrCloseFn = int(*)(hostfxr_handle);
    using LoadAssemblyFn = load_assembly_and_get_function_pointer_fn;
    LoadAssemblyFn m_loadAssemblyFunc = nullptr;
    HostFxrCloseFn m_closeFn = nullptr;
};
