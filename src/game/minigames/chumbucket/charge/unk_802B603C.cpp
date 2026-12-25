// Charge!: The turntable part: a model that turns at the speed the scripts give it
// (Charge_SetTurntableSpeed) and swings round whoever's on it. Also the rest of the blinking widget
// effect. The file name and the names in it are made up.
// NON-MATCHING: 2 functions
#include "game/minigames/chumbucket/charge/unk_802B603C.h"
#include "game/movies/unk_802B5EFC.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include <math.h>
#include <new>

extern "C" RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);

// Sets m up as a rotation about y by angle
static inline void fn_rotationY(Struct_80104D88_Matrix* m, float angle)
{
    m->fn_identity();
    float s = sinf(angle);
    float c = cosf(angle);
    m->unk0.unk0.x = c;
    m->unk0.unk0.z = -s;
    m->unk0.unk20.x = s;
    m->unk0.unk20.z = c;
}

// v placed by m
static inline void fn_place(Struct_80007C74* v, const RwMatrix& m)
{
    // NON-MATCHING: first draft
    float x = m.unk30.x + (v->x * m.unk0.x + v->y * m.unk10.x + v->z * m.unk20.x);
    float y = m.unk30.y + (v->x * m.unk0.y + v->y * m.unk10.y + v->z * m.unk20.y);
    float z = m.unk30.z + (v->x * m.unk0.z + v->y * m.unk10.z + v->z * m.unk20.z);
    v->x = x;
    v->y = y;
    v->z = z;
}

// 0x802B603C
Struct_802B60A4::~Struct_802B60A4()
{
}

// 0x802B60A4
Struct_802B60A4* fn_802B60A4(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_802B60A4* part = new (fn_800959F4(sizeof(Struct_802B60A4), 0)) Struct_802B60A4;
    part->fn_vt10(o);
    Struct_802B60A4_Data* d = static_cast<Struct_802B60A4_Data*>(data);
    part->unk28 = d->unk78;
    part->unk30 = 0.017453292f * d->unk7C;
    fn_802B6814(lbl_804E6770);
    return part;
}

// 0x802B616C
void Struct_802B60A4::fn_vt0C()
{
    this->~Struct_802B60A4();
    fn_80095A24(this);
}

// 0x802B61B0
bool Struct_802B60A4::fn_vt14()
{
    return true;
}

// 0x802B61B8
void Struct_802B60A4::fn_vt2C(float dt)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    unk2C *= 0.99f;
    unk2C += 0.01f * unk30;
    Struct_80007C74 pos(o->fn_matrix().unk30);
    unk34 += unk2C * dt;
    unk34 = fmod(unk34, 6.29);
    Struct_80104D88_Matrix m;
    fn_rotationY(&m, unk34);
    m.fn_setPos(pos);
    RwFrameTransform(o->unk6C, &m.unk0, 0);
}

// 0x802B634C
extern "C" void fn_802B634C(Struct_8002CE84* part, Struct_80021F3C* o, float dt)
{
    // NON-MATCHING: first draft
    Struct_802B60A4* t = static_cast<Struct_802B60A4*>(part);
    const RwMatrix& table = t->Struct_80023F8C::unk4->fn_matrix();
    Struct_80007C74 center(table.unk30);
    Struct_80031DC8_Matrix m = o->fn_matrix();
    Struct_80007C74 pos(m.unk30);
    Struct_80007C74 move(pos.x, pos.y, pos.z);
    pos -= center;
    if (sqrtf(pos.fn_lengthSq()) < t->unk28) {
        Struct_80104D88_Matrix turn;
        fn_rotationY(&turn, t->unk2C * dt);
        fn_place(&pos, turn.unk0);
        pos += center;
        fn_800953D0(&m, &turn.unk0);
        m.unkC &= ~0x20000;
        RwFrameTransform(o->unk6C, &m, 0);
        move.x = pos.x - move.x;
        move.y = pos.y - move.y;
        move.z = pos.z - move.z;
        static_cast<Struct_800331EC*>(o->unk28)->fn_vt118(&move, false);
    }
}

// The turntable part of the scripts' object (0 if it has none)
static inline Struct_802B60A4* fn_getTurntable(Struct_80021F3C* o)
{
    // NON-MATCHING: first draft
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x8FU) {
        return 0;
    }
    return static_cast<Struct_802B60A4*>(o->unk34);
}

// 0x802B66FC
int fn_802B66FC(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    Struct_802B60A4* part = fn_getTurntable((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    part->unk30 = 0.017453292f * speed;
    return GM_OK;
}

// 0x802B6814
void fn_802B6814(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E6318, 1);
}

gmFunctionEntry lbl_804E6318[] = {
    {"Charge_SetTurntableSpeed", fn_802B66FC},
};
