// Loot Scootin': The ingot carrier's script functions, its object type and the posing of its arms.
// The file name and the names in it are made up.
// NON-MATCHING: 2 functions

#include "game/minigames/bonus/lootscootin/unk_802695B0.h"
#include "game/minigames/bonus/lootscootin/unk_80263950.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>
#include <new>

extern "C" {
RwMatrix* RwMatrixTranslate(RwMatrix* m, const RwV3d* v, int combine);
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

#pragma explicit_zero_data on
int lbl_804E6070 = 0;
#pragma explicit_zero_data off

// 0x802695B0
Struct_802695B0::Struct_802695B0(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
    unk94 = -1;
    unk98 = -1;
    unk90 = false;
    unk80 = 0.0f;
    unk84 = 0.0f;
    unk88 = 0.0f;
    unk8C = 0.0f;
}

// 0x80269640
Struct_802695B0::~Struct_802695B0() {
}

void fn_80269730(Struct_80042090* render);

// 0x802696C4
bool Struct_802695B0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_80263B94(this, reinterpret_cast<Struct_80263950_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_80269730);
    }
    return true;
}

// 0x80269728
Struct_80263950* Struct_802695B0::fn_80269728() const {
    return static_cast<Struct_80263950*>(unk34);
}

// 0x80269730
// Poses the arms before the object is drawn
void fn_80269730(Struct_80042090* render) {
    if (render == 0 || render->Struct_80023F8C::unk4 == 0 ||
        render->Struct_80023F8C::unk4->fn_vt44() != 0x82U) {
        return;
    }
    static_cast<Struct_802695B0*>(render->Struct_80023F8C::unk4)->fn_80269A70();
}

// 0x8026978C
void Struct_802695B0::fn_vt10() {
    // NON-MATCHING: first draft
    Struct_80021F3C::fn_vt10();
    Struct_80263950* part = static_cast<Struct_80263950*>(unk34);
    unk94 = fn_80022E30()->fn_8002D820(part->unk718.unk48);
    unk98 = fn_80022E30()->fn_8002D820(part->unk718.unk4C);
    int i;
    if (static_cast<Struct_8004729C*>(unk24)->fn_80047610("m_useExtendedBoneDefinitions", lbl_804E6070) != 0) {
        const Struct_8004729C* script = static_cast<Struct_8004729C*>(unk24);
        const char* none = "";
        for (unsigned int side = 0; side < 2; side++) {
            for (i = 0;;) {
                Struct_8009A2A8 name;
                if (side == 0) {
                    name.fn_8009B4D8("m_leftArmBone%d", i);
                } else {
                    name.fn_8009B4D8("m_rightArmBone%d", i);
                }
                if (script->unk18.Get(lbl_804E6770, name.unk0).m_type != GM_NULL) {
                    int bone = fn_80022E30()->fn_8002D820(
                        static_cast<Struct_8004729C*>(unk24)->fn_800476D4(name.unk0, none));
                    if (bone >= 0) {
                        unk9C[side].fn_80009A94(bone);
                    }
                    i++;
                } else {
                    break;
                }
            }
        }
    } else {
        int left = fn_80022E30()->fn_8002D820(part->unk718.unk50);
        int right = fn_80022E30()->fn_8002D820(part->unk718.unk54);
        int leftEnd = fn_8019C87C(this, part->unk718.unk50);
        int rightEnd = fn_8019C87C(this, part->unk718.unk54);
        if (left >= 0 && leftEnd >= 0) {
            for (i = left; i <= leftEnd; i++) {
                unk9C[0].fn_80009A94(i);
            }
        }
        if (right >= 0 && rightEnd >= 0) {
            for (i = right; i <= rightEnd; i++) {
                unk9C[1].fn_80009A94(i);
            }
        }
    }
}

// 0x80269A3C
void Struct_802695B0::fn_vt28() {
    Struct_80021F3C::fn_vt28();
    static_cast<Struct_80263950*>(unk34)->fn_80263EF4();
}

// 0x80269A70
void Struct_802695B0::fn_80269A70() {
    if (unk90) {
        return;
    }
    unk90 = true;
    if (unk80 == 0.0f) {
        fn_800FCFA0(&unk84, 0.0f, 0.10471976f);
        fn_800FCFA0(&unk88, 0.0f, 0.10471976f);
        if (unk84 != 0.0f) {
            fn_80269D30(&unk9C[0], unk84);
        }
        if (unk88 != 0.0f) {
            fn_80269D30(&unk9C[1], unk88);
        }
    } else {
        float offset = unk8C * tanf(unk80);
        fn_80269B60(&unk9C[0], -offset, &unk84);
        fn_80269B60(&unk9C[1], offset, &unk88);
    }
}

// 0x80269B60
void Struct_802695B0::fn_80269B60(const Struct_80009A94<int>* arm, float offset, float* angle) {
    if (arm->unk4 >= 2) {
        Struct_80007C74 start = unk30->fn_8002B0CC(arm->unk0[0], true);
        unsigned int last = arm->unk4 - 1;
        Struct_80007C74 end = unk30->fn_8002B0CC(arm->unk0[last], true);
        // Its length seen from the side
        Struct_80007C74 along(0.0f, end.y - start.y, end.z - start.z);
        *angle = atanf(offset / sqrtf(along.x * along.x + along.y * along.y + along.z * along.z));
        fn_80269DA8(arm, start, *angle);
    }
}

// 0x80269D30
void Struct_802695B0::fn_80269D30(const Struct_80009A94<int>* arm, float angle) {
    if (arm->unk4 >= 1) {
        fn_80269DA8(arm, unk30->fn_8002B0CC(arm->unk0[0], true), angle);
    }
}

// 0x80269DA8
void Struct_802695B0::fn_80269DA8(const Struct_80009A94<int>* arm, const Struct_80007C74& pivot,
                                  float angle) {
    // NON-MATCHING: first draft
    Struct_80104D88_Matrix turn;
    turn.fn_identity();
    float s = sinf(angle);
    float c = cosf(angle);
    turn.unk0.unk10.y = c;
    turn.unk0.unk10.z = s;
    turn.unk0.unk20.y = -s;
    turn.unk0.unk20.z = c;
    for (unsigned int i = 0; i < arm->unk4; i++) {
        int bone = arm->unk0[i];
        if (bone >= 0) {
            RwMatrix* m = reinterpret_cast<RwMatrix*>(&fn_8032C22C(unk30->Struct_8001BF64::unk4)[bone]);
            Struct_80007C74 pos(m->unk30);
            Struct_80007C74 rel = pos - pivot;
            fn_8019BD48(&turn.unk0, &rel);
            Struct_80007C74 move = (pivot + rel) - pos;
            RwMatrixTranslate(m, reinterpret_cast<RwV3d*>(&move), 2);
            RwMatrixTransform(m, &turn.unk0, 2);
            RwMatrixOptimize(m, 0);
        }
    }
}

// 0x80269F94
// The ingot carrier's object type (unk_802695B0.cpp's, but its code is here)
unsigned int Struct_802695B0::fn_vt44() {
    return 0x82;
}
