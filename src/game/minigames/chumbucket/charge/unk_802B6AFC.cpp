// Charge!: The part of the flattening charge object: it turns while it's flat, calls its script's
// OnGoneFlat when it gets there, and keeps a grid of the objects with it (the scripts ask whether
// it's part of an active grid and how much of the checkpoint's charge is left). The file name and
// the names in it are made up.
// NON-MATCHING: 3 functions
#include "game/minigames/chumbucket/charge/unk_802B6AFC.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/chumbucket/charge/unk_802B603C.h"
#include "game/unk_ids.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"

extern "C" RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);

// The part of an object of a grid (only the parts used)
struct Struct_802B7228_Part {
    /* 0x00 */ char unk0[0x40];
    /* 0x40 */ bool unk40;  // whether it's active
};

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

// 0x802B6AFC
Struct_802B6B64::~Struct_802B6B64()
{
}

Struct_802B6B64::Struct_802B6B64()
{
    unk1A0 = 0.0f;
    unk1A4 = 0.0f;
    unk1A8 = 0.0f;
    unk1AC = 0.0f;
    unk1B0[0] = 0;
    for (int i = 0; i < 6; i++) {
        unk1C0[i] = (Struct_80021F3C*)0;
    }
    unk34.unk1C = fn_801270A8;
    unk34.unk20 = fn_80127120;
    unk34.unk24 = (Struct_8001D32C*)this;
    unk34.fn_8001CC84();
}

// 0x802B6B64
Struct_802B6B64* fn_802B6B64(Struct_80021F3C* o, Struct_80022270* data)
{
    // NON-MATCHING: first draft
    Struct_802B6B64* part = static_cast<Struct_802B6B64*>(fn_800959F4(sizeof(Struct_802B6B64), 0));
    new (part) Struct_802B6B64;
    part->fn_vt10(o);
    Struct_802B6B64_Data* d = static_cast<Struct_802B6B64_Data*>(data);
    part->unk1A0 = d->unk7C;
    part->unk1A8 = 0.017453292f * d->unk80;
    fn_80126E24(part, data);
    fn_802B74BC(lbl_804E6770);
    return part;
}

// 0x802B6C8C
void Struct_802B6B64::fn_vt0C()
{
    this->~Struct_802B6B64();
    fn_80095A24(this);
}

// 0x802B6CD0
bool Struct_802B6B64::fn_vt14()
{
    Struct_80126BF0::fn_vt14();
    return true;
}

// 0x802B6CF4
void Struct_802B6B64::fn_vt2C(float dt)
{
    // NON-MATCHING: first draft
    if (unk1A4 > 0.000001f) {
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        unk1AC += dt * (unk1A8 * unk1A4);
        unk1AC = fmod(unk1AC, 6.29);
        Struct_80007C74 pos(o->unk6C->unk10.unk30);
        Struct_80104D88_Matrix m;
        fn_rotationY(&m, unk1AC);
        m.unk0.unk30.x = pos.x;
        m.unk0.unk30.y = pos.y;
        m.unk0.unk30.z = pos.z;
        m.unk0.unkC &= ~0x20000;
        RwFrameTransform(o->unk6C, &m.unk0, 0);
        unk28 = 1.0f - unk1A4;
        unk2C = unk1A4;
        unk1A4 -= unk1A0 * dt;
        if (unk1A4 <= 0.000001f) {
            unk1A4 = 0.0f;
            unk1B0[0] = 0;
            unk28 = 1.0f;
            unk2C = -1.0f;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnGoneFlat", &script->unk18, script->fn_8004724C())) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            }
        }
    }
    Struct_80126BF0::fn_vt2C(dt);
}

// 0x802B70D8
void fn_802B70D8(Struct_8002CE84* part, Struct_80021F3C* o)
{
    Struct_802B6B64* p = static_cast<Struct_802B6B64*>(part);
    p->unk1A4 = 1.0f;
    strcpy(p->unk1B0, o->unk48.unk0);
}

// 0x802B7108
void fn_802B7108(Struct_8002CE84* part, Struct_80021F3C* o)
{
    // NON-MATCHING: first draft
    Struct_802B6B64* p = static_cast<Struct_802B6B64*>(part);
    for (int i = 0; i < 6; i++) {
        if (fn_getObject(p->unk1C0[i]) == 0) {
            p->unk1C0[i] = o;
            return;
        }
    }
}

// 0x802B7220
const char* fn_802B7220(Struct_8002CE84* part)
{
    return static_cast<Struct_802B6B64*>(part)->unk1B0;
}

// The flattening part of the scripts' object (0 if it has none)
static inline Struct_802B6B64* fn_getPart(Struct_80021F3C* o)
{
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x90U) {
        return 0;
    }
    return static_cast<Struct_802B6B64*>(o->unk34);
}

// 0x802B7228
int fn_802B7228(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    Struct_802B6B64* part = fn_getPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    for (int i = 0; i < 6; i++) {
        Struct_80021F3C* o = fn_getObject(part->unk1C0[i]);
        if (o != 0 && ((Struct_802B7228_Part*)o->unk34)->unk40) {
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x802B7398
int fn_802B7398(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    Struct_802B6B64* part = fn_getPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->unk1B0[0] != 0) {
        a_thread->PushFloat(part->unk1A4);
    } else {
        a_thread->PushFloat(0.0f);
    }
    return GM_OK;
}

// 0x802B74BC
void fn_802B74BC(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A21A0, 2);
}

gmFunctionEntry lbl_803A21A0[] = {
    {"Charge_IsPartOfActiveGrid", fn_802B7228},
    {"Charge_GetCheckpointCharge", fn_802B7398},
};
