// Beats Me: A player's part of the beat match: it takes the events its track passes, decides when
// to press for them (the computer presses a bit early or late), and keeps the last few presses. The
// file name and the names in it are made up.
// NON-MATCHING: 4 functions

#include "game/minigames/sandstadium/beatsme/unk_80207C28.h"
#include "game/camera/unk_80200FD0.h"
#include <new>
#include "game/minigames/sandstadium/beatsme/unk_80209A88.h"
#include "game/minigames/sandstadium/beatsme/unk_80209CBC.h"
#include "game/minigames/sandstadium/beatsme/unk_8020DAE8.h"

#include <cstdlib>
#include "game/util/unk_8019B028.h"

#pragma explicit_zero_data on
// The computer's skill is kept between these
static float lbl_804E5EA0 = 0.0f;
static float lbl_804E5EA4 = 1.0f;
#pragma explicit_zero_data off

// 0x80207C28
Struct_80207C28::Struct_80207C28()
    : unk28(false), unk2C(-100.0f), unk30(false)
{
    // NON-MATCHING: first draft
    unk14 = 0;
    unk4 = 0;
    unk8 = 0.0f;
    unkC = 0.0f;
    unk1C = 0;
    unk18 = 0;
    unk44 = 0;
    unk48 = false;
    unk58 = 0.0f;
    fn_80207D18();
}

// 0x80207CD8
void Struct_80207C28::fn_80207CD8()
{
    fn_80207CFC(1);
}

// 0x80207CFC
void Struct_80207C28::fn_80207CFC(int state)
{
    if (unk4 == state) {
        return;
    }
    unk4 = state;
    unk8 = 0.0f;
}

// 0x80207D18
void Struct_80207C28::fn_80207D18()
{
    unk10 = false;
    unk11 = false;
}

// 0x80207D28
void Struct_80207C28::fn_80207D28(float dt)
{
    fn_80207D18();
    unk8 += dt;
    unkC += dt;
    fn_80207F38();
    if (unk28 && unkC >= unk2C) {
        switch (unk20.unk0) {
        case 0:
            unk10 = true;
            break;
        case 1:
            unk11 = true;
            break;
        }
    }
}

// 0x80207DC8
void Struct_80207C28::fn_80207DC8()
{
    if (unk28) {
        if (unk4C.unk0 != 0 && unk4C.unk4->unk0 != unk20.unk0) {
            unk4C.fn_clear();
        }
        if (unk4C.fn_count() > 5) {
            unk4C.fn_popFront();
        }
        Struct_80207C28_Node* n = (Struct_80207C28_Node*)fn_800959F4(sizeof(Struct_80207C28_Node), 0);
        new (n) Struct_80207C28_Node;
        n->unk0 = unk20.unk0;
        n->unk4 = unk20.unk4;
        unk4C.fn_pushBack(n);
    }
    unk28 = false;
    unk14++;
}

// 0x80207F38
void Struct_80207C28::fn_80207F38()
{
    if (fn_80208BD0() != 0 ? fn_80208BD0()->unk7FC : false) {
        Struct_80209014* track = fn_80208BD0() != 0 ? fn_80208BD0()->fn_8020E014() : 0;
        if (track != 0) {
            Struct_80209784* e = track->fn_802091C0();
            if (e != 0 && unk1C != e) {
                fn_80208008(e, &unk34, 0);
            }
            if (unk18 != 0 && fn_80208008(unk18, &unk3C, 1)) {
                unk18 = 0;
            }
        }
    }
}

// 0x80208008
// Presses for e if it's time
bool Struct_80207C28::fn_80208008(Struct_80209784* e, Struct_80207C28_Offset* offset, int mode)
{
    if ((fn_80208BD0() != 0 ? fn_80208BD0()->fn_8020E014() : 0) == 0) {
        return false;
    }
    if (offset->unk4) {
        return false;
    }
    if (fn_80208654(e, offset) <= 0.0f) {
        unk18 = 0;
        fn_802086E8(e, 0.0f);
        return true;
    }
    return false;
}

// 0x802080D0
void Struct_80207C28::fn_vt08(Struct_80209784* e)
{
    if (fn_80208BD0() != 0 ? fn_80208BD0()->unk7FC : false) {
        if (unk1C != e && !fn_80208008(e, &unk34, 0)) {
            if (unk34.unk4) {
                unk18 = 0;
            } else {
                unk18 = e;
                unk3C = unk34;
            }
            fn_80208204(false);
        }
    }
}

// The larger of a and b
static inline float fn_max(const float& a, const float& b)
{
    return a > b ? a : b;
}

