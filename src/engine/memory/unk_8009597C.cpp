// The file name is made up (the original's isn't known).
// The engine heap: made on start-up and freed on shut-down, allocating from it, freeing to it and
// checking it. The names are made up.
#include "engine/memory/unk_8009597C.h"
#include "game/movies/unk_800B3784.h"
#include <new>
#include <stdlib.h>

void fn_800056A0();
void fn_800056D4();

Struct_800B4DA0* lbl_804E68D8;

// 0x8009597C
void fn_8009597C() {
    fn_800056A0();
    lbl_804E68D8 = new (malloc(sizeof(Struct_800B4DA0))) Struct_800B4DA0;
}

// 0x800959B8
void fn_800959B8() {
    lbl_804E68D8->~Struct_800B4DA0();
    free(lbl_804E68D8);
    lbl_804E68D8 = 0;
    fn_800056D4();
}

// 0x800959F4
void* fn_800959F4(int size, int flags) {
    return lbl_804E68D8->fn_800B50C0(size, flags);
}

// 0x80095A24
void fn_80095A24(void* p) {
    lbl_804E68D8->fn_800B5974(p);
}

// 0x80095A4C
void fn_80095A4C() {
    lbl_804E68D8->fn_800B5A20();
}
