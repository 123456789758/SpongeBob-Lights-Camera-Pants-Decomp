// The file name is made up (the original's isn't known).
// An object's render part: drawn while it's shown (calling a function first), tinted, and lit by
// the (at most 4) lights in its room and near it; then the scripts' functions for it (IRenderType,
// IRenderEnable, IRenderObjectTint). The names are made up.
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/unk_80027490.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/world/unk_8006E550.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>

// The most lights a part takes from its room (the rest are the ones nearest it)
unsigned int lbl_804E54D8 = 2;

// The engine's vector and RenderWare's are laid out the same
static inline Struct_80007C74* fn_vector(RwV3d* v) {
    return reinterpret_cast<Struct_80007C74*>(v);
}

// The render part

// 0x80042014
Struct_80042090* fn_80042014(Struct_80021F3C* o, void (*draw)()) {
    Struct_80042090* p = (Struct_80042090*)fn_800959F4(sizeof(Struct_80042090), 0);
    new (p) Struct_80042090(0, 0x10);
    p->fn_vt10(o);
    p->unk28 = draw;
    return p;
}

// 0x80042090
Struct_80042090::Struct_80042090(Struct_80021F3C* o, unsigned int rooms) : Struct_8002CE84(o, rooms, 0) {
    unk38.unk0 = -1;
    unk28 = 0;
    unk30 = -1;
    unk2C_80 = true;
    unk2C_40 = false;
    unk2C_20 = false;
    unk2C_10 = true;
    unk2C_08 = false;
}

// 0x8004212C
void Struct_80042090::fn_vt0C() {
    this->~Struct_80042090();
    fn_80095A24(this);
}

// 0x80042170
bool Struct_80042090::fn_vt44() {
    if (unk2C_80) {
        if (unk28 != 0) {
            unk28();
        }
        if (unk2C_10) {
            unk2C_10 = false;
            fn_vt5C();
        }
        return true;
    }
    return false;
}

// 0x80042200
void Struct_80042090::fn_vt4C(bool on, unsigned char* rgba) {
    unk2C_08 = on;
    if (unk2C_08) {
        unsigned char* dst = unk34;
        *dst++ = *rgba++;
        *dst++ = *rgba++;
        *dst++ = *rgba++;
        *dst++ = *rgba++;
    }
}

// The rooms an object's in
static inline Struct_8006E550* fn_room(Struct_80021F3C* o, int i) {
    return o->unk60[i];
}

static inline unsigned int fn_min(unsigned int a, unsigned int b) {
    return a < b ? a : b;
}

// 0x80042248
void Struct_80042090::fn_vt5C() {
    if (!unk2C_20) {
        return;
    }
    Struct_80021F3C* o;
    unsigned int n = 0;
    unk38.unk0 = -1;
    o = Struct_80023F8C::unk4;
    if (o->unk5C == 0) {
        return;
    }
    // The room's lights first
    Struct_8006E550* room = fn_room(o, 0);
    unsigned int count = fn_min(lbl_804E54D8, room->unk6C.unk4);
    unsigned int i;
    for (i = 0; i < count; i++) {
        Struct_80027490* light = static_cast<Struct_80027490*>(fn_getObject(room->unk6C[i]));
        if (light != 0) {
            unk38.unk0b[n++] = light->unk78;
        }
    }
    // Then the ones nearest it
    Struct_80021F3C* near[4];
    Struct_80042090_Sphere s;
    fn_vt48(&s);
    for (int r = 0; r < o->unk5C; r++) {
        unsigned int found = fn_room(o, r)->fn_8006F4C0(s.unkC, near, 4 - n, fn_vector(&s.unk0));
        for (i = 0; i < found; i++) {
            if (unk38.fn_800AAD20(static_cast<Struct_80027490*>(near[i])->unk78) == -1) {
                unk38.unk0b[n++] = static_cast<Struct_80027490*>(near[i])->unk78;
                if (n == 4) {
                    break;
                }
            }
        }
        if (n == 4) {
            return;
        }
    }
}

// The scripts' functions (on objects with a render part)

static inline Struct_80042090* fn_renderPart(Struct_80021F3C* o) {
    return o->unk38;
}

// 0x800423D0
// IRenderType(): its render part's type (0 if it has none)
int fn_800423D0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_80042090* r = fn_renderPart(o);
        if (r != 0) {
            a_thread->PushInt(r->fn_vt40());
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800424A8
// IRenderEnable(on = 1): shows or hides it
int fn_800424A8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (fn_renderPart(o) != 0) {
            fn_renderPart(o)->fn_80023FD4(a_thread->ParamInt(0, 1) != 0);
            return GM_OK;
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
}

// 0x80042540
// IRenderObjectTint(on, r, g, b, a): tints it (or stops tinting it)
int fn_80042540(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (fn_renderPart(o) != 0) {
            GM_CHECK_INT_PARAM(on, 0);
            unsigned char rgba[4];
            if (on != 0) {
                GM_CHECK_INT_PARAM(r, 1);
                GM_CHECK_INT_PARAM(g, 2);
                GM_CHECK_INT_PARAM(b, 3);
                GM_CHECK_INT_PARAM(a, 4);
                rgba[0] = r;
                rgba[1] = g;
                rgba[2] = b;
                rgba[3] = a;
            }
            // volatile: the bool is written to the stack and read back for the call
            volatile bool tint = on != 0;
            fn_renderPart(o)->fn_vt4C(tint, rgba);
            return GM_OK;
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
}

gmFunctionEntry lbl_80393D48[] = {
    {"IRenderType", fn_800423D0},
    {"IRenderEnable", fn_800424A8},
    {"IRenderObjectTint", fn_80042540},
};

// 0x80042664
void fn_80042664(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393D48, 3);
}
