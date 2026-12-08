// The file name is made up (the original's isn't known).
// The engine heap: made on start-up and freed on shut-down, allocating from it, freeing to it and
// checking it. The names are made up.
// NON-MATCHING: all 5 functions match.
#include "engine/unk_8009597C.h"
#include <stdlib.h>

void fn_800056A0();
void fn_800056D4();

// The memory manager: making and freeing a heap, allocating from and freeing to it, and checking it
extern "C" {
void* fn_800B4DA0(void* heap);
void fn_800B4E88(void* heap, int);
void fn_800B5A20(void* heap);
}
void* fn_800B50C0(void* heap, unsigned long size, int flags);
void fn_800B5974(void* heap, void* ptr);

void* lbl_804E68D8;

void fn_8009597C() {
    fn_800056A0();
    void* heap = malloc(0x1C8);
    if (heap != 0) {
        heap = fn_800B4DA0(heap);
    }
    lbl_804E68D8 = heap;
}

void fn_800959B8() {
    fn_800B4E88(lbl_804E68D8, -1);
    free(lbl_804E68D8);
    lbl_804E68D8 = 0;
    fn_800056D4();
}

void* fn_800959F4(int size, int flags) {
    return fn_800B50C0(lbl_804E68D8, size, flags);
}

void fn_80095A24(void* p) {
    fn_800B5974(lbl_804E68D8, p);
}

void fn_80095A4C() {
    fn_800B5A20(lbl_804E68D8);
}
