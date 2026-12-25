// Hook, Line & Cheddar: The stretching arm's part: it follows a character, stretching the arm's
// animation as far as the character has moved, and retracting it. The file name and the names in it
// are made up.
#include "game/minigames/bonus/hooklineandcheddar/unk_802B4030.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802B41DC.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_80276FC0.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/system/unk_80020014.h"
#include "engine/rendering/unk_80062F18.h"

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
}

// The character's object, only the parts used
class Struct_802B43C8_Target : public Struct_80021F3C {
public:
    /* 0x70 */ char unk70[0x4C];
    /* 0xBC */ Struct_8009A2A8 unkBC;  // the bone the arm's on
};

// The limits of the arm's stretch
#pragma explicit_zero_data on
static float lbl_804E6300 = 0.0f;
static float lbl_804E6304 = 1.0f;
static float lbl_804E6308 = 0.0f;
static float lbl_804E630C = 1.0f;
#pragma explicit_zero_data off

// 0x802B41DC
Struct_802B426C::~Struct_802B426C()
{
}

// 0x802B426C
Struct_802B426C* fn_802B426C(Struct_80021F3C* o, Struct_802B4108_Data* data)
{
    Struct_802B426C* p = static_cast<Struct_802B426C*>(fn_800959F4(sizeof(Struct_802B426C), 0));
    new (p) Struct_802B426C;
    p->fn_vt10(o);
    return p;
}

// 0x802B4384
void Struct_802B426C::fn_vt0C()
{
    this->~Struct_802B426C();
    fn_80095A24(this);
}

// Shows the frame a of the way through its animation
static inline void fn_setStretch(Struct_802B426C* p, Struct_8001DA18* anim, int i, float t)
{
    p->unk28.fn_8001CE00(anim);
    p->unk100[i].unkC = 1.0f;
    p->unk28.fn_8001CE54();
    if (p->unk100[i].unk4 != 0) {
        p->unk100[i].unk4->unk2C = 0.0f;
    }
    Struct_8001E37C* a = p->unk100[i].unk4;
    if (a != 0) {
        a->fn_setPhase(t);
    }
}

// Sets where a matrix puts things (the frame's matrix has to be worked out again)
static inline void fn_setPos(RwMatrix* m, const Struct_80007C74& p)
{
    m->unk30.x = p.x;
    m->unk30.y = p.y;
    m->unk30.z = p.z;
    m->unkC &= ~0x20000;
}

// 0x802B43C8
void Struct_802B426C::fn_vt2C(float dt)
{
    Struct_80021F3C* owner = Struct_80023F8C::unk4;
    if (fn_802B46F0() == 0) {
        return;
    }
    Struct_802840BC* character = fn_802B4728();
    Struct_80276FC0* body = character->fn_80285D70();
    Struct_80031DC8_Matrix m = owner->fn_matrix();
    fn_setPos(&m, fn_802B4728()->fn_80286D6C(
                      static_cast<Struct_802B43C8_Target*>(fn_802B46F0())->unkBC));
    RwFrameTransform(owner->unk6C, &m, 0);
    if (unk168) {
        Struct_80007C74 pos = body->fn_8027A0E0();
        float t = fn_clamp((pos.y - unk164) / static_cast<Struct_802B4030*>(owner)->unk78,
                           lbl_804E6300, lbl_804E6304);
        fn_setStretch(this, owner->unk30, 0, t);
    }
    if (unk169) {
        Struct_80007C74 pos = character->fn_80286D20();
        float t = fn_clamp((pos.y - unk164) / static_cast<Struct_802B4030*>(owner)->unk78,
                           lbl_804E6308, lbl_804E630C);
        fn_setStretch(this, owner->unk30, 1, t);
    }
}

// 0x802B4658
bool Struct_802B426C::fn_vt14()
{
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    if (anim != 0) {
        anim->unkB0 = &unk28;
    }
    return true;
}

// 0x802B4678
void Struct_802B426C::fn_vt18()
{
}

// 0x802B467C
void Struct_802B426C::fn_802B467C(void* data)
{
    Struct_802B426C* p = static_cast<Struct_802B426C*>(data);
    p->unk100[0].unk14 = 8;
    p->unk100[0].unk28 = "Stretch";
    p->unk100[0].unk18 = 0.01f;
    p->unk100[0].unk1C = 0.01f;
    p->unk100[1].unk14 = 8;
    p->unk100[1].unk28 = "Retract";
    p->unk100[1].unk18 = 0.01f;
    p->unk100[1].unk20 = 0.01f;
}

// 0x802B46F0
Struct_80021F3C* Struct_802B426C::fn_802B46F0()
{
    return fn_getObject(unk160);
}

// 0x802B4728
Struct_802840BC* Struct_802B426C::fn_802B4728()
{
    Struct_80021F3C* o = fn_getObject(unk160);
    if (!o) {
        return 0;
    }
    return static_cast<Struct_802840BC*>(o->unk34);
}

// 0x802B4774
void Struct_802B426C::fn_802B4774(Struct_80021F3C* o, float height)
{
    Struct_80021F3C* owner = Struct_80023F8C::unk4;
    unk160 = o;
    unk164 = height;
    Struct_80031DC8_Matrix m = owner->fn_matrix();
    fn_setPos(&m, fn_802B4728()->fn_80286D20());
    RwFrameTransform(owner->unk6C, &m, 0);
    unk168 = true;
    unk169 = false;
}

// 0x802B48EC
void Struct_802B426C::fn_802B48EC()
{
    unk28.fn_8001D09C(0.0f);
    unk168 = false;
    unk169 = true;
}
