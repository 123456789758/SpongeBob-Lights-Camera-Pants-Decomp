// The file name is made up (the original's isn't known).
// The tree of objects: each object's place in it (its parent and children, and the bone of its
// parent's model it's attached to), attaching their frames to their parents' frames or bones, and
// the scripts' functions for it (GetParent, AddChild, RemoveChild, GetChildren, ...) and registering
// them. The names are made up.
// NON-MATCHING: 3 functions are not at 100% (fn_8002D88C and fn_8002DBA4: float register numbering;
// fn_8002E488: scheduling).
#include "engine/unk_80021BB0.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_800446B4.h"
#include "engine/unk_8004273C.h"
#include "engine/unk_8005C3B0.h"
#include "engine/unk_8009597C.h"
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
int fn_8032C250(RpHAnimHierarchy* h, int id);
// The bone with the given name in an atomic's skin, and its id
void* fn_800AE368(void* atomic, const char* name);
int fn_800AE10C(void* bone);
}

// Orthonormalises m; makes out m relative to in; the scales of m's axes
void fn_80094840(RwMatrix* m);
void fn_800951F8(RwMatrix* out, const RwMatrix* m);
void fn_800953D0(RwMatrix* m, const RwMatrix* in);
void fn_80094F10(const RwMatrix* m, Struct_80007C74* scale);

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

// The world
extern Struct_8005DF84* lbl_804E67C8;

// A frame's parent (0 if none)
static inline RwFrame* fn_frameParent(RwFrame* f) {
    return (RwFrame*)f->unk0[1];
}

// m as the identity (with no flags)
static inline void fn_identity(RwMatrix* m) {
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
}

Struct_8002CF54::~Struct_8002CF54() {
    fn_8002D590();
    fn_8002D3D4();
}

Struct_8002CF54* fn_8002CF54(Struct_80021F3C* o) {
    Struct_8002CF54* p = (Struct_8002CF54*)fn_800959F4(sizeof(Struct_8002CF54), 0);
    new (p) Struct_8002CF54;
    p->fn_vt10(o);
    return p;
}

void Struct_8002CF54::fn_vt0C() {
    this->~Struct_8002CF54();
    fn_80095A24(this);
}

