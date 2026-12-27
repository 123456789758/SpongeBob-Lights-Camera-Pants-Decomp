// The file name is made up (the original's isn't known).
// The game's save: two streams of its data (the one saved and the one played), and copying one to
// the other; and the format of its date. The names are made up.
#include "game/system/unk_800D4714.h"
#include <stdlib.h>

// The format of the date a save was made
const char* lbl_804E57D8 = "%d %b %y, %I:%M%p";

// 0x800D4714
// Makes room for size bytes in each of the save's streams
bool Struct_800D49D8::fn_800D4714(int size) {
    unk4 = static_cast<char*>(malloc(size * 2));
    unk0 = size;
    unk8.fn_80098F2C(unk4, 0, size);
    unk28.fn_80098F2C(unk4 + size, 0, size);
    return true;
}

// 0x800D4788
void Struct_800D49D8::fn_800D4788() {
    free(unk4);
    unk4 = 0;
    unk8.fn_80098F2C(0, 0, 0);
    unk28.fn_80098F2C(0, 0, 0);
    unk0 = 0;
}

// 0x800D47F0
// The save's streams (made the first time they're asked for)
Struct_800D49D8* fn_800D47F0() {
    static Struct_800D49D8 lbl_804C30FC;
    return &lbl_804C30FC;
}

// 0x800D4848
Struct_800D49D8::~Struct_800D49D8() {}

// 0x800D48AC
// Copies one of the save's streams to the other, and goes back to the start of both
void Struct_800D49D8::fn_800D48AC(bool toSecond) {
    if (toSecond) {
        unk8.fn_vtC(0, 0);
        unk28.unk10 = 0;
        unk28.unk14 = 0;
        const char* data = unk8.unk1C;
        unk28.fn_vt1C(data, unk8.fn_vt14());
        unk28.fn_vtC(0, 0);
    } else {
        unk28.fn_vtC(0, 0);
        unk8.unk10 = 0;
        unk8.unk14 = 0;
        const char* data = unk28.unk1C;
        unk8.fn_vt1C(data, unk28.fn_vt14());
        unk8.fn_vtC(0, 0);
    }
}

// 0x800D49D8
Struct_800D49D8::Struct_800D49D8() {
    unk4 = 0;
    unk0 = 0;
}
