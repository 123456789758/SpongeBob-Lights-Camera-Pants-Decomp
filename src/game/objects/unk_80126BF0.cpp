// The file name is made up (the original's isn't known).
// The three-way animation blend: a part that keeps three animations of an object (Anim1, Anim2 and
// Anim3) and the weight each plays at, and the two script functions that set the weights or the
// animations' phases. The names are made up.
#include "game/objects/unk_80126BF0.h"
#include "game/objects/unk_80127590.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>
#include <string.h>

// What the blend's objects are made from: the name of the animation set comes after what every
// object has
struct Struct_80126E24_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x18];
    /* 0x78 */ const char* unk78;
};

// The blend's part of an object of type 0x40
static inline Struct_80126BF0* fn_blendPart(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o != 0 && o->fn_vt44() == 0x40) {
        return static_cast<Struct_80126BF0*>(o->unk34);
    }
    return 0;
}

// 0x80126BF0
// The blend's part: its weights start at one, and none of the animations are set yet
Struct_80126BF0::Struct_80126BF0() : Struct_8002CE84(0, 1, 0) {
    fn_vt3C();
    unk28 = 1.0f;
    unk2C = -1.0f;
    unk30 = -1.0f;
}

// 0x80126C90
Struct_80126BF0::~Struct_80126BF0() {
}

// 0x80126D20
// Makes the blend's part for o from its data
Struct_80126BF0* fn_80126D20(Struct_80127590* o, Struct_80022270* data) {
    Struct_80126BF0* p = (Struct_80126BF0*)fn_800959F4(sizeof(Struct_80126BF0), 0);
    new (p) Struct_80126BF0;
    p->fn_vt10(o);
    fn_80126E24(p, data);
    fn_80127550(lbl_804E6770);
    return p;
}

// 0x80126E24
// Takes the name of its animation set from the data
void fn_80126E24(Struct_80126BF0* p, Struct_80022270* data) {
    memcpy(&p->unk19C, &static_cast<Struct_80126E24_Data*>(data)->unk78, 4);
}

// 0x80126E50
// Gives the controller its animations and the callbacks that name them
void Struct_80126BF0::fn_vt3C() {
    unk34.fn_8001CC78(0.25f, 0.25f);
    unk34.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk34.unk1C = fn_801270A8;
    unk34.unk20 = fn_80127120;
    for (int i = 0; i < 3; i++) {
        unk34.fn_8001CCD4(&unk10C[i]);
    }
    unk34.fn_8001CC84();
}

// 0x80126EE0
// Takes the animations out of the controller
void Struct_80126BF0::fn_vt40() {
    unk34.unk1C = 0;
    unk34.unk20 = 0;
    for (int i = 0; i < 3; i++) {
        unk34.fn_8001CD68(&unk10C[i]);
    }
}

// 0x80126F48
// Releases it
void Struct_80126BF0::fn_vt0C() {
    this->~Struct_80126BF0();
    fn_80095A24(this);
}

// 0x80126F8C
// Steps it on: puts the weights on the animations that are playing
void Struct_80126BF0::fn_vt2C(float dt) {
    unk34.fn_8001CE00(Struct_80023F8C::unk4->unk30);
    if (unk10C[0].unk0 != 0) {
        unk10C[0].unkC = unk28;
    }
    if (unk10C[1].unk0 != 0) {
        unk10C[1].unkC = unk2C;
    }
    if (unk10C[2].unk0 != 0) {
        unk10C[2].unkC = unk30;
    }
    unk34.fn_8001CE54();
}

// 0x80127008
// Switches it on: the object's animation part is to play the controller
bool Struct_80126BF0::fn_vt14() {
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    if (anim != 0) {
        anim->unkB0 = &unk34;
    }
    return true;
}

// 0x80127028
void Struct_80126BF0::fn_vt18() {
}

// 0x8012702C
// Sets the three weights, on the animations and in the part
void Struct_80126BF0::fn_8012702C(float a, float b, float c) {
    unk34.fn_8001CE00(Struct_80023F8C::unk4->unk30);
    unk10C[0].unkC = a;
    unk10C[1].unkC = b;
    unk10C[2].unkC = c;
    unk34.fn_8001CE54();
    unk28 = a;
    unk2C = b;
    unk30 = c;
}

// 0x801270A8
// Names the three animations (called by the controller)
void fn_801270A8(void* data) {
    Struct_80126BF0* p = static_cast<Struct_80126BF0*>(data);
    p->unk10C[0].unk14 = 2;
    p->unk10C[0].unk28 = "Anim1";
    p->unk10C[1].unk14 = 2;
    p->unk10C[1].unk28 = "Anim2";
    p->unk10C[2].unk14 = 2;
    p->unk10C[2].unk28 = "Anim3";
}

// 0x80127120
// Called by the controller with the events the animations pass (there's nothing to do)
void fn_80127120(void* data, Struct_8001C9D4* s, const char* event) {
}

// 0x80127124
// Sets the three weights from the script's three numbers
int fn_80127124(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_FLOAT_PARAM(a, 0);
    GM_CHECK_FLOAT_PARAM(b, 1);
    GM_CHECK_FLOAT_PARAM(c, 2);
    Struct_80126BF0* p = fn_blendPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p != 0) {
        p->fn_8012702C(a, b, c);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8012731C
// Sets how far through each of the three animations is, from the script's three numbers
int fn_8012731C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_FLOAT_PARAM(a, 0);
    GM_CHECK_FLOAT_PARAM(b, 1);
    GM_CHECK_FLOAT_PARAM(c, 2);
    Struct_80126BF0* p = fn_blendPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p != 0) {
        if (p->unk10C[0].unk4 != 0) {
            p->unk10C[0].unk4->fn_setPhase(a);
        }
        if (p->unk10C[1].unk4 != 0) {
            p->unk10C[1].unk4->fn_setPhase(b);
        }
        if (p->unk10C[2].unk4 != 0) {
            p->unk10C[2].unk4->fn_setPhase(c);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_8039C0E8[] = {
    {"AnimControl_SetWeights", fn_80127124},
    {"AnimControl_SyncAnimations", fn_8012731C},
};

// 0x80127550
// Registers the scripts' functions for the blend
void fn_80127550(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039C0E8, 2);
}
