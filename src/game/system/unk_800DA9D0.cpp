// The file name is made up (the original's isn't known).
// A room that holds off starting while the loading screen is up. The names are made up.
#include "game/system/unk_800DA9D0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/system/unk_80020014.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800D1A88.h"
#include "game/menus/unk_801F8B5C.h"

// 0x800DA9D0
Struct_800DA9D0::Struct_800DA9D0(Struct_8005DF84* world, Struct_8006E550_Data* data)
    : Struct_8006E550(world, data) {
    unk9C = false;
}

// 0x800DAA1C
Struct_800DA9D0::~Struct_800DA9D0() {
}

// 0x800DAA84
// Whether it can be played in: not while the loading screen's still up
bool Struct_800DA9D0::fn_vt38() {
    Struct_80061FC8* screen = (Struct_80061FC8*)fn_800213F0(1);
    if (screen != 0) {
        Struct_801F8B5C* loading = (Struct_801F8B5C*)screen->fn_8006202C("SBLoadingModule");
        if (loading != 0 && !loading->fn_801FCAE8(false)) {
            return false;
        }
    }
    return fn_vt3C();
}

// 0x800DAAFC
// Starts it (when the level has started)
void Struct_800DA9D0::fn_vt40() {
    if (!static_cast<Struct_800CB2A0*>(lbl_804E67C8)->unk1C0) {
        unk9C = true;
        return;
    }
    Struct_8006E550::fn_vt40();
}

// 0x800DAB38
// Starts it now if it was put off
void Struct_800DA9D0::fn_800DAB38() {
    if (unk9C) {
        Struct_8006E550::fn_vt40();
        unk9C = false;
    }
}
