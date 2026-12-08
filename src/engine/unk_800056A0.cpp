// The file name is made up (the original's isn't known).
// The engine's global operator new/delete (on the memory manager's default heap) and a heap check.
// The functions keep their address names.
// NON-MATCHING: all 6 functions match.
#include <stdlib.h>
#include "dolphin/os.h"

// The memory manager (0x800B50C0 onwards)
void* fn_800B50C0(void* heap, unsigned long size, int flags);
void fn_800B5974(void* heap, void* ptr);
extern void* lbl_804E68D8;

int lbl_804E6700;

void fn_800056A0() {
    free(malloc(0x400));
    lbl_804E6700 = OSCheckHeap(__OSCurrHeap);
}

void fn_800056D4() {}

void* operator new(size_t size) {
    return fn_800B50C0(lbl_804E68D8, size, 0);
}

void* operator new[](size_t size) {
    return fn_800B50C0(lbl_804E68D8, size, 0);
}

void operator delete(void* ptr) {
    fn_800B5974(lbl_804E68D8, ptr);
}

void operator delete[](void* ptr) {
    fn_800B5974(lbl_804E68D8, ptr);
}
