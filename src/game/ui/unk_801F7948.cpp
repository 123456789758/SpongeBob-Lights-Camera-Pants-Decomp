// The file name is made up (the original's isn't known).
// The display object's update part, which draws its GUI every frame, and the script functions of
// the display object: showing it, its GUI module and which menu buttons are pressed. The names are
// made up.

#include "game/ui/unk_801F7948.h"
#include "game/ui/unk_801F85F0.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/system/unk_800C5BDC.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/memory/unk_8009597C.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>

extern gmFunctionEntry lbl_8039F288[];
// unk_80020014.cpp
extern RwCamera* lbl_804E6754;
// unk_801F377C.cpp
extern void (*lbl_804E6A70)();
// unk_801FD298.cpp
extern const char* lbl_804E5E68;

// 0x801F7948
// Makes the update part of a display object
Struct_801F79D4* fn_801F7948(Struct_801F85F0* owner, Struct_801F86B0_Data* data) {
    Struct_801F79D4* p = new (fn_800959F4(sizeof(Struct_801F79D4), 0)) Struct_801F79D4;
    p->fn_vt10(owner);
    fn_801F8538(lbl_804E6770);
    return p;
}

// 0x801F79D4
// Releases it
void Struct_801F79D4::fn_vt0C() {
    this->~Struct_801F79D4();
    fn_80095A24(this);
}

// 0x801F7A18
bool Struct_801F79D4::fn_vt14() {
    return true;
}

// 0x801F7A20
void Struct_801F79D4::fn_vt18() {
}

// 0x801F7A24
// Draws its object's GUI
void Struct_801F79D4::fn_vt2C(float dt) {
    if (Struct_80023F8C::unk4 != 0) {
        static_cast<Struct_801F85F0*>(Struct_80023F8C::unk4)->fn_801F8800(dt);
    }
}

// 0x801F7A50
// Script: DisplayEnable(enable)
int fn_801F7A50(gmThread* a_thread) {
    Struct_801F85F0* o = (Struct_801F85F0*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        GM_INT_PARAM(enable, 0, 1);
        o->unk78 = enable != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F7AC8
// Script: GetDisplayModule()
int fn_801F7AC8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_801F85F0* display = static_cast<Struct_801F85F0*>(o);
        if (display != 0) {
            a_thread->PushUser(display->unk7C->fn_801E59C4());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// Whether a menu button was pressed for the thread's display object (not while the game's menu is
// up)
// NON-MATCHING: first draft
inline bool fn_displayButtonPressed(gmThread* a_thread, int bit) {
    Struct_800C8D3C* screen = fn_800213F0(lbl_804E674C);
    if (screen != 0) {
        Struct_8002A6E8* m = screen->fn_8006202C("FSMDisplayModule");
        if (m != 0 && m->unkC) {
            return false;
        }
    }
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_801F85F0* display = static_cast<Struct_801F85F0*>(o);
        if (display != 0 && display->unk79 && (o != 0 ? o->unk34 : 0) != 0) {
            return lbl_804C30D8.fn_pressed(bit);
        }
    }
    return false;
}

// 0x801F7B74
// Script: IsButtonPressed_UP()
int fn_801F7B74(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_displayButtonPressed(a_thread, 0)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F7CEC
// Script: IsButtonPressed_DOWN()
int fn_801F7CEC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_displayButtonPressed(a_thread, 1)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F7E64
// Script: IsButtonPressed_LEFT()
int fn_801F7E64(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_displayButtonPressed(a_thread, 2)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F7FDC
// Script: IsButtonPressed_RIGHT()
int fn_801F7FDC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_displayButtonPressed(a_thread, 3)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F8154
// Script: IsButtonPressed_SELECT()
int fn_801F8154(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_displayButtonPressed(a_thread, 13)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F82CC
// Script: IsButtonPressed_BACK()
int fn_801F82CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_displayButtonPressed(a_thread, 16)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801F8444
// Script: SetInputEnabled(enabled)
int fn_801F8444(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(enabled, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_801F85F0* display = static_cast<Struct_801F85F0*>(o);
        if (display != 0) {
            if (enabled == 1) {
                display->unk79 = true;
            } else {
                display->unk79 = false;
            }
        }
    }
    return GM_OK;
}

// 0x801F84C4
// Script: IsInputEnabled()
int fn_801F84C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_801F85F0* display = static_cast<Struct_801F85F0*>(o);
        if (display != 0) {
            a_thread->PushInt(display->unk79);
        }
    }
    return GM_OK;
}

// 0x801F8538
// Registers the display object's script functions
void fn_801F8538(gmMachine* machine) {
    machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039F288, 10);
}

// 0x801F8588
Struct_801F79D4::~Struct_801F79D4() {
}

gmFunctionEntry lbl_8039F288[] = {
    {"DisplayEnable", fn_801F7A50},
    {"GetDisplayModule", fn_801F7AC8},
    {"IsButtonPressed_UP", fn_801F7B74},
    {"IsButtonPressed_DOWN", fn_801F7CEC},
    {"IsButtonPressed_LEFT", fn_801F7E64},
    {"IsButtonPressed_RIGHT", fn_801F7FDC},
    {"IsButtonPressed_SELECT", fn_801F8154},
    {"IsButtonPressed_BACK", fn_801F82CC},
    {"SetInputEnabled", fn_801F8444},
    {"IsInputEnabled", fn_801F84C4},
};
