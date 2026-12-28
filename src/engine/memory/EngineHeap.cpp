// The file name is made up (the original's isn't known).
// The memory manager: made on start-up and freed on shut-down, allocating from it, freeing to it
// and checking it. The names are made up; unknown things keep their address names.
#include "engine/memory/EngineHeap.h"
#include "game/movies/HVQM4PlayerEx.h"
#include <new>
#include <stdlib.h>

void InitCrtHeap();
void ExitCrtHeap();

MemoryManager* g_memoryManager;

// 0x8009597C
void InitMemory() {
    InitCrtHeap();
    g_memoryManager = new (malloc(sizeof(MemoryManager))) MemoryManager;
}

// 0x800959B8
void ShutdownMemory() {
    g_memoryManager->~MemoryManager();
    free(g_memoryManager);
    g_memoryManager = 0;
    ExitCrtHeap();
}

// 0x800959F4
void* MemAlloc(int a_size, int a_flags) {
    return g_memoryManager->Alloc(a_size, a_flags);
}

// 0x80095A24
void MemFree(void* a_memory) {
    g_memoryManager->Free(a_memory);
}

// 0x80095A4C
void MemCheck() {
    g_memoryManager->Check();
}
