// The file name is made up (the original's isn't known).
// The global operator new and delete (from the memory manager), and setting up the C heap. The
// names are made up, except for the operators; unknown things keep their address names.
#include <stdlib.h>
#include "dolphin/os.h"
#include "game/movies/HVQM4PlayerEx.h"

extern MemoryManager* g_memoryManager;

int g_crtHeapFreeBytes;

// 0x800056A0
// Makes the C library's heap (by using it once) and notes how much of it is free
void InitCrtHeap() {
    free(malloc(0x400));
    g_crtHeapFreeBytes = OSCheckHeap(__OSCurrHeap);
}

// 0x800056D4
void ExitCrtHeap() {}

// 0x800056D8
void* operator new(size_t a_size) {
    return g_memoryManager->Alloc(a_size, 0);
}

// 0x80005704
void* operator new[](size_t a_size) {
    return g_memoryManager->Alloc(a_size, 0);
}

// 0x80005730
void operator delete(void* a_memory) {
    g_memoryManager->Free(a_memory);
}

// 0x80005758
void operator delete[](void* a_memory) {
    g_memoryManager->Free(a_memory);
}
