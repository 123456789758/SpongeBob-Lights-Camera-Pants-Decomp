// The file name is made up (the original's isn't known).
// Starts the engine's systems in turn, and shuts them down in the opposite order. The names are
// made up; unknown things keep their address names.
#include "engine/memory/EngineHeap.h"

extern "C" {
void InitFileSystem();
void ShutdownFileSystem();
void StringStartup();
void StringShutdown();
void QuatStartup();
void QuatShutdown();
}
void InitArchives();
void FreeArchives();
void InitModules();
void ShutdownModules();

// 0x800A0260
void InitSystems() {
    InitMemory();
    InitFileSystem();
    StringStartup();
    QuatStartup();
    InitArchives();
    InitModules();
}

// 0x800A0294
void ShutdownSystems() {
    ShutdownModules();
    FreeArchives();
    QuatShutdown();
    StringShutdown();
    ShutdownFileSystem();
    ShutdownMemory();
}
