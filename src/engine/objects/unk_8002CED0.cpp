// The file name is made up (the original's isn't known).
// The tree of objects: each object's place in it (its parent and children, and the bone of its
// parent's model it's attached to), attaching their frames to their parents' frames or bones, and
// the scripts' functions for it (GetParent, AddChild, RemoveChild, GetChildren, ...) and registering
// them. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8004273C.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "game/rendering/unk_800AD704.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmTableObject.h"
#include <math.h>
#include <new>
#include <string.h>

extern "C" {
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RwFrame* RwFrameRemoveChild(RwFrame* child);
// The index of a node in a hierarchy, from its id
int RpHAnimIDGetIndex(RpHAnimHierarchy* h, int id);
}

// Orthonormalises m; makes out m relative to in; the scales of m's axes
void fn_80094840(RwMatrixTag* m);
void fn_800951F8(RwMatrixTag* out, const RwMatrixTag* m);
void fn_800953D0(RwMatrixTag* m, const RwMatrixTag* in);
void fn_80094F10(const RwMatrixTag* m, Struct_80007C74* scale);

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

// The world
extern Struct_8005DF84* lbl_804E67C8;

// A frame's parent (0 if none)
static inline RwFrame* fn_frameParent(RwFrame* f) {
    return (RwFrame*)f->unk0[1];
}

// 0x8002CED0
Struct_8002CF54::~Struct_8002CF54() {
    fn_8002D590();
    fn_8002D3D4();
}

// 0x8002CF54
Struct_8002CF54* fn_8002CF54(Struct_80021F3C* o) {
    Struct_8002CF54* p = (Struct_8002CF54*)fn_800959F4(sizeof(Struct_8002CF54), 0);
    new (p) Struct_8002CF54;
    p->fn_vt10(o);
    return p;
}

// 0x8002D010
void Struct_8002CF54::fn_vt0C() {
    this->~Struct_8002CF54();
    fn_80095A24(this);
}

// 0x8002D054
bool Struct_8002CF54::fn_vt14() {
    Struct_8002CF54* parent = fn_parent();
    if (parent != 0) {
        Struct_80021F3C* po = parent->fn_80023F9C();
        if (unk20.fn_length() != 0) {
            if ((unk1C & 1) && po->unk10) {
                int bone = parent->fn_8002D820(unk20.unk0);
                if (bone >= 0) {
                    unk1E =
                        RpHAnimIDGetIndex(static_cast<Struct_800427D4*>(po->unk38)->unk74, bone);
                    unk24 = RwFrameCreate();
                    RwFrameAddChild(unk24, fn_80023F9C()->unk6C);
                    unk1C &= ~1;
                }
            }
        } else if (fn_frameParent(fn_80023F9C()->unk6C) == 0) {
            RwFrameAddChild(po->unk6C, fn_80023F9C()->unk6C);
        }
    }
    for (Struct_8002CF54* c = fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        c->fn_vt14();
    }
    return true;
}

// 0x8002D178
void Struct_8002CF54::fn_vt18() {
    if (fn_parent() != 0) {
        if (fn_frameParent(fn_80023F9C()->unk6C) != 0) {
            RwFrameRemoveChild(fn_80023F9C()->unk6C);
        }
        if (unk24 != 0) {
            unk1C |= 1;
            RwFrameDestroy(unk24);
            unk24 = 0;
        }
    }
    for (Struct_8002CF54* c = fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        c->fn_vt18();
    }
}

// 0x8002D240
void Struct_8002CF54::fn_8002D240(Struct_8002CF54* child, const char* bone) {
    child->fn_8002D3D4();
    fn_add(child);
    Struct_80021F3C* co = child->fn_80023F9C();
    if (bone != 0 && *bone != '\0') {
        child->unk20 = bone;
        child->unk1C |= 1;
    }
    child->fn_vt14();
    Struct_80021F3C* o = fn_80023F9C();
    if ((o->unk4C & 4) == 4) {
        co->fn_80023128(true);
        co->fn_80023250(0, 0);
    } else {
        co->fn_80023250(o->unk60, o->unk5C);
    }
}

// 0x8002D3D4
void Struct_8002CF54::fn_8002D3D4() {
    if (fn_parent() == 0) {
        return;
    }
    // It stays where it is in the world
    RwFrame* f = fn_80023F9C()->unk6C;
    f->unk10 = *RwFrameGetLTM(f);
    if (unk24 != 0) {
        if (fn_frameParent(f) != 0) {
            RwFrameRemoveChild(f);
        }
        RwFrameDestroy(unk24);
        unk24 = 0;
    } else if (unk20.fn_length() == 0 && fn_frameParent(f) != 0) {
        RwFrameRemoveChild(f);
    }
    unk20.fn_8009A2FC();
    unk1C = 0;
    // Out of its parent's list
    Struct_80023FAC<Struct_8002CF54>::fn_remove();
}

