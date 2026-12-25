// Inflatable Pants: The character (type 0x61, whose part is in unk_801C0A78.cpp): it slides two
// sets of its bones apart as its pants fill, hangs an object on itself and points it, runs a
// particle effect for a while after it's used, and remembers how far it moved. The file name and
// the names in it are made up.
// NON-MATCHING: 4 functions

#include "game/minigames/goolagoon/inflatablepants/unk_801B8A2C.h"
#include "game/players/unk_800B608C.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801D7720.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801BCAB8.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801C0A78.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"

extern "C" {
RwMatrix* RwMatrixTranslate(RwMatrix* m, const RwV3d* v, int combine);
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The callback before it is drawn
void fn_801B8FF8(Struct_80042090* part);

// 0x80007C74 (the out-of-line copy)
inline Struct_80007C74::Struct_80007C74() {
    // NON-MATCHING: first draft
}

// Whether the controller has its attachments
static inline bool fn_ready(const Struct_8001CAB8* c) {
    // NON-MATCHING: first draft
    return c->unkCC && c->unkCD;
}

// Slides the bones first to last of h by v
static inline void fn_slideBones(RpHAnimHierarchy* h, int first, int last, const Struct_80007C74& v) {
    if (first >= 0 && last > first) {
        for (int i = first; i <= last; i++) {
            RwMatrix* m = reinterpret_cast<RwMatrix*>(fn_8032C22C(h)) + i;
            RwMatrixTranslate(m, reinterpret_cast<const RwV3d*>(&v), 2);
            RwMatrixOptimize(m, 0);
        }
    }
}

// The same, mirrored
static inline void fn_slideMirrored(RpHAnimHierarchy* h, int first, int last, const Struct_80007C74& v) {
    if (first >= 0 && last > first) {
        Struct_80007C74 mirrored(-v.x, v.y, v.z);
        for (int i = first; i <= last; i++) {
            RwMatrix* m = reinterpret_cast<RwMatrix*>(fn_8032C22C(h)) + i;
            RwMatrixTranslate(m, reinterpret_cast<const RwV3d*>(&mirrored), 2);
            RwMatrixOptimize(m, 0);
        }
    }
}

// 0x801B8A2C
Struct_801B8A2C::Struct_801B8A2C(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
    // NON-MATCHING: first draft
    unk98 = -1;
    unk94.unk0 = 0;
    unk9C = -1;
    unkA0 = -1;
    unkA4 = -1;
    unk80 = 0.0f;
    unk84 = false;
    unkA8.x = 0.0f;
    unkA8.y = 0.0f;
    unkA8.z = 0.0f;
    unk94.unk0 = 0;
    unk90 = 0.0f;
    unk8C = false;
    unk88 = 0.0f;
    unkB4.x = 0.0f;
    unkB4.y = 0.0f;
    unkB4.z = 0.0f;
    unkC0.x = 0.0f;
    unkC0.y = 0.0f;
    unkC0.z = 0.0f;
    memset(&unkF0, 0, sizeof(unkF0));
    unk85 = false;
    unkDC.x = unkDC.y = unkDC.z = 0.0f;
    unkE8 = 0.0f;
    unkEC = false;
}

// 0x801B8B10
Struct_801B8A2C::~Struct_801B8A2C() {
}

// 0x801B8B90
// Sets it up from its data, with its mode part and the collision callback
bool Struct_801B8A2C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unkF0 = reinterpret_cast<Struct_801B8A2C_Data*>(data)->unkC4;
    unk34 = fn_801C0D94(this, reinterpret_cast<Struct_801C0D94_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_801B8FF8);
    }
    return true;
}

// 0x801B8C3C
bool Struct_801B8A2C::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x801B8C5C
void Struct_801B8A2C::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x801B8C7C
bool Struct_801B8A2C::fn_vt30() {
    if (unk28 != 0) {
        unkA8 = *static_cast<Struct_800331EC*>(unk28)->fn_vtF0();
    }
    return Struct_80021F3C::fn_vt30();
}

// 0x801B8CE0
void Struct_801B8A2C::fn_801B8CE0() {
    if (!unkEC && unk30 != 0 && unk30->unkB0 != 0 && fn_ready(unk30->unkB0) && unk38 != 0) {
        unkEC = true;
        unk38->fn_vt48(reinterpret_cast<Struct_80042090_Sphere*>(&unkDC));
    }
}

// 0x801B8D74
float Struct_801B8A2C::fn_801B8D74() const {
    if (unkEC && fn_801B9054()->unk659 && !fn_801B9054()->fn_801CA85C()) {
        return 0.9f * unkE8;
    }
    return unk80 * (unkF0.unk14 - unkF0.unk10) + unkF0.unk10;
}

// 0x801B8DF0
Struct_80007C74 Struct_801B8A2C::fn_801B8DF0() const {
    Struct_80007C74 p = unk2C->unk14->unk30;
    p.y += 0.5f * unkF0.unk4 * unk80;
    return p;
}

