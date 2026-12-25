// The file name is made up (the original's isn't known).
// The credits screen's mode part: it loads the credits' font, leaves when a button is pressed or
// when the script asks, and registers that script function. The names are made up.

#include <math.h>
#include <new>

#include "game/menus/unk_802A6B50.h"
#include "engine/system/unk_80020014.h"
#include "engine/memory/unk_8009597C.h"
#include "gmMachine.h"
#include "engine/input/unk_80029550.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DAB78.h"
#include "game/unk_ids.h"
#include "gmThread.h"

extern gmFunctionEntry lbl_804E6288[1];

// 0x802A6B50
Struct_802A6B50::~Struct_802A6B50() {
}

// The constructor loads the credits' font
inline Struct_802A6B50::Struct_802A6B50() : Struct_8002CE84(0, 4, 0) {
    // NON-MATCHING: first draft
    fn_80020510("sbcredits.fon");
}

// 0x802A6BB8
Struct_802A6B50* fn_802A6BB8(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_802A6B50* part = (Struct_802A6B50*)fn_800959F4(sizeof(Struct_802A6B50), 0);
    new (part) Struct_802A6B50;
    part->fn_vt10(o);
    fn_802A6DE0(lbl_804E6770);
    return part;
}

// 0x802A6C64
void Struct_802A6B50::fn_vt0C() {
    this->~Struct_802A6B50();
    fn_80095A24(this);
}

// 0x802A6CA8
bool Struct_802A6B50::fn_vt14() {
    return true;
}

// 0x802A6CB0
void Struct_802A6B50::fn_vt2C(float dt) {
    for (int i = 0; i < 4; i++) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
        if (pad != 0) {
            bool pressed = pad->unk18 != 0 && pad->unk18 != pad->unk14;
            if (pressed) {
                fn_800DAB80(0);
            }
        }
    }
}

// The credits' mode part of a script thread's object (0 if it isn't one)
static inline Struct_8002CE84* fn_thisCredits(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x8B) {
        return 0;
    }
    return o->unk34;
}

// 0x802A6D38
// Script: leaves the credits
int fn_802A6D38(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8002CE84* part = fn_thisCredits(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    fn_800DAB80(0);
    return GM_OK;
}

gmFunctionEntry lbl_804E6288[1] = {
    {"CreditsManager_ExitCredits", fn_802A6D38},
};

// 0x802A6DE0
void fn_802A6DE0(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_804E6288, 1);
}
