// Charge!: The lightning part of the charge's object (unk_800F5918.cpp): it blends the object's
// empty and full animations by how full the player's object is, and while that's high enough makes
// lightning between two of the object's bones. The file name and the names in it are made up.
// NON-MATCHING: 1 function
#include "game/minigames/chumbucket/charge/unk_800F5004.h"
#include "game/minigames/chumbucket/charge/unk_800DF5FC.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/objects/parts/unk_80042FC0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include <new>
#include <math.h>

static void fn_800F5760(void* data);
static void fn_800F57BC(void* data, Struct_8001C9D4* s, const char* event);

// Whether the render state for the effect is set up (unk_800A6FC4.cpp)
extern signed char lbl_804E6938;

inline Struct_800F5094::Struct_800F5094() : Struct_8002CE84(0, 4, 0) {
    // NON-MATCHING: first draft
    unk88.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk88.fn_8001CC78(0.25f, 0.25f);
    unk88.unk1C = fn_800F5760;
    unk88.unk20 = fn_800F57BC;
    for (int i = 0; i < 2; i++) {
        unk88.fn_8001CCD4(&unk28[i]);
    }
    unk88.fn_8001CC84();
    unk180 = static_cast<Struct_80021F3C*>(0);
    unk184 = 0.0f;
    unk188 = 0;
}

// 0x800F5004
Struct_800F5094::~Struct_800F5094() {
}

// 0x800F5094
// Makes the lightning for o from its data
Struct_800F5094* fn_800F5094(Struct_80021F3C* o, Struct_800F5094_Data* data) {
    Struct_800F5094* p = static_cast<Struct_800F5094*>(fn_800959F4(sizeof(Struct_800F5094), 0));
    new (p) Struct_800F5094;
    p->fn_vt10(o);
    p->unk160 = data->unk70;
    p->unk164 = data->unk74;
    p->unk168 = data->unk78;
    p->unk16C = data->unk7C;
    p->unk170 = data->unk80;
    p->unk174 = data->unk84;
    p->unk178 = data->unk88;
    p->unk17C = data->unk8C;
    p->unk18C = data->unk90;
    p->unk190 = data->unk94;
    p->unk194 = data->unk98;
    p->unk198 = data->unk9C;
    p->unk19C = data->unkA0;
    p->unk1A0 = data->unkA4;
    p->unk1A4 = data->unkA8;
    p->unk1A8 = data->unkAC;
    p->unk1AC = data->unkB0;
    return p;
}

// 0x800F524C
// Releases it
void Struct_800F5094::fn_vt0C() {
    this->~Struct_800F5094();
    fn_80095A24(this);
}

// 0x800F5290
// Switches it on: puts its blender on the object's animation part, and moves the object (turned and
// shifted as its data says) from where it is to hang from its parent's bone; then loads the effect
bool Struct_800F5094::fn_vt14() {
    // NON-MATCHING: first draft
    if (Struct_80023F8C::unk4->unk30 != 0) {
        Struct_80023F8C::unk4->unk30->unkB0 = &unk88;
    }
    Struct_8002CF54* tree = Struct_80023F8C::unk4->fn_80022E30();
    Struct_8002CF54* parent = tree->fn_parent();
    if (parent != 0) {
        unk180 = parent->fn_80023F9C();
        tree->fn_8002D3D4();
        parent->fn_8002D240(tree, unk164);
        Struct_80104D88_Matrix m;
        float angle = 0.017453292f * unk174;
        m.fn_identity();
        float s = sin(angle);
        float c = cos(angle);
        m.unk0.unk10.y = c;
        m.unk0.unk10.z = s;
        m.unk0.unk20.y = -s;
        m.unk0.unk20.z = c;
        fn_turnY(m.unk0, 0.017453292f * unk178);
        fn_turnZ(m.unk0, 0.017453292f * unk17C);
        m.unk0.unk30.x = unk168;
        m.unk0.unk30.y = unk16C;
        m.unk0.unk30.z = unk170;
        m.unk0.unkC &= ~0x20000;
        RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m.unk0, 0);
    }
    if (unk18C != 0) {
        Struct_8006784C* r = fn_8006784C(unk18C);
        if (r != 0) {
            unk188 = static_cast<Struct_800A76D8*>(r->fn_80067BF0());
        }
    }
    return true;
}

