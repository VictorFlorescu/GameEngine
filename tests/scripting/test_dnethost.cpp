#include <scripting/DotNetHost.h>
#include <cassert>
#include <cstdio>
#include <filesystem>

int main() {
    DotNetHost host;
    bool ok = host.Initialize(L"runtime/Engine.runtimeconfig.json");
    assert(ok && "DotNetHost::Initialize failed");
    std::printf("DotNetHost initialized\n");

    // Game.dll is produced by Task 4; exercise the load path once it exists.
    const wchar_t* asmPath = nullptr;
    if (std::filesystem::exists("Game.dll")) asmPath = L"Game.dll";
    else if (std::filesystem::exists("build/bin/Debug/Game.dll")) asmPath = L"build/bin/Debug/Game.dll";

    if (asmPath) {
        void* initFn = nullptr;
        ok = host.LoadAssemblyAndGetFunction(asmPath, L"Game.GameEntry, Game", L"Initialize", &initFn);
        assert(ok && "LoadAssemblyAndGetFunction failed");
        assert(initFn != nullptr);
        using InitFn = void(*)();
        reinterpret_cast<InitFn>(initFn)();
    } else {
        std::printf("Game.dll not built yet (Task 4) - skipped assembly load\n");
    }

    host.Shutdown();
    return 0;
}