// 0x80208204
void Struct_80207C28::fn_80208204(bool b)
{
    if (b) {
        unk44 = rand() % 2;
        unk48 = fn_80208AF0();
    }
    unk34 = Struct_80207C28_Offset();
    if (fn_80208BD0()->unk7F4 || unk48) {
        unk34 = Struct_80207C28_Offset();
    } else if (!unk34.unk4) {
        float range = unk58 * (1.0f - fn_80208B18());
        unk34.unk0 = fn_randRange(-range, range);
        if (unk44 % 2 == 0) {
            unk34.unk0 = fabsf(unk34.unk0);
        } else {
            unk34.unk0 = -fabsf(unk34.unk0);
        }
        Struct_80209CBC* partner = fn_80208B64();
        float size = partner->unk78;
        float len = partner->fn_8020C0E0();
        len *= size;
        float x = fn_80208BD0()->fn_8020E62C();
        float limit = fn_max(0.05f + x, unk5C * len);
        unk34.unk0 = fn_clamp(unk34.unk0, -limit, limit);
    }
}

// 0x802083B4
void Struct_80207C28::fn_802083B4(bool b)
{
    // NON-MATCHING: first draft
    if (b) {
        unk14 = 0;
        fn_80208204(true);
    }
}

// 0x8020857C
void Struct_80207C28::fn_8020857C()
{
    unk18 = 0;
    unk1C = 0;
    unk4C.fn_clear();
}

// 0x802085E0
void Struct_80207C28::fn_802085E0()
{
    if (unk18 != 0) {
        float d = fn_80208654(unk18, &unk3C);
        fn_802086E8(unk18, d / fn_80208B64()->unk88);
        unk18 = 0;
    }
}

// 0x80208654
float Struct_80207C28::fn_80208654(Struct_80209784* e, Struct_80207C28_Offset* offset)
{
    // NON-MATCHING: first draft
    Struct_80209014* track = fn_80208BD0() != 0 ? fn_80208BD0()->fn_8020E014() : 0;
    float time = track->unk0.unk0;
    return (e->unk4 - (time + fn_80208A84(e->unk0))) + offset->unk0;
}

// 0x802086E8
void Struct_80207C28::fn_802086E8(Struct_80209784* e, float delay)
{
    // NON-MATCHING: first draft
    if (e == 0 || e == unk1C) {
        return;
    }
    unk1C = e;
    int i;
    if (!Struct_8020DAE8::fn_8020E38C(e->unk0, &i)) {
        return;
    }
    unk20.unk0 = e->unk0;
    unk20.unk4 = e->unk4;
    unk28 = true;
    unk2C = delay + unkC;
    unk30 = false;
    if (fn_80208BD0() != 0 && !fn_80208BD0()->unk7F4) {
        float chance = fn_80208BD0()->fn_8020F758();
        float since = 3.40282347e+38f;
        int count = 0;
        if (unk4C.unk0 != 0) {
            Struct_80207C28_Node* last = unk4C.unk4;
            if (last->unk0 == e->unk0) {
                count = unk4C.fn_count();
            }
            Struct_80209014* track = fn_80208BD0() != 0 ? fn_80208BD0()->fn_8020E014() : 0;
            if (track != 0) {
                since = track->unk0.unk0 - last->unk4;
            }
        }
        float n = 1.0f;
        if (count > 0) {
            float more = (float)count + n;
            n = n > more ? n : more;
        }
        if (since > 0.0f) {
            float s = 5.0f < since ? 5.0f : since;
            n = n > s ? n : s;
        }
        if (n > 1.0f) {
            chance = powf(chance, 5.0f < n ? 5.0f : n);
        }
        if (fn_randRange(0.05f, 1.0f) < chance) {
            unk30 = true;
        }
    }
    fn_80208204(false);
}

// 0x80208A84
float Struct_80207C28::fn_80208A84(int type)
{
    Struct_8020DAE8* m = fn_80208BD0();
    int i;
    if (m != 0 && Struct_8020DAE8::fn_8020E38C(type, &i)) {
        return m->fn_8020EA80(i) / m->unk7D8;
    }
    return 0.0f;
}

// 0x80208AF0
bool Struct_80207C28::fn_80208AF0()
{
    return fn_8019B74C(fn_80208B18(), 0.0f);
}

// 0x80208B18
float Struct_80207C28::fn_80208B18()
{
    return fn_clamp(fn_80208BD0()->fn_8020F72C(), lbl_804E5EA0, lbl_804E5EA4);
}

// 0x80208B64
Struct_80209CBC* Struct_80207C28::fn_80208B64()
{
    return fn_80208BD0()->fn_8020F6F0()->fn_80208E54();
}

// 0x80208B8C
// Sets the object the beat match runs on
void Struct_80207C28::fn_80208B8C(const Struct_80026CAC& h)
{
    unk54 = h;
    Struct_8020DAE8* m = fn_80208BD0();
    unk58 = m->unk838;
    unk5C = m->unk83C;
}

// 0x80208BD0
// The beat match
Struct_8020DAE8* Struct_80207C28::fn_80208BD0() const
{
    // The player object's mode part (its fn_80209C90, which the code here has inlined)
    return static_cast<Struct_8020DAE8*>(fn_getPlayer(unk54)->unk34);
}
