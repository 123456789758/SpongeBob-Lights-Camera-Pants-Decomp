// The file name is made up (the original's isn't known).
// The engine's global operator new/delete (on the memory manager's default heap) and a heap check.
// The functions keep their address names.
#include <stdlib.h>
#include "dolphin/os.h"
#include "game/movies/unk_800B3784.h"

extern Struct_800B4DA0* lbl_804E68D8;

int lbl_804E6700;

// 0x800056A0
void fn_800056A0() {
    free(malloc(0x400));
    lbl_804E6700 = OSCheckHeap(__OSCurrHeap);
}

// 0x800056D4
void fn_800056D4() {}

// 0x800056D8
void* operator new(size_t size) {
    return lbl_804E68D8->fn_800B50C0(size, 0);
}

// 0x80005704
void* operator new[](size_t size) {
    return lbl_804E68D8->fn_800B50C0(size, 0);
}

// 0x80005730
void operator delete(void* ptr) {
    lbl_804E68D8->fn_800B5974(ptr);
}

// 0x80005758
void operator delete[](void* ptr) {
    lbl_804E68D8->fn_800B5974(ptr);
}
