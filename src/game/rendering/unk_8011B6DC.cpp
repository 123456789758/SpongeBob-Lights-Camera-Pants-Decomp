// The file name is made up (the original's isn't known).
// The model part of objects: a render part drawing a clump loaded from the object's resources, with
// the lights of the game's world on it. The names are made up.
#include "game/rendering/unk_8011B6DC.h"
#include "game/rendering/unk_800AD704.h"
#include "game/rendering/unk_80175B84.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include <new>

// RenderWare (only the parts used)
struct RpClump;
struct RpWorld;
struct RpAtomic;
extern "C" {
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RpClump* fn_80351C54(void* data);
void fn_80351788(RpClump* clump);
}

// A clump's frame, as the model part sees it (the clump's object starts with a type, then its frame)
struct Struct_8011B778_Clump {
    /* 0x00 */ int unk0;
    /* 0x04 */ RwFrame* unk4;
};

// A frame's parent (a frame's object starts with a type, then its parent)
static inline RwFrame* fn_parent(const RwFrame* frame) {
    return reinterpret_cast<RwFrame*>(frame->unk0[1]);
}

// Where the renderer keeps what it's drawn with (unk_800AB6D8.cpp)
extern int lbl_804E6940;

// The renderer's data on an atomic (only what's set)
struct Struct_8011B778_AtomicData {
    /* 0x00 */ char unk0[0x10];
    /* 0x10 */ unsigned short unk10;
};

// RenderWare's geometry and atomic (only the parts used)
struct Struct_8011B778_Geometry {
    /* 0x00 */ int object;
    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned int flags;
};
struct Struct_8011B778_Atomic {
    /* 0x00 */ char unk0[0x18];
    /* 0x18 */ Struct_8011B778_Geometry* geometry;
};

extern "C" {
RpWorld* fn_8035D024(RpClump* clump);
RpWorld* fn_8035CF28(RpWorld* world, RpClump* clump);
RwFrame* RwFrameRemoveChild(RwFrame* child);
RpClump* RpClumpDestroy(RpClump* clump);
}

// 0x8011B6DC
// Makes the model part of an object from its data
Struct_80042090* fn_8011B6DC(Struct_80021F3C* o, Struct_80024768* data) {
    Struct_8011B778* p = (Struct_8011B778*)fn_800959F4(sizeof(Struct_8011B778), 0);
    new (p) Struct_8011B778(0, 0x10);
    if (!p->fn_8011B87C(o, data)) {
        p->~Struct_8011B778();
        fn_80095A24(p);
        p = 0;
    }
    return p;
}

// The model part

// 0x8011B778
Struct_8011B778::Struct_8011B778(Struct_80021F3C* o, int type) : Struct_80042090(o, type) {
    unk40 = -1;
    unk44 = 0;
    unk3C_80 = false;
    unk3C_40 = false;
}

// 0x8011B7E4
Struct_8011B778::~Struct_8011B778() {
    fn_vt64();
}

// 0x8011B87C
// Sets it up for o from data: which of the object's resources it draws, and whether it's a bit
// hidden and unlit
bool Struct_8011B778::fn_8011B87C(Struct_80021F3C* o, Struct_80024768* data) {
    fn_vt10(o);
    if (data != 0) {
        const unsigned char* d = reinterpret_cast<const unsigned char*>(data);
        unk40 = o->fn_80064600(*(const char* const*)(d + 4));
        unk2C_80 = d[8] != 0;
        unk3C_40 = d[9] != 0;
    }
    return true;
}

// 0x8011B92C
// Releases it
void Struct_8011B778::fn_vt0C() {
    this->~Struct_8011B778();
    fn_80095A24(this);
}

// 0x8011B970
// Switches it on: loads its model
bool Struct_8011B778::fn_vt14() {
    if (unk40 != -1) {
        void* data = Struct_80023F8C::unk4->fn_800646AC(unk40);
        return fn_vt54(data);
    }
    return false;
}

// 0x8011B9D4
// Switches it off: unloads its model
void Struct_8011B778::fn_vt18() {
    fn_vt64();
}

// 0x8011BA00
// Draws its model
bool Struct_8011B778::fn_vt44() {
    if (!Struct_80042090::fn_vt44()) {
        return false;
    }
    if (unk44 != 0) {
        Struct_80175B84* r = fn_80176014();
        if (r->unkD14 == 0) {
            r->unkD04.fn_80009A94(unk38);
        }
        fn_80351788(unk44);
        r = fn_80176014();
        if (r->unkD14 == 0) {
            if (r->unkD04.unk4 > 1) {
                r->unkD04.unk4--;
            }
        }
        return true;
    }
    return false;
}

