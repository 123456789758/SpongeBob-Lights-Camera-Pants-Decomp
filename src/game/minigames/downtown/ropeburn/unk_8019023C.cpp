// Rope Burn: The winch's rope: the part that turns a winch object's drum, swings the rope under it
// and draws it with the lightning effect. The file name and the names in it are made up.
#include "game/minigames/downtown/ropeburn/unk_8019023C.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/effects/unk_800A6FC4.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int op);
}

// unk_800A6FC4.cpp
extern signed char lbl_804E6938;

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

// Makes m the identity
static inline void fn_identity(Struct_80031DC8_Matrix& m)
{
    m.right.x = 1.0f;
    m.up.x = 0.0f;
    m.at.x = 0.0f;
    m.pos.x = 0.0f;
    m.right.y = 0.0f;
    m.up.y = 1.0f;
    m.at.y = 0.0f;
    m.pos.y = 0.0f;
    m.right.z = 0.0f;
    m.up.z = 0.0f;
    m.at.z = 1.0f;
    m.pos.z = 0.0f;
    m.flags = 0;
    m.pad1 = 0;
    m.pad2 = 0;
    m.pad3 = 0;
}

// m's axes made longer by scale
static inline void fn_scaleAxes(Struct_80031DC8_Matrix& m, const Struct_80007C74& scale)
{
    m.right.x *= scale.x;
    m.right.y *= scale.x;
    m.right.z *= scale.x;
    m.up.x *= scale.y;
    m.up.y *= scale.y;
    m.up.z *= scale.y;
    m.at.x *= scale.z;
    m.at.y *= scale.z;
    m.at.z *= scale.z;
}

// 0x8019023C
Struct_8019023C::~Struct_8019023C()
{
}

// 0x801902A4
// Makes a winch part for o from its data
Struct_8019023C* fn_801902A4(Struct_80021F3C* o, Struct_8018D558_Data* data)
{
    Struct_8019023C* p = new (fn_800959F4(sizeof(Struct_8019023C), 0)) Struct_8019023C;
    p->fn_vt10(o);
    p->unk28 = data->unk78;
    p->unk2C = data->unk7C;
    p->unk38 = data->unk80;
    p->unk3C = data->unk84;
    p->unk40 = data->unk88;
    p->unk44 = data->unk8C;
    p->unk48 = data->unk90;
    p->unk4C = data->unk94;
    fn_80190CD0(lbl_804E6770);
    return p;
}

// 0x801903D8
void Struct_8019023C::fn_vt0C()
{
}

// 0x801903DC
bool Struct_8019023C::fn_vt14()
{
    if (unk2C != 0) {
        Struct_8006784C* r = fn_8006784C(unk2C);
        if (r != 0) {
            unk30 = static_cast<Struct_800A76D8*>(r->fn_80067BF0());
        }
    }
    return true;
}

// 0x80190428
void Struct_8019023C::fn_vt18()
{
    unk30 = 0;
}

// 0x80190434
// Draws the rope (called before the object is drawn)
void fn_80190434(Struct_80042090* render)
{
    Struct_8019023C* w = static_cast<Struct_8019023C*>(render->Struct_80023F8C::unk4->unk34);
    if (w->unk30 == 0) {
        return;
    }
    Struct_80007C74 top;
    w->fn_801909F8(&top);
    bool first = true;
    top.x -= w->unk4C;
    Struct_80007C74 bottom = top;
    bottom.y -= 2.0f;
    float length = w->unk28;
    lbl_804E6938 = -1;
    while (length > 0.0f) {
        if (first) {
            w->unk30->unkDC = w->unk34;
            w->unk30->fn_800A76D8(reinterpret_cast<const RwV3d*>(&bottom));
            w->unk30->fn_800A7704(reinterpret_cast<const RwV3d*>(&top));
            w->unk30->fn_vt14(0.001f);
            w->unk30->fn_vt18();
            first = false;
        } else if (fabsf(top.y - w->unk50.y) < w->unk6C || fabsf(bottom.y - w->unk50.y) < w->unk6C) {
            Struct_80007C74 a = top;
            Struct_80007C74 b = bottom;
            a.x += w->unk4C;
            b.x += w->unk4C;
            w->unk30->unkDC = w->unk34;
            w->unk30->fn_800A76D8(reinterpret_cast<const RwV3d*>(&b));
            w->unk30->fn_800A7704(reinterpret_cast<const RwV3d*>(&a));
            w->unk30->fn_vt14(0.001f);
            w->unk30->fn_vt18();
        }
        length -= 2.0f;
        top.y = bottom.y;
        bottom.y -= 2.0f;
    }
    lbl_804E6938 = 0;
}

