// The file name is made up (the original's isn't known).
// The part drawing an object's model: it sets up the model's animation when it's loaded (starting
// the object's animation, at a random point if it says so), and keeps the model's bounding sphere
// where the object is; then its script function (GetClumpResourceName). The names are made up.
#include "engine/objects/parts/unk_8004273C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/math/unk_80093884.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/objects/unk_803508D0.h"
#include <stdlib.h>
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

extern "C" {
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* p, const RwMatrixTag* m);
}

// Where a clump's plugin keeps its bounding sphere
extern int lbl_804E6944;

#pragma explicit_zero_data on
// What an animation's blend is kept between
float lbl_804E54E0 = 0.0f;
float lbl_804E54E4 = 1.0f;
#pragma explicit_zero_data off

// The engine's vector and RenderWare's are laid out the same
static inline Struct_80007C74* fn_vector(RwV3d* v) {
    return reinterpret_cast<Struct_80007C74*>(v);
}

// The object's render part
static inline Struct_80042090* fn_renderPart(Struct_80021F3C* o) {
    return o->unk38;
}

// The model part

// What the object's data gives the part
struct Struct_80042848_Data {
    /* 0x00 */ int unk0[3];
    // The animation's name
    /* 0x0C */ const char* unkC;
    // Whether it starts at a random point, loops, moves the object physically, and keeps playing
    // while it's not shown
    /* 0x10 */ unsigned char unk10;
    /* 0x11 */ unsigned char unk11;
    /* 0x12 */ unsigned char unk12;
    /* 0x13 */ unsigned char unk13;
    // Its speed
    /* 0x14 */ float unk14;
};

// 0x8004273C
Struct_80042090* fn_8004273C(Struct_80021F3C* o, Struct_80024768* data) {
    Struct_800427D4* p = (Struct_800427D4*)fn_800959F4(sizeof(Struct_800427D4), 0);
    new (p) Struct_800427D4(0);
    if (!p->fn_80042848(o, data)) {
        p->~Struct_800427D4();
        fn_80095A24(p);
        p = 0;
    }
    return p;
}

// 0x800427D4
Struct_800427D4::Struct_800427D4(Struct_80021F3C* o) : Struct_8011B778(o, 4) {
    unk4C = -1;
    unk74 = 0;
    unk50 = 1.0f;
    unk54.x = unk54.y = unk54.z = 0.0f;
    unk60 = 0.0f;
}

// 0x80042848
bool Struct_800427D4::fn_80042848(Struct_80021F3C* o, Struct_80024768* data) {
    if (!fn_8011B87C(o, data)) {
        return false;
    }
    const Struct_80042848_Data* d = reinterpret_cast<const Struct_80042848_Data*>(data);
    unk4C = o->fn_80064600(d->unkC);
    unk50 = d->unk14;
    unk48_80 = d->unk10 != 0;
    unk48_40 = d->unk11 != 0;
    unk48_20 = d->unk12 != 0;
    unk48_10 = d->unk13 != 0;
    return true;
}

// 0x80042938
void Struct_800427D4::fn_vt0C() {
    this->~Struct_800427D4();
    fn_80095A24(this);
}

// 0x8004297C
bool Struct_800427D4::fn_vt14() {
    if (Struct_8011B778::fn_vt14()) {
        // The model's loaded: animate it, if it has bones
        fn_vt58();
        RpSkin* skin = fn_8002BF78(fn_vt58());
        if (Struct_80023F8C::unk4->unk30 == 0) {
            Struct_8001DA18* anim = fn_8002A828();
            anim->fn_8002A8C0(Struct_80023F8C::unk4, unk74, skin, skin == 0);
            if (unk48_10) {
                anim->Struct_8002CE84::unk24 |= 8;
            } else {
                anim->Struct_8002CE84::unk24 &= ~8;
            }
            Struct_80023F8C::unk4->fn_80022C0C(anim);
        }
        fn_80042E0C();
        return true;
    }
    return false;
}

// 0x80042A70
// Gives each of the clump's atomics the bounding sphere
static RpAtomic* fn_80042A70(RpAtomic* a, void* data) {
    a->worldBoundingSphere = *static_cast<const RwSphere*>(data);
    return a;
}

// The index of v's biggest component
static inline int fn_biggest(const Struct_80007C74& v) {
    float x = fabsf(v.x);
    float y = fabsf(v.y);
    float z = fabsf(v.z);
    if (x > y) {
        if (x > z) {
            return 0;
        }
        return 2;
    }
    if (y > z) {
        return 1;
    }
    return 2;
}