bool Struct_8002CF54::fn_vt14() {
    Struct_8002CF54* parent = fn_parent();
    if (parent != 0) {
        Struct_80021F3C* po = parent->fn_80023F9C();
        if (unk20.fn_length() != 0) {
            if ((unk1C & 1) && po->unk10) {
                int bone = parent->fn_8002D820(unk20.unk0);
                if (bone >= 0) {
                    unk1E = fn_8032C250(static_cast<Struct_800427D4*>(po->unk38)->unk74, bone);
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

void Struct_8002CF54::fn_8002D590() {
    Struct_8002CF54* c = fn_80023FC0();
    while (c != 0) {
        Struct_8002CF54* next = c->fn_80023FAC();
        c->fn_8002D590();
        c->fn_80023F9C()->fn_vt20();
        c = next;
    }
}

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

void Struct_8002CF54::fn_8002D88C(const char* bone, RwMatrix* m) {
    // NON-MATCHING: register allocation
    RwMatrix b;
    b.unkC = 0;
    fn_identity(&b);
    m->unk30.x = 0.0f;
    m->unk30.y = 0.0f;
    m->unk30.z = 0.0f;
    int i = fn_8002D820(bone);
    Struct_8001DA18* anim;
    if (i >= 0 && (anim = Struct_80023F8C::unk4->unk30) != 0 && anim->Struct_8001BF64::unk4 != 0 &&
        anim->Struct_8001BF64::unk4->unk4 >= i && anim->unk8 != 0) {
        Struct_80007BC8* bones = anim->unk8;
        RwMatrix t = *(const RwMatrix*)&bones[i];
        b.unk0 = t.unk0;
        b.unkC = t.unkC;
        b.unk10 = t.unk10;
        b.unk1C = t.unk1C;
        b.unk20 = t.unk20;
        b.unk2C = t.unk2C;
        b.unk30 = t.unk30;
        b.unk3C = t.unk3C;
        b.unk30.x = 0.0f;
        b.unk30.y = 0.0f;
        b.unk30.z = 0.0f;
        fn_80094840(&b);
    }
    fn_800951F8(m, &b);
}

// The scripts' functions

// GetParent()
int fn_8002DAC4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8002CF54* t = o->unk3C;
        if (t != 0 && t->fn_parent() != 0) {
            a_thread->PushUser(
                static_cast<Struct_8004729C*>(t->fn_parent()->fn_80023F9C()->fn_80022D64())->fn_8004724C());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Turns m about its x, y and z axes by the given angle (in degrees)
static inline void fn_rotateX(RwMatrix& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sin(a);
    float c = cos(a);
    float ux = m.unk10.x;
    float uy = m.unk10.y;
    float uz = m.unk10.z;
    m.unk10.x = ux * c + m.unk20.x * s;
    m.unk20.x = ux * -s + m.unk20.x * c;
    m.unk10.y = uy * c + m.unk20.y * s;
    m.unk20.y = uy * -s + m.unk20.y * c;
    m.unk10.z = uz * c + m.unk20.z * s;
    m.unk20.z = uz * -s + m.unk20.z * c;
}

static inline void fn_rotateY(RwMatrix& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sin(a);
    float c = cos(a);
    float rx = m.unk0.x;
    float ry = m.unk0.y;
    float rz = m.unk0.z;
    m.unk0.x = rx * c + m.unk20.x * -s;
    m.unk20.x = rx * s + m.unk20.x * c;
    m.unk0.y = ry * c + m.unk20.y * -s;
    m.unk20.y = ry * s + m.unk20.y * c;
    m.unk0.z = rz * c + m.unk20.z * -s;
    m.unk20.z = rz * s + m.unk20.z * c;
}

static inline void fn_rotateZ(RwMatrix& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sin(a);
    float c = cos(a);
    float rx = m.unk0.x;
    float ry = m.unk0.y;
    float rz = m.unk0.z;
    m.unk0.x = rx * c + m.unk10.x * s;
    m.unk10.x = rx * -s + m.unk10.x * c;
    m.unk0.y = ry * c + m.unk10.y * s;
    m.unk10.y = ry * -s + m.unk10.y * c;
    m.unk0.z = rz * c + m.unk10.z * s;
    m.unk10.z = rz * -s + m.unk10.z * c;
}

// AddChild(name, bone = "", position, rotation): makes the named object one of its children (on the
// bone, if given), where it is now relative to it, or at the given position and rotation
int fn_8002DBA4(gmThread* a_thread) {
    // NON-MATCHING: float register allocation, stack layout
    const char* name = a_thread->ParamString(0, "");
    const char* bone = a_thread->ParamString(1, "");
    Struct_80021F3C* child;
    if (lbl_804E67C8 != 0 && (child = lbl_804E67C8->fn_8005E4E0(name)) != 0) {
        Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
        o->fn_80022E30()->fn_8002D240(child->fn_80022E30(), bone);
        RwMatrix m = o->unk6C->unk10;
        RwMatrix cm = child->unk6C->unk10;
        fn_80094840(&m);
        fn_800953D0(&m, &cm);
        if (*bone != '\0') {
            fn_identity(&m);
        }
        if (a_thread->GetNumParams() > 2) {
            m.unk30 = *(RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(2);
        }
        if (a_thread->GetNumParams() > 3) {
            Struct_80007C74 pos(m.unk30);
            const float* rot = (const float*)a_thread->ParamUser_NoCheckTypeOrParam(3);
            Struct_80007C74 scale;
            fn_80094F10(&m, &scale);
            fn_identity(&m);
            fn_rotateX(m, rot[0]);
            fn_rotateY(m, rot[1]);
            fn_rotateZ(m, rot[2]);
            m.unk0.x *= scale.x;
            m.unk0.y *= scale.x;
            m.unk0.z *= scale.x;
            m.unk10.x *= scale.y;
            m.unk10.y *= scale.y;
            m.unk10.z *= scale.y;
            m.unk20.x *= scale.z;
            m.unk20.y *= scale.z;
            m.unk20.z *= scale.z;
            m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        }
        m.unkC &= ~0x20000;
        RwFrameTransform(child->unk6C, &m, 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// AddChildKeepRelativeRot(name, bone = "", position): makes the named object one of its children,
// keeping its rotation relative to it (or to the bone)
int fn_8002E160(gmThread* a_thread) {
    const char* name = a_thread->ParamString(0, "");
    const char* bone = a_thread->ParamString(1, "");
    Struct_80021F3C* child;
    if (lbl_804E67C8 != 0 && (child = lbl_804E67C8->fn_8005E4E0(name)) != 0) {
        Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
        o->fn_80022E30()->fn_8002D240(child->fn_80022E30(), bone);
        RwMatrix m = o->unk6C->unk10;
        RwMatrix cm = child->unk6C->unk10;
        fn_80094840(&m);
        fn_800953D0(&m, &cm);
        if (*bone != '\0') {
            o->fn_80022E30()->fn_8002D88C(bone, &cm);
            m = cm;
        }
        if (a_thread->GetNumParams() > 2) {
            m.unk30 = *(RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(2);
        }
        m.unkC &= ~0x20000;
        RwFrameTransform(child->unk6C, &m, 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// RemoveChild(name)
int fn_8002E488(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores; register allocation
    const char* name = a_thread->ParamString(0, "");
    if (lbl_804E67C8 != 0) {
        Struct_80021F3C* child = lbl_804E67C8->fn_8005E4E0(name);
        Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
        if (child != 0) {
            Struct_8002CF54* t = child->unk3C;
            if (t != 0) {
                if (t->fn_parent() == o->unk3C) {
                    t->fn_8002D3D4();
                    return GM_OK;
                }
            }
        }
    }
    return GM_EXCEPTION;
}

// GetChildren(): a table of the children, by name
int fn_8002E6F4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        gmTableObject* table = a_thread->PushNewTable();
        if (o->unk3C != 0) {
            for (Struct_8002CF54* c = o->unk3C->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
                gmVariable v;
                v.SetUser(static_cast<Struct_8004729C*>(c->fn_80023F9C()->fn_80022D64())->fn_8004724C());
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

// GetChildAt(bone, i = 0)
int fn_8002E964(gmThread* a_thread) {
    const char* bone = a_thread->ParamString(0, "");
    int i = a_thread->ParamInt(1, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o->unk3C != 0) {
        Struct_8002CF54* c = fn_childAt(o->unk3C, bone, i);
        if (c != 0) {
            a_thread->PushUser(static_cast<Struct_8004729C*>(c->fn_80023F9C()->fn_80022D64())->fn_8004724C());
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

void fn_8002EAFC(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_803936B8, 7);
}