// 0x8002D590
void Struct_8002CF54::fn_8002D590() {
    Struct_8002CF54* c = fn_80023FC0();
    while (c != 0) {
        Struct_8002CF54* next = c->fn_80023FAC();
        c->fn_8002D590();
        c->fn_80023F9C()->fn_vt20();
        c = next;
    }
}

// 0x8002D820
int Struct_8002CF54::fn_8002D820(const char* bone) {
    Struct_80042090* model = Struct_80023F8C::unk4->unk38;
    if (model != 0) {
        void* atomic = model->fn_vt58();
        if (atomic != 0) {
            void* b = fn_800AE368(atomic, bone);
            if (b != 0) {
                return fn_800AE10C(b);
            }
        }
    }
    return -1;
}

// o's animation
static inline Struct_8001DA18* fn_animOf(Struct_80021F3C* o) {
    return o->unk30;
}

// 0x8002D88C
void Struct_8002CF54::fn_8002D88C(const char* bone, RwMatrixTag* m) {
    RwMatrixTag b;
    b.flags = 0;
    fn_identity(&b);
    m->pos.x = 0.0f;
    m->pos.y = 0.0f;
    m->pos.z = 0.0f;
    int i = fn_8002D820(bone);
    Struct_8001DA18* anim;
    if (i >= 0 && (anim = fn_animOf(Struct_80023F8C::unk4)) != 0 && anim->Struct_8001BF64::unk4 != 0 &&
        anim->Struct_8001BF64::unk4->unk4 >= i && anim->unk8 != 0) {
        const Struct_80007BC8* bones = anim->unk8;
        // The bone's axes (through a copy as RenderWare's matrix) and the words after them
        RwMatrixTag t = *(const RwMatrixTag*)&bones[i];
        b.right = t.right;
        b.flags = bones[i].unkC;
        b.up = t.up;
        b.pad1 = bones[i].unk1C;
        b.at = t.at;
        b.pad2 = bones[i].unk2C;
        b.pos = t.pos;
        b.pad3 = bones[i].unk3C;
        b.pos.x = 0.0f;
        b.pos.y = 0.0f;
        b.pos.z = 0.0f;
        fn_80094840(&b);
    }
    fn_800951F8(m, &b);
}

// The scripts' functions