// 0x80042A94
void Struct_800427D4::fn_vt2C(float dt) {
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    if (anim != 0) {
        anim->fn_8001C794(fn_vector(&unk64.unk0), &unk64.unkC);
        RwMatrixTag* m = RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
        RwV3dTransformPoint(&unk64.unk0, &unk64.unk0, m);
        Struct_80007C74 scale;
        fn_80094F10(m, &scale);
        int biggest = fn_biggest(scale);
        unk64.unkC *= scale[biggest];
        RpClumpForAllAtomics(unk44, fn_80042A70, &unk64);
        anim->fn_8001C1EC();
    }
}

// 0x80042BB4
bool Struct_800427D4::fn_vt48(Struct_80042090_Sphere* s) {
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    if (anim != 0) {
        float radius;
        Struct_80007C74 center;
        anim->fn_8001C794(&center, &radius);
        unk64.unk0.x = center.x;
        unk64.unk0.y = center.y;
        unk64.unk0.z = center.z;
        RwMatrixTag* m = RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
        RwV3dTransformPoint(&unk64.unk0, &unk64.unk0, m);
        Struct_80007C74 scale;
        fn_80094F10(m, &scale);
        int biggest = fn_biggest(scale);
        radius *= scale[biggest];
        unk64.unkC = radius;
    }
    *s = unk64;
    return true;
}

// 0x80042CF0
bool Struct_800427D4::fn_vt54(void* data) {
    if (Struct_8011B778::fn_vt54(data)) {
        unk74 = fn_8002BE98(fn_vt58());
        RpHAnimHierarchy* h = unk74;
        if (h != 0) {
            fn_8002BF04(fn_vt58(), h);
            Struct_8011B778::fn_vt48(&unk64);
            // The sphere local to the object
            RwMatrixTag inverse;
            RwMatrixInvert(reinterpret_cast<Struct_80007BC8*>(&inverse),
                           reinterpret_cast<const Struct_80007BC8*>(RwFrameGetLTM(Struct_80023F8C::unk4->unk6C)));
            RwV3dTransformPoint(&unk54, &unk64.unk0, &inverse);
            unk60 = unk64.unkC;
            // Points the clump's plugin data at the sphere
            Struct_80042090_Sphere** sphere = reinterpret_cast<Struct_80042090_Sphere**>(
                reinterpret_cast<char*>(fn_vt58()) + lbl_804E6944);
            *sphere = &unk64;
            return true;
        }
    }
    return false;
}

// 0x80042DD8
void Struct_800427D4::fn_vt64() {
    Struct_8011B778::fn_vt64();
    unk74 = 0;
}

// 0x80042E0C
void Struct_800427D4::fn_80042E0C() {
    if (unk4C >= 0 && Struct_80023F8C::unk4->unk30 != 0) {
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_8001BDBC* data = static_cast<Struct_8001BDBC*>(o->fn_800646AC(unk4C));
        if (data == 0) {
            return;
        }
        Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
        Struct_8001E37C* a = anim->fn_vt60(data, -1, true);
        if (a == 0) {
            return;
        }
        unsigned int mode = 2;
        if (unk48_40) {
            mode |= 4;
        }
        if (unk48_80) {
            a->fn_setPhase(fn_randRange(0.0f, 1.0f));
        }
        if (unk48_20) {
            // Moved physically
            Struct_80023F8C::unk4->unk30->unk2C = 3;
            Struct_80021F3C* obj = Struct_80023F8C::unk4;
            if (obj->unk28 == 0) {
                obj->fn_80022B60(fn_8003CB24(obj, 0));
            }
            Struct_80023F8C::unk4->unk28->fn_vt64(0x30);
        }
        a->unk14 = mode;
        a->unk2C = unk50;
        float blend = 1.0f;
        a->unk34 = blend < lbl_804E54E0 ? lbl_804E54E0 : (blend > lbl_804E54E4 ? lbl_804E54E4 : blend);
    }
}

// The model part's script function

// The model part of o's render part (0 if it hasn't one)
static inline Struct_800427D4* fn_modelPart(Struct_80021F3C* o) {
    if (o != 0) {
        if (fn_renderPart(o) != 0 && fn_renderPart(o)->fn_vt40() == 2) {
            return static_cast<Struct_800427D4*>(fn_renderPart(o));
        }
    }
    return 0;
}

// 0x80042FC0
// GetClumpResourceName(): its model's resource name
int fn_80042FC0(gmThread* a_thread) {
    Struct_800427D4* p = fn_modelPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p != 0) {
        const char* name = p->fn_8011BD78();
        if (name != 0) {
            a_thread->PushNewString(name);
        } else {
            a_thread->PushNewString("");
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_804E54E8[] = {
    {"GetClumpResourceName", fn_80042FC0},
};

// 0x800430EC
void fn_800430EC(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_804E54E8, 1);
}