// 0x800F5558
// Makes the lightning (it's called before the object is drawn): as many lines as the level the
// player's object has got to says, between the object's two bones
void fn_800F5558(Struct_80042090* part) {
    Struct_80021F3C* o = part->Struct_80023F8C::unk4;
    Struct_800F5094* e = static_cast<Struct_800F5094*>(o->unk34);
    if (e->unk188 == 0) {
        return;
    }
    float level = 0.0f;
    Struct_80021F3C* owner = fn_getObject(e->unk180);
    if (owner != 0 && owner->fn_vt44() == 0x30) {
        level = static_cast<Struct_800DF6D0*>(owner->unk34)->unk51C;
    }
    if (level < e->unk198) {
        return;
    }
    int count;
    if (level < e->unk1A0) {
        count = e->unk19C;
    } else if (level < e->unk1A8) {
        count = e->unk1A4;
    } else {
        count = e->unk1AC;
    }
    if (count < 1) {
        return;
    }
    Struct_8002CF54* tree = o->fn_80022E30();
    if (tree == 0) {
        return;
    }
    RwV3d start;
    RwV3d end;
    int bone = tree->fn_8002D820(e->unk190);
    if (bone >= 0 && o->unk30 != 0) {
        Struct_80007C74 p = o->unk30->fn_8002B0CC(bone, false);
        start.x = p.x;
        start.y = p.y;
        start.z = p.z;
    }
    bone = tree->fn_8002D820(e->unk194);
    if (bone >= 0 && o->unk30 != 0) {
        Struct_80007C74 p = o->unk30->fn_8002B0CC(bone, false);
        end.x = p.x;
        end.y = p.y;
        end.z = p.z;
    }
    lbl_804E6938 = -1;
    for (int i = 0; i < count; i++) {
        e->unk188->fn_800A76D8(&start);
        e->unk188->fn_800A7704(&end);
        e->unk188->fn_vt14(0.001f);
        e->unk188->fn_vt18();
    }
    lbl_804E6938 = 0;
}

// 0x800F5760
// Names the animations the blender blends: empty and full
static void fn_800F5760(void* data) {
    Struct_800F5094* o = static_cast<Struct_800F5094*>(data);
    o->unk28[0].unk14 = 2;
    o->unk28[0].unk28 = "Empty";
    o->unk28[1].unk14 = 2;
    o->unk28[1].unk28 = "Full";
}

// 0x800F57BC
// Does nothing (what the blender calls when an animation's event goes off)
static void fn_800F57BC(void* data, Struct_8001C9D4* s, const char* event) {
}

// 0x800F57C0
// Blends the animations by how full the owner is (moving towards it), and steps the blender on
void Struct_800F5094::fn_vt2C(float dt) {
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    if (anim == 0) {
        return;
    }
    unk88.fn_8001CE00(anim);
    Struct_80021F3C* owner = fn_getObject(unk180);
    if (owner != 0 && owner->fn_vt44() == 0x30) {
        Struct_800DF6D0* part = static_cast<Struct_800DF6D0*>(owner->unk34);
        if (unk184 < part->unk51C) {
            unk184 += dt / 0.5f;
            if (unk184 > part->unk51C) {
                unk184 = part->unk51C;
            }
        } else if (unk184 > part->unk51C) {
            unk184 -= dt / 0.5f;
            if (unk184 < part->unk51C) {
                unk184 = part->unk51C;
            }
        }
    }
    unk28[0].unkC = 1.0f - unk184;
    unk28[1].unkC = unk184;
    unk88.fn_8001CE54();
}