// 0x80190648
// Turns the drum and swings the rope
void Struct_8019023C::fn_vt2C(float dt)
{
    unk34 = -(unk5C * dt - unk34);
    unk34 = fmod(unk34, 1.0f);
    if (unk34 < 0.0f) {
        unk34 += 1.0f;
    }
    if (fabsf(unk60 - unk5C) > 0.000001f) {
        if (unk60 > unk5C) {
            unk5C = unk3C * dt + unk5C;
            if (unk5C > unk60) {
                unk5C = unk60;
            }
        } else {
            unk5C = -(unk3C * dt - unk5C);
            if (unk5C < unk60) {
                unk5C = unk60;
            }
        }
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 scale;
    fn_80094F10(&m, &scale);
    Struct_80007C74 pos(m.pos);
    float spin = unk5C * dt / (scale.z * unk40);
    unk64 -= spin;
    unk64 = fmod(unk64, 6.29f);
    fn_identity(m);
    fn_turnX(m, unk64);
    fn_scaleAxes(m, scale);
    m.pos.x = pos.x;
    m.pos.y = pos.y;
    m.pos.z = pos.z;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    unk68 += spin * unk48;
    unk68 = fmod(unk68, 6.29f);
}

// 0x801909F8
// Where the end of the rope is
void Struct_8019023C::fn_801909F8(Struct_80007C74* out)
{
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    *out = o->unk6C->unk10.pos;
    Struct_80007C74 scale;
    fn_80094F10(&o->unk6C->unk10, &scale);
    out->z += unk40 * scale.z;
    out->x += unk44 * (float)cos(unk68);
    out->x += unk4C;
}

// 0x80190A9C
// Starts the drum
void Struct_8019023C::fn_80190A9C()
{
    unk60 = unk38;
}

// 0x80190AA8
// Stops the drum
void Struct_8019023C::fn_80190AA8()
{
    unk60 = 0.0f;
}

// The scripts' functions
gmFunctionEntry lbl_8039D898[] = {
    {"RB_Winch_GetRopeX", fn_80190AB4},
    {"RB_Winch_SetRopeVisibleLength", fn_80190BC0},
};

// The winch part the script function is for (0 if it isn't a winch)
static inline Struct_8019023C* fn_winch(gmThread* a_thread)
{
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x59) {
        return 0;
    }
    return static_cast<Struct_8019023C*>(o->unk34);
}

// 0x80190AB4
// Where the rope is across
int fn_80190AB4(gmThread* a_thread)
{
    Struct_8019023C* w = fn_winch(a_thread);
    if (w == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* o = w->Struct_80023F8C::unk4;
    const RwMatrixTag* m = &o->unk6C->unk10;
    float x = m->pos.x;
    Struct_80007C74 scale;
    fn_80094F10(m, &scale);
    x += w->unk44 * (float)cos(w->unk68);
    x += w->unk4C;
    a_thread->PushFloat(x);
    return GM_OK;
}

// 0x80190BC0
// Sets how much of the rope is drawn
int fn_80190BC0(gmThread* a_thread)
{
    Struct_8019023C* w = fn_winch(a_thread);
    if (w == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(length, 0);
    w->unk6C = length;
    return GM_OK;
}

// 0x80190CD0
void fn_80190CD0(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039D898, 2);
}
