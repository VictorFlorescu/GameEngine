#include <scripting/DotNetHost.h>
#include <Engine/Scripting.h>
#include <string>
#include <iostream>
#include <filesystem>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

using UpdateFn = void(*)(float);
using ShutdownFn = void(*)();

static DotNetHost g_dotnetHost;
static bool g_initialized = false;
static UpdateFn g_updateFn = nullptr;
static ShutdownFn g_shutdownFn = nullptr;

static std::wstring Widen(const char* s) {
#ifdef _WIN32
    int wlen = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring out(wlen, 0);
    MultiByteToWideChar(CP_UTF8, 0, s, -1, out.data(), wlen);
    out.resize(wlen > 0 ? wlen - 1 : 0);
    return out;
#else
    return std::wstring(s, s + std::strlen(s));
#endif
}

static std::filesystem::path ExeDir() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) return std::filesystem::path(buf).parent_path();
#endif
    return std::filesystem::current_path();
}

// Resolve a path relative to cwd first, then next to the host executable.
static std::wstring ResolvePath(const std::wstring& path) {
    std::filesystem::path p(path);
    if (std::filesystem::exists(p)) return std::filesystem::absolute(p).wstring();
    std::filesystem::path besideExe = ExeDir() / p;
    if (std::filesystem::exists(besideExe)) return std::filesystem::absolute(besideExe).wstring();
    return path;
}

extern "C" {

ENGINE_API bool Script_LoadAssembly(const char* path) {
    if (g_initialized) return true;
    if (!path) return false;

    std::wstring wpath = ResolvePath(Widen(path));

    std::wstring configPath = ResolvePath(L"Engine.runtimeconfig.json");
    if (!g_dotnetHost.Initialize(configPath.c_str())) {
        std::cerr << "DotNetHost initialization failed\n";
        return false;
    }

    // Assembly-qualified type name is required by hostfxr.
    const wchar_t* typeName = L"Game.GameEntry, Game";

    void* initFn = nullptr;
    if (!g_dotnetHost.LoadAssemblyAndGetFunction(wpath.c_str(), typeName, L"Initialize", &initFn)) {
        std::cerr << "Failed to load Initialize from " << path << "\n";
        return false;
    }

    void* updateFn = nullptr;
    if (!g_dotnetHost.LoadAssemblyAndGetFunction(wpath.c_str(), typeName, L"Update", &updateFn)) {
        std::cerr << "Failed to load Update from " << path << "\n";
        return false;
    }

    void* shutdownFn = nullptr;
    if (!g_dotnetHost.LoadAssemblyAndGetFunction(wpath.c_str(), typeName, L"Shutdown", &shutdownFn)) {
        std::cerr << "Failed to load Shutdown from " << path << "\n";
        return false;
    }

    g_updateFn = reinterpret_cast<UpdateFn>(updateFn);
    g_shutdownFn = reinterpret_cast<ShutdownFn>(shutdownFn);

    reinterpret_cast<void(*)()>(initFn)();

    g_initialized = true;
    return true;
}

ENGINE_API void Script_Update(float deltaTime) {
    if (g_updateFn) g_updateFn(deltaTime);
}

ENGINE_API void Script_UnloadAssembly() {
    if (g_shutdownFn) g_shutdownFn();
    g_updateFn = nullptr;
    g_shutdownFn = nullptr;
    g_dotnetHost.Shutdown();
    g_initialized = false;
}

ENGINE_API bool Script_Reload() {
    // Phase 0: not implemented (hot reload is Phase 5)
    return false;
}

}
