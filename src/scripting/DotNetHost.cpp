#include "DotNetHost.h"
#include <nethost.h>
#include <coreclr_delegates.h>
#include <hostfxr.h>
#include <iostream>
#include <filesystem>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
static void* load_library(const char_t* path) { return (void*)LoadLibraryW(path); }
static void* get_export(void* lib, const char* name) { return (void*)GetProcAddress((HMODULE)lib, name); }
#else
#include <dlfcn.h>
static void* load_library(const char_t* path) { return dlopen(path, RTLD_LAZY | RTLD_LOCAL); }
static void* get_export(void* lib, const char* name) { return dlsym(lib, name); }
#endif

bool DotNetHost::Initialize(const wchar_t* runtimeConfigPath) {
    if (m_context) return true;

    // 1. Locate hostfxr
    char_t buffer[2048];
    size_t bufferSize = sizeof(buffer) / sizeof(char_t);
    int rc = get_hostfxr_path(buffer, &bufferSize, nullptr);
    if (rc != 0) {
        std::cerr << "get_hostfxr_path failed: " << rc << "\n";
        return false;
    }

    // 2. Load hostfxr library
    void* lib = load_library(buffer);
    if (!lib) {
        std::cerr << "load_library failed for hostfxr\n";
        return false;
    }

    // 3. Get exports
    auto initFn = (HostFxrInitFn)get_export(lib, "hostfxr_initialize_for_runtime_config");
    auto getDelegate = (HostFxrGetDelegateFn)get_export(lib, "hostfxr_get_runtime_delegate");
    auto closeFn = (HostFxrCloseFn)get_export(lib, "hostfxr_close");
    if (!initFn || !getDelegate) {
        std::cerr << "hostfxr exports missing\n";
        return false;
    }

    // 4. Initialize hostfxr
    hostfxr_initialize_parameters params = {};
    params.size = sizeof(hostfxr_initialize_parameters);
    rc = initFn(runtimeConfigPath, &params, &m_context);
    if (rc != 0 || !m_context) {
        std::cerr << "hostfxr_initialize_for_runtime_config failed: " << rc << "\n";
        m_context = nullptr;
        return false;
    }

    // 5. Get load_assembly_and_get_function_pointer delegate
    rc = getDelegate(m_context, hdt_load_assembly_and_get_function_pointer, (void**)&m_loadAssemblyFunc);
    if (rc != 0 || !m_loadAssemblyFunc) {
        std::cerr << "get_delegate load_assembly_and_get_function_pointer failed: " << rc << "\n";
        Shutdown();
        return false;
    }

    m_hostfxrLib = lib;
    m_closeFn = closeFn;
    return true;
}

bool DotNetHost::LoadAssemblyAndGetFunction(const wchar_t* assemblyPath,
                                            const wchar_t* typeName,
                                            const wchar_t* methodName,
                                            void** functionPointer) {
    if (!m_loadAssemblyFunc) return false;
    std::wstring fullPath = std::filesystem::absolute(assemblyPath).wstring();
    int rc = m_loadAssemblyFunc(fullPath.c_str(), typeName, methodName,
                                UNMANAGEDCALLERSONLY_METHOD, nullptr, functionPointer);
    if (rc != 0) {
        std::wcerr << L"LoadAssemblyAndGetFunction failed: " << rc << L" for " << methodName << L"\n";
        return false;
    }
    return true;
}

bool DotNetHost::UnloadAssemblyContext() {
    // Hot reload not implemented in Phase 0 (see plan Global Constraints 5)
    return false;
}

void DotNetHost::Shutdown() {
    m_loadAssemblyFunc = nullptr;
    if (m_context) {
        if (m_closeFn) m_closeFn(m_context);
        m_context = nullptr;
    }
    m_hostfxrLib = nullptr;
    m_closeFn = nullptr;
}
