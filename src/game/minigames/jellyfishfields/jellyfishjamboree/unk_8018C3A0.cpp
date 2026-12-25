// Jellyfish Jamboree: The last of the net catcher's part (its thunks, the computer player's
// destructor, the script functions it calls and its animations) and the jellyfish extractor's
// object: it plays an animation and swivels its arm before it's drawn. The file name and the names
// in it are made up.
// NON-MATCHING: 2 functions
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018C3A0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/physics/unk_80007BC8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>

extern "C" {
RwMatrix* RwMatrixTranslate(RwMatrix* m, const RwV3d* v, int combine);
RwMatrix* RwMatrixRotate(RwMatrix* m, const RwV3d* axis, float angle, int combine);
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

// The text of the object's script called name (def if there's none)
static inline const char* fn_scriptString(Struct_80021F3C* o, const char* name, const char* def) {
    // NON-MATCHING: first draft
    return static_cast<Struct_8004729C*>(o->unk24)->fn_800476D4(name, def);
}

// 0x8018C3A0
Struct_8018C3A0::Struct_8018C3A0(const Struct_80026CAC& h)
    : Struct_80027A14(h, 0) {
    unk74 = -1;
    unk78 = -1;
    unk7C = -1;
    unk80 = -1;
    unk84 = -1;
    unk70 = 0;
    unk88 = 1.0f;
    unk8C = 0.0f;
    unk90 = 360.0f;
    unk94 = Struct_80007C74(0.0f, 0.0f, 1.0f);
    unkA0 = Struct_80007C74(0.0f, 0.0f, 1.0f);
    unkAC = 90.0f;
    unkB0 = false;
}

// 0x8018C444
Struct_8018C3A0::~Struct_8018C3A0() {
}

// 0x8018C4AC
bool Struct_8018C3A0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8017CBFC(this, data);
    unk70 = static_cast<Struct_8018C3A0_Data*>(data)->unk78;
    if (unk38 != 0) {
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_8018C884);
    }
    return true;
}

// 0x8018C518
bool Struct_8018C3A0::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x8018C538
void Struct_8018C3A0::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    if (unk30 != 0 && unk30->unkB0 != 0) {
        unk30->unkB0->fn_8001D32C(unk70);
    }
}

// 0x8018C584
void Struct_8018C3A0::fn_vt10() {
    // NON-MATCHING: first draft
    Struct_80021F3C::fn_vt10();
    static_cast<Struct_8017C9BC*>(fn_8018C87C(this))->fn_8017E1CC();

    unk74 = fn_80022E30()->fn_8002D820(fn_scriptString(this, "m_leftHandBone", "wrist_L"));
    unk78 = fn_80022E30()->fn_8002D820(fn_scriptString(this, "m_rightHandBone", "wrist_R"));
    unk7C = fn_80022E30()->fn_8002D820(fn_scriptString(this, "m_jamLevelAttach", "jam_level"));
    const char* swivel = fn_scriptString(this, "m_armSwivelBase", "arm_swivel");
    unk80 = fn_80022E30()->fn_8002D820(swivel);
    unk84 = fn_8019C87C(this, swivel);
    unk88 = fn_scriptFloat(this, "m_jamJarjellyHeightMax", 0.4f);
    unk8C = fn_scriptFloat(this, "m_gaugeNeedleMinDeg", 60.0f);
    unk90 = fn_scriptFloat(this, "m_gaugeNeedleMaxDeg", -245.0f);
    unk94 = reinterpret_cast<Struct_80007C74&>(unk6C->unk10.unk20);
    float len = sqrtf(fn_dot(unk94, unk94));
    if (len == 0.0f) {
        unk94.x = unk94.y = unk94.z = 0.0f;
    } else {
        unk94 *= 1.0f / len;
    }
    if (unk7C >= 0 && unk30 != 0) {
        unkA0 = unk30->fn_8002B0CC(unk7C, true);
    }
}

// 0x8018C87C
Struct_8002CE84* fn_8018C87C(Struct_80021F3C* o) {
    return o->unk34;
}

// 0x8018C884
void fn_8018C884(Struct_80042090* p) {
    if (p->Struct_80023F8C::unk4 != 0) {
        static_cast<Struct_8018C3A0*>(p->Struct_80023F8C::unk4)->fn_8018C8B0();
    }
}

// 0x8018C8B0
void Struct_8018C3A0::fn_8018C8B0() {
    // NON-MATCHING: first draft
    if (!unkB0) {
        unkB0 = true;
        if (unk30 != 0 && unk30->Struct_8001BF64::unk4 != 0 && unk80 >= 0 && unk84 >= 0) {
            RpHAnimHierarchy* h = unk30->Struct_8001BF64::unk4;
            Struct_80007C74 pos(0.0f, 0.0f, 0.0f);
            for (int i = unk80; i <= unk84; i++) {
                RwMatrix* m = &reinterpret_cast<RwMatrix*>(fn_8032C22C(h))[i];
                if (i == unk80) {
                    pos = reinterpret_cast<Struct_80007C74&>(m->unk30);
                }
                Struct_80007C74 back = -pos;
                RwMatrixTranslate(m, reinterpret_cast<RwV3d*>(&back), 2);
                // (the way the arm swivels about)
                RwV3d axis = {0.0f, 1.0f, 0.0f};
                float angle = 90.0f - unkAC;
                RwMatrixRotate(m, &axis, angle, 1);
                RwMatrixRotate(m, &axis, angle, 2);
                RwMatrixTranslate(m, reinterpret_cast<RwV3d*>(&pos), 2);
                RwMatrixOptimize(m, 0);
            }
        }
    }
}

// 0x8018CA40
// Its object type
unsigned int Struct_8018C3A0::fn_vt44()
{
    return 0x53;
}
