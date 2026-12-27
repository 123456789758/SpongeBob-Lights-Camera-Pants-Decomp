// The file name is made up (the original's isn't known).
// The first part of the game's screen: the level and the modules it runs. The names are made up.
#include "game/rendering/unk_801786C8.h"
#include "game/system/unk_800D5EF0.h"
#include "game/rendering/unk_80175B84.h"
#include "game/system/unk_800C5388.h"
#include "game/system/unk_800D1A88.h"
#include "game/menus/unk_802991A4.h"
#include "game/unk_ids.h"
#include "engine/input/unk_80029550.h"
#include "engine/system/unk_8002096C.h"

// The name the screen's flash display module goes by
const char* lbl_804E5A88 = "FSMDisplayModule";

// 0x8017990C
Struct_8017990C::Struct_8017990C() {
    unk10 = 0;
    unk14 = 0;
    unk20 = 0;
    unk24 = -1;
}

// 0x80179974
Struct_8017990C::~Struct_8017990C() {
}

// 0x801799E4
// Makes the display module and the level maker
void Struct_8017990C::fn_8002A754() {
    unk14 = new Struct_802991A4;
    fn_800620CC(unk14, Struct_8009A2A8(lbl_804E5A88));
    unk10 = new Struct_800D1A88;
    fn_800620CC(unk10, Struct_8009A2A8("Level"));
}

// 0x80179A9C
bool Struct_8017990C::fn_vt0C() {
    if (!Struct_80061FC8::fn_vt0C()) {
        return false;
    }
    fn_80179E80();
    unk20 = 0;
    return true;
}

// 0x80179AEC
// Stops everything (the HUD last) and lets go of the display, level and loading modules
bool Struct_8017990C::fn_vt18() {
    Struct_8002A6E8* hud = fn_8006202C("HUD");
    if (hud != 0) {
        fn_80062118(hud);
    }
    Struct_80061FC8::fn_vt18();
    if (hud != 0) {
        hud->fn_vt18();
    }
    if (unk14 != 0) {
        delete unk14;
        unk14 = 0;
    }
    if (unk10 != 0) {
        delete unk10;
        unk10 = 0;
    }
    Struct_8002A6E8* loading = fn_8006202C("SBLoadingModule");
    if (loading != 0) {
        fn_80062118(loading);
        delete loading;
    }
    return true;
}

// 0x80179C08
bool Struct_8017990C::fn_vt10(float dt) {
    return Struct_80061FC8::fn_vt10(dt);
}

// 0x80179C28
// Loads a scene (only from the idle and loading states)
bool Struct_8017990C::fn_vt24(const char* name, int index) {
    unk24 = -1;
    fn_800C5388().fn_800C5434("sceneIndex", index);
    bool ok = false;
    if (unk20 == 0 || unk20 == 1) {
        if (unk20 == 0) {
            if (fn_vt2C(2)) {
                ok = unk10->fn_vt24(name);
            }
        } else if (unk20 == 1) {
            ok = unk10->fn_vt24(name);
        }
    }
    if (ok) {
        unk24 = index;
    }
    return ok;
}

// 0x80179D24
void Struct_8017990C::fn_vt28() {
    unk10->fn_vt28();
    fn_vt2C(0);
    fn_setRenderState(1, 0);
}

// 0x80179D90
void Struct_8017990C::fn_80179D90() {
    fn_setSystemActive(unk10, false);
}

// 0x80179DCC
bool Struct_8017990C::fn_80179DCC(int state) {
    switch (state) {
    case 0:
        break;
    case 1:
        if (unk20 != 0 || fn_8006202C("SBLoadingModule") == 0) {
            return false;
        }
        break;
    case 2:
        if (unk20 != 0 && unk20 != 1) {
            return false;
        }
        break;
    case 3:
        if (unk20 == 1 || unk20 == 0) {
            return false;
        }
        break;
    default:
        return false;
    }
    return true;
}

// 0x80179E80
// Hides every system
void Struct_8017990C::fn_80179E80() {
    Struct_80049D3C_Iter<Struct_8002A6E8> it;
    Struct_80008A8C* list = &unk4;
    for (it.fn_begin(list); it.fn_valid(); ++it) {
        fn_setSystemActive(*it, false);
        fn_setSystemShown(*it, false);
    }
}

// 0x80179F2C
// Stops the first pad's rumble. Defined last: the game calls it rather than inlining it (it's
// probably from the other half of the screen's file)
void Struct_8017990C::fn_80179F2C() {
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, -1);
    if (pad != 0) {
        pad->fn_80029F74(0, 0);
        pad->fn_80029F74(0, 1);
        pad->fn_setRumble(0, 0.0f);
        pad->fn_setRumble(1, 0.0f);
    }
}