// 0x801B8E28
// Finds its bones, and makes its object a little above its origin
void Struct_801B8A2C::fn_vt10() {
    Struct_80021F3C::fn_vt10();
    const char* left = unkF0.unk1C;
    unk98 = fn_80022E30()->fn_8002D820(left);
    unk9C = fn_8019C87C(this, left);
    const char* right = unkF0.unk20;
    unkA0 = fn_80022E30()->fn_8002D820(right);
    unkA4 = fn_8019C87C(this, right);
    if (strlen(left) == 0 && strlen(right) == 0) {
    }
    Struct_80021F3C* o = unk50->fn_vt48(unkF0.unk18, 0, unk48.unk0, true);
    if (o != 0) {
        RwMatrix m = o->fn_matrix();
        m.unk30.x = 0.0f;
        m.unk30.y = 0.1f;
        m.unk30.z = 0.0f;
        m.unkC &= ~0x20000;
        RwFrameTransform(o->unk6C, &m, 0);
        unk94 = o->unk58;
    }
}

// 0x801B8FB0
void Struct_801B8A2C::fn_vt28() {
    Struct_80021F3C::fn_vt28();
    unkB4 = unk6C->unk10.unk30;
}

// 0x801B8FF8
// Called before it's drawn: slides its bones
void fn_801B8FF8(Struct_80042090* part) {
    if (part == 0 || part->Struct_80023F8C::unk4 == 0 || part->Struct_80023F8C::unk4->fn_vt44() != 0x61) {
        return;
    }
    static_cast<Struct_801B8A2C*>(part->Struct_80023F8C::unk4)->fn_801B906C();
}

// 0x801B9054
Struct_801C0A78* Struct_801B8A2C::fn_801B9054() const {
    return static_cast<Struct_801C0A78*>(unk34);
}

// 0x801B905C
void Struct_801B8A2C::fn_801B905C(float f) {
    unk80 = f;
    unk84 = false;
}

// 0x801B906C
// Slides the two sides' bones apart by how far it's open, once a step
void Struct_801B8A2C::fn_801B906C() {
    // NON-MATCHING: first draft
    if (!unk84) {
        Struct_80007C74 pos(unk6C->unk10.unk30);
        if (unkD8) {
            unkC0 = pos - unkCC;
        }
        unkCC = pos;
        unkD8 = true;
        unk84 = true;
        float f = unk80;
        unk114.fn_801D780C(f, this, reinterpret_cast<Struct_801D780C_Anim*>(fn_801B9054()->unk670));
        Struct_80007C74 slide(unkF0.unk0 * f, unkF0.unk4 * f, unkF0.unk8 * f);
        if (f > 0.0f && unk30 != 0) {
            RpHAnimHierarchy* h = unk30->Struct_8001BF64::unk4;
            if (h != 0) {
                fn_slideBones(h, unk98, unk9C, slide);
                fn_slideMirrored(h, unkA0, unkA4, slide);
            }
        }
    }
}

// 0x801B9240
void Struct_801B8A2C::fn_801B9240(float dt) {
    unk88 = dt;
    fn_801B92B4(dt);
}

// 0x801B9264
Struct_80007C74 Struct_801B8A2C::fn_801B9264() const {
    return unkC0;
}

// 0x801B9280
void Struct_801B8A2C::fn_801B9280() {
    unk8C = false;
    unk90 = 0.0f;
    fn_801B92B4(1.0f);
}

// 0x801B92B4
void Struct_801B8A2C::fn_801B92B4(float dt) {
    // NON-MATCHING: first draft
    if (unk8C) {
        if (unk90 < unkF0.unkC) {
            unk90 += dt;
        }
        unk8C = false;
    } else {
        if (unk90 > 0.0f) {
            unk90 -= dt;
        }
    }
    bool on = unk90 > 0.0f;
    Struct_80021F3C* o = fn_getObject(unk94);
    if (o != 0 && o->unk38 != 0 && o->unk38->fn_vt40() == 4) {
        reinterpret_cast<Struct_80044C10*>(o->unk38)->fn_800454D4(on);
    }
}

// 0x801B93A8
void Struct_801B8A2C::fn_801B93A8(const Struct_80007C74* dir, Struct_80007C74* up) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(unk94);
    if (o != 0) {
        if (o->unk38 != 0) {
            o->unk38->unk2C_80 = 1;
        }
        unk8C = true;
        RwMatrix m = unk6C->unk10;
        fn_80094840(&m);
        Struct_80007C74 d = *dir;
        fn_8019BD48(&m, &d);
        fn_normalize(&d);
        fn_normalize(up);
        d = fn_cross(*up, d);
        fn_normalize(&d);
        fn_8019C114(o, d, *up);
    }
}