// 0x8011BAD8
// Its bounding sphere
bool Struct_8011B778::fn_vt48(Struct_80042090_Sphere* s) {
    if (unk44 != 0) {
        fn_800ADF84(unk44, reinterpret_cast<RwSphere*>(s));
        return true;
    }
    return false;
}

// 0x8011BB10
// Tints its model (or stops)
void Struct_8011B778::fn_vt4C(bool on, const unsigned char* rgba) {
    Struct_80042090::fn_vt4C(on, rgba);
    if (unk44 != 0) {
        RpClumpForAllAtomics(unk44, fn_800AE6AC, on ? (void*)rgba : 0);
    }
}

// 0x8011BB80
// Marks an atomic to be drawn with the lights
static RpAtomic* fn_8011BB80(RpAtomic* atomic, void* data) {
    reinterpret_cast<Struct_8011B778_AtomicData*>(reinterpret_cast<char*>(atomic) + lbl_804E6940)->unk10 |=
        0x20;
    return atomic;
}

// 0x8011BB98
// Counts the atomics that are lit, and stops at the first
static RpAtomic* fn_8011BB98(RpAtomic* atomic, void* data) {
    if (reinterpret_cast<Struct_8011B778_Atomic*>(atomic)->geometry->flags & 0x20) {
        *(int*)data = 1;
        return 0;
    }
    return atomic;
}

// 0x8011BBB8
// Makes its model from its data
bool Struct_8011B778::fn_vt54(void* data) {
    fn_vt64();
    if (data != 0) {
        unk44 = fn_80351C54(data);
        if (unk3C_40) {
            RpClumpForAllAtomics(unk44, fn_8011BB80, 0);
        }
        RwFrameDestroy(fn_800AE094(unk44, Struct_80023F8C::unk4->unk6C));
        fn_80176014()->fn_80176220(unk44, 0);
        int lit = 0;
        RpClumpForAllAtomics(unk44, fn_8011BB98, &lit);
        bool isLit = lit != 0;
        unk2C_20 = isLit;
        if (isLit) {
            unk2C_10 = true;
        } else {
            unk38.unk0 = -1;
        }
        return true;
    }
    return false;
}

// 0x8011BCC4
// Moves its model by offset
void Struct_8011B778::fn_8011BCC4(const Struct_80007C74* offset) {
    fn_8011BE3C(this);
    RwFrame* frame = reinterpret_cast<Struct_8011B778_Clump*>(unk44)->unk4;
    RwMatrix m;
    m.unkC = 0;
    m.unk0.x = 1.0f;
    m.unk10.x = 0.0f;
    m.unk20.x = 0.0f;
    m.unk30.x = 0.0f;
    m.unk0.y = 0.0f;
    m.unk10.y = 1.0f;
    m.unk20.y = 0.0f;
    m.unk30.y = 0.0f;
    m.unk0.z = 0.0f;
    m.unk10.z = 0.0f;
    m.unk20.z = 1.0f;
    m.unk30.z = 0.0f;
    m.unkC = 0;
    m.unk1C = 0;
    m.unk2C = 0;
    m.unk3C = 0;
    m.unk30.x = offset->x;
    m.unk30.y = offset->y;
    m.unk30.z = offset->z;
    RwFrameTransform(frame, &m, 0);
}

// The model part

// 0x8011BD78
// Its model's resource name (0 if none)
const char* Struct_8011B778::fn_8011BD78() const {
    return Struct_80023F8C::unk4->fn_80064694(unk40);
}

// 0x8011BDA4
// Unloads its model
void Struct_8011B778::fn_vt64() {
    if (unk44 != 0) {
        RpWorld* world = fn_8035D024(unk44);
        if (world != 0) {
            fn_8035CF28(world, unk44);
        }
        fn_8011BE3C(this);
        Struct_8011B778_Clump* clump = (Struct_8011B778_Clump*)unk44;
        if (fn_parent(clump->unk4) != 0) {
            RwFrameRemoveChild(clump->unk4);
        }
        RpClumpDestroy(unk44);
        unk44 = 0;
        unk3C_80 = false;
        unk2C_20 = false;
        unk38.unk0 = -1;
    }
}

// 0x8011BE3C
// Gives the model a frame of its own (the part's frame is left holding what hung on it)
void fn_8011BE3C(Struct_8011B778* part) {
    if (part->unk44 == 0 || part->unk3C_80) {
        return;
    }
    part->unk3C_80 = true;
    RwFrame* frame = RwFrameCreate();
    RwFrame* old = fn_800AE094(part->unk44, frame);
    RwFrameAddChild(old, frame);
}