// 0x8002DAC4
// GetParent()
int fn_8002DAC4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8002CF54* t = o->unk3C;
        if (t != 0 && t->fn_parent() != 0) {
            a_thread->PushUser(t->fn_parent()->fn_80023F9C()->fn_80022D64()->fn_8004724C());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Turns m about its x, y and z axes by the given angle (in degrees)
static inline void fn_rotateX(RwMatrixTag& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sinf(a);
    float c = cosf(a);
    float x = m.up.x;
    m.up.x = m.up.x * c + m.at.x * s;
    m.at.x = x * -s + m.at.x * c;
    float y = m.up.y;
    m.up.y = m.up.y * c + m.at.y * s;
    m.at.y = y * -s + m.at.y * c;
    float z = m.up.z;
    m.up.z = m.up.z * c + m.at.z * s;
    m.at.z = z * -s + m.at.z * c;
}

static inline void fn_rotateY(RwMatrixTag& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sinf(a);
    float c = cosf(a);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.at.x * -s;
    m.at.x = x * s + m.at.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.at.y * -s;
    m.at.y = y * s + m.at.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.at.z * -s;
    m.at.z = z * s + m.at.z * c;
}

static inline void fn_rotateZ(RwMatrixTag& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sinf(a);
    float c = cosf(a);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.up.x * s;
    m.up.x = x * -s + m.up.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.up.y * s;
    m.up.y = y * -s + m.up.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.up.z * s;
    m.up.z = z * -s + m.up.z * c;
}

// 0x8002DBA4
// AddChild(name, bone = "", position, rotation): makes the named object one of its children (on the
// bone, if given), where it is now relative to it, or at the given position and rotation
int fn_8002DBA4(gmThread* a_thread) {
    const char* name = a_thread->ParamString(0, "");
    const char* bone = a_thread->ParamString(1, "");
    Struct_80021F3C* child;
    if (lbl_804E67C8 != 0 && (child = lbl_804E67C8->fn_8005E4E0(name)) != 0) {
        Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
        o->fn_80022E30()->fn_8002D240(child->fn_80022E30(), bone);
        RwMatrixTag m = o->unk6C->unk10;
        RwMatrixTag cm = child->unk6C->unk10;
        fn_80094840(&m);
        fn_800953D0(&m, &cm);
        if (*bone != '\0') {
            fn_identity(&m);
        }
        if (a_thread->GetNumParams() > 2) {
            m.pos = *(RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(2);
        }
        if (a_thread->GetNumParams() > 3) {
            Struct_80007C74 pos(m.pos);
            const float* rot = (const float*)a_thread->ParamUser_NoCheckTypeOrParam(3);
            Struct_80007C74 scale;
            fn_80094F10(&m, &scale);
            fn_identity(&m);
            fn_rotateX(m, rot[0]);
            fn_rotateY(m, rot[1]);
            fn_rotateZ(m, rot[2]);
            m.pos.x = pos.x;
            m.pos.y = pos.y;
            m.pos.z = pos.z;
            m.right.x *= scale.x;
            m.right.y *= scale.x;
            m.right.z *= scale.x;
            m.up.x *= scale.y;
            m.up.y *= scale.y;
            m.up.z *= scale.y;
            m.at.x *= scale.z;
            m.at.y *= scale.z;
            m.at.z *= scale.z;
        }
        m.flags &= ~0x20000;
        RwFrameTransform(child->unk6C, &m, 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002E160
// AddChildKeepRelativeRot(name, bone = "", position): makes the named object one of its children,
// keeping its rotation relative to it (or to the bone)
int fn_8002E160(gmThread* a_thread) {
    const char* name = a_thread->ParamString(0, "");
    const char* bone = a_thread->ParamString(1, "");
    Struct_80021F3C* child;
    if (lbl_804E67C8 != 0 && (child = lbl_804E67C8->fn_8005E4E0(name)) != 0) {
        Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
        o->fn_80022E30()->fn_8002D240(child->fn_80022E30(), bone);
        RwMatrixTag m = o->unk6C->unk10;
        RwMatrixTag cm = child->unk6C->unk10;
        fn_80094840(&m);
        fn_800953D0(&m, &cm);
        if (*bone != '\0') {
            o->fn_80022E30()->fn_8002D88C(bone, &cm);
            m = cm;
        }
        if (a_thread->GetNumParams() > 2) {
            m.pos = *(RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(2);
        }
        m.flags &= ~0x20000;
        RwFrameTransform(child->unk6C, &m, 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002E488
// RemoveChild(name)
int fn_8002E488(gmThread* a_thread) {
    const char* name = a_thread->ParamString(0, "");
    if (lbl_804E67C8 != 0) {
        Struct_80021F3C* child = lbl_804E67C8->fn_8005E4E0(name);
        Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
        if (child != 0) {
            Struct_8002CF54* t = child->unk3C;
            if (t != 0) {
                if (t->fn_parent() == o->unk3C) {
                    child->unk3C->fn_8002D3D4();
                    return GM_OK;
                }
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x8002E6F4
// GetChildren(): a table of the children, by name
int fn_8002E6F4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        gmTableObject* table = a_thread->PushNewTable();
        if (o->unk3C != 0) {
            for (Struct_8002CF54* c = o->unk3C->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
                gmVariable v;
                v.SetUser(c->fn_80023F9C()->fn_80022D64()->fn_8004724C());
                table->Set(a_thread->GetMachine(), c->fn_80023F9C()->unk48.unk0, v);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// The children of t attached to the bone: how many, and the i-th of them (0 if there are fewer)
static inline int fn_countAt(Struct_8002CF54* t, const char* bone) {
    int n = 0;
    for (Struct_8002CF54* c = t->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        if (strcmp(c->unk20.unk0, bone) == 0) {
            n++;
        }
    }
    return n;
}

static inline Struct_8002CF54* fn_childAt(Struct_8002CF54* t, const char* bone, int i) {
    for (Struct_8002CF54* c = t->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        if (strcmp(c->unk20.unk0, bone) == 0) {
            if (i == 0) {
                return c;
            }
            i--;
        }
    }
    return 0;
}

// 0x8002E804
// CountChildrenAt(bone)
int fn_8002E804(gmThread* a_thread) {
    const char* bone = a_thread->ParamString(0, "");
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o->unk3C != 0) {
        a_thread->PushInt(fn_countAt(o->unk3C, bone));
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x8002E964
// GetChildAt(bone, i = 0)
int fn_8002E964(gmThread* a_thread) {
    const char* bone = a_thread->ParamString(0, "");
    int i = a_thread->ParamInt(1, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o->unk3C != 0) {
        Struct_8002CF54* c = fn_childAt(o->unk3C, bone, i);
        if (c != 0) {
            a_thread->PushUser(c->fn_80023F9C()->fn_80022D64()->fn_8004724C());
        }
    }
    return GM_OK;
}

gmFunctionEntry lbl_803936B8[] = {
    {"GetParent", fn_8002DAC4},
    {"AddChild", fn_8002DBA4},
    {"AddChildKeepRelativeRot", fn_8002E160},
    {"RemoveChild", fn_8002E488},
    {"GetChildren", fn_8002E6F4},
    {"CountChildrenAt", fn_8002E804},
    {"GetChildAt", fn_8002E964},
};

// 0x8002EAFC
void fn_8002EAFC(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_803936B8, 7);
}
