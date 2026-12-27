// The file name is made up (the original's isn't known).
// Awareness: an object's part that publishes it in some of 32 groups and looks for the objects
// published in others, keeping the ones in range and in its view cone (whose own cone it's in),
// and the manager keeping each group's parts in a tree and letting a few parts look each frame.
// Then the scripts' awareness functions (destroying an object's awareness part, and setting and
// getting the groups it's published in). The names are made up.
#include "engine/objects/parts/unk_8002EAFC.h"
#include "engine/objects/parts/unk_8002FCF8.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

// 0x8002EB70
Struct_8002EB70::~Struct_8002EB70() {}

// 0x8002EBCC
void Struct_8002EB70::fn_vt1C(bool show) {
    Struct_8002EE6C* m = unk20;
    if (m != 0) {
        if (show && !unk28) {
            m->fn_8002F2D4(this);
        } else if (unk28 && !show) {
            m->fn_8002F354(this);
        }
        unk28 = show;
    }
}

// The data an awareness part is made from
struct Struct_8002EC4C {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
};

// 0x8002EC4C
Struct_8002EB70* fn_8002EC4C(Struct_80021F3C* o, void* data) {
    Struct_8002EC4C* d = (Struct_8002EC4C*)data;
    Struct_8002EB70* p = (Struct_8002EB70*)fn_800959F4(sizeof(Struct_8002EB70), 0);
    new (p) Struct_8002EB70;
    p->fn_vt10(o);
    p->unk18 = d->unk0;
    p->unk1C = d->unk4;
    p->unk10 = d->unk8;
    p->unk14 = d->unkC;
    p->unk16 = d->unk10;
    return p;
}

// 0x8002ED48
void Struct_8002EB70::fn_vt0C() {
    if (unk20 != 0) {
        unk20->fn_8002FAC4(this);
    }
    this->~Struct_8002EB70();
    fn_80095A24(this);
}

// 0x8002EDA4
void Struct_8002EB70::fn_8002EDA4(bool every) {
    Struct_8002EE6C* m = unk20;
    if (m == 0) {
        return;
    }
    if (Struct_80008A8C::unk0 != 0) {
        return;
    }
    if (every) {
        fn_pushBack(&m->unk40);
        return;
    }
    fn_pushBack(&m->unk38);
}

// 0x8002EE3C
void Struct_8002EB70::fn_8002EE3C() {
    if (unk20 != 0) {
        unk20->fn_8002F3E8(this);
    }
}

// 0x8002EE6C
Struct_8002EE6C::Struct_8002EE6C() : unk4(0x20), unk1C(0x10) {
    unk34 = 0;
    unk1C8 = 2;
    unk1CC = 0;
}

// 0x8002EF20
Struct_8002EE6C::~Struct_8002EE6C() {
    // Takes every part out of every group
    for (int i = 0; i < 32; i++) {
        Struct_80030048_Iter<Struct_8002EB70*> it;
        for (;;) {
            it.fn_begin(&unk48[i]);
            if (!it.fn_valid()) {
                break;
            }
            Struct_8002EE6C_Tree::Node* n = it.fn_get();
            fn_8002FAC4(n->unkC);
        }
    }
    Struct_8002FBB4* r;
    while ((r = unk34) != 0) {
        unk34 = r->unk10;
        r->~Struct_8002FBB4();
    }
}

// Takes the first part off list (0 if it's empty)
static inline Struct_8002EB70* fn_popFront(Struct_80008A8C* list) {
    Struct_80008A8C* link = list->unk0;
    if (link == list) {
        return 0;
    }
    link->unk0->unk4 = link->unk4;
    link->unk4->unk0 = link->unk0;
    link->unk4 = 0;
    link->unk0 = 0;
    return static_cast<Struct_8002EB70*>(link);
}

// 0x8002F1D4
void Struct_8002EE6C::fn_8002F1D4() {
    Struct_8002EB70* p;
    int n = unk1C8;
    while (n-- != 0 && (p = fn_popFront(&unk38)) != 0) {
        fn_8002F3E8(p);
    }
    while ((p = fn_popFront(&unk40)) != 0) {
        fn_8002F3E8(p);
    }
}

// 0x8002F2D4
void Struct_8002EE6C::fn_8002F2D4(Struct_8002EB70* p) {
    int group = 0;
    for (int mask = p->unk18; mask != 0; mask >>= 1, group++) {
        if (mask & 1) {
            unk48[group].fn_800300AC(fn_8002FC70(p));
        }
    }
}

// 0x8002F354
void Struct_8002EE6C::fn_8002F354(Struct_8002EB70* p) {
    int group = 0;
    for (int mask = p->unk18; mask != 0; mask >>= 1, group++) {
        if (mask & 1) {
            Struct_8002EE6C_Tree::Node* n = unk48[group].fn_8003015C(p);
            if (n != 0) {
                unk48[group].fn_8003010C(n);
                fn_8002FCE0(n);
            }
        }
    }
}

// The cosine of half a cone's angle (in degrees)
static inline float fn_halfConeCos(short angle) {
    return cos(0.017453292f * (0.5f * angle));
}

// p's object
static inline Struct_80021F3C* fn_objectOf(Struct_8002EB70* p) {
    return p->Struct_80023F8C::unk4;
}

// 0x8002F3E8
void Struct_8002EE6C::fn_8002F3E8(Struct_8002EB70* p) {
    Struct_8002FBB4* seen = p->unk24;
    if (seen == 0) {
        seen = fn_8002FBB4();
    }
    seen->unk0.fn_resize(0);
    p->unk24 = seen;
    Struct_80021F3C* o = fn_objectOf(p);
    RwMatrixTag* m = RwFrameGetLTM(o->unk6C);
    float rangeSq = p->unk10 * p->unk10;
    Struct_80007C74 pos(m->pos);
    Struct_80007C74 at(m->at);
    int mask = p->unk1C;
    for (int group = 0; mask != 0; mask >>= 1, group++) {
        if (!(mask & 1)) {
            continue;
        }
        for (Struct_80030048_Iter<Struct_8002EB70*> it(&unk48[group]); it.fn_valid(); it.fn_next()) {
            Struct_8002EE6C_Tree::Node* node = it.fn_get();
            Struct_80021F3C* oo = fn_objectOf(node->unkC);
            if (oo == o || !oo->unk10) {
                continue;
            }
            RwMatrixTag* om = RwFrameGetLTM(oo->unk6C);
            Struct_80007C74 oat(om->at);
            Struct_80007C74 d(om->pos.x - pos.x, om->pos.y - pos.y, om->pos.z - pos.z);
            float dist = fn_dot(d, d);
            if (dist < rangeSq) {
                dist = sqrtf(dist);
                if (dist == 0.0f) {
                    d.x = d.y = d.z = 0.0f;
                }
                d *= 1.0f / dist;
                // In p's view cone, and p in its cone
                float cosAt = fn_dot(at, d);
                if (cosAt < fn_halfConeCos(p->unk14)) {
                    continue;
                }
                if (fn_dot(oat, -d) < fn_halfConeCos(node->unkC->unk16)) {
                    continue;
                }
                Struct_8002F3E8& e = seen->unk0.fn_add();
                e.unk0 = oo;
                e.unk4 = 1 << group;
                e.unk8 = dist;
                e.unkC = cosAt;
            }
        }
    }
}

// 0x8002FAB0
void fn_8002FAB0(void* x, Struct_80023F8C* p) {
    Struct_8002EB70* a = static_cast<Struct_8002EB70*>(p);
    if (a->unk20 != 0) {
        return;
    }
    a->unk20 = (Struct_8002EE6C*)x;
}

// 0x8002FAC4
void Struct_8002EE6C::fn_8002FAC4(Struct_8002EB70* p) {
    if (p->unk20 != this) {
        return;
    }
    if (p->Struct_80008A8C::unk0 != 0) {
        p->Struct_80008A8C::unk0->unk4 = p->Struct_80008A8C::unk4;
        p->Struct_80008A8C::unk4->unk0 = p->Struct_80008A8C::unk0;
        p->Struct_80008A8C::unk4 = 0;
        p->Struct_80008A8C::unk0 = 0;
    }
    if (p->unk24 != 0) {
        fn_8002FC60(p->unk24);
        p->unk24 = 0;
    }
    if (p->unk28) {
        fn_8002F354(p);
        p->unk28 = false;
    }
    p->unk20 = 0;
}

// 0x8002FBB4
Struct_8002FBB4* Struct_8002EE6C::fn_8002FBB4() {
    Struct_8002FBB4* r = unk34;
    if (r != 0) {
        unk34 = r->unk10;
        r->unk0.fn_resize(0);
        return r;
    }
    Struct_8002FBB4* p = (Struct_8002FBB4*)unk1C.fn_alloc();
    new (p) Struct_8002FBB4;
    return p;
}

// 0x8002FC60
void Struct_8002EE6C::fn_8002FC60(Struct_8002FBB4* r) {
    r->unk10 = unk34;
    unk34 = r;
}

// 0x8002FC70
Struct_8002EE6C_Tree::Node* Struct_8002EE6C::fn_8002FC70(Struct_8002EB70* p) {
    Struct_8002EE6C_Tree::Node* n = (Struct_8002EE6C_Tree::Node*)unk4.fn_alloc();
    new (n) Struct_8002EE6C_Tree::Node;
    n->unkC = p;
    return n;
}

// 0x8002FCE0
void Struct_8002EE6C::fn_8002FCE0(Struct_8002EE6C_Tree::Node* n) {
    unk4.fn_free(n);
}

// 0x8002FCF8
// IAwareDestroy(): releases the object's awareness part
int fn_8002FCF8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        o->fn_80022AC8();
    }
    return GM_OK;
}

// 0x8002FD40
// IAwareSetPublish(groups): sets the groups the object's awareness part is published in
int fn_8002FD40(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    int groups = a_thread->ParamInt(0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8002EB70* p = o->unk40;
        if (p != 0) {
            if (p->unk20 != 0 && p->unk28) {
                // Published again in the new groups
                p->unk20->fn_8002F354(p);
                p->unk18 = groups;
                p->unk20->fn_8002F2D4(p);
            } else {
                p->unk18 = groups;
            }
        }
    }
    return GM_OK;
}

// 0x8002FEDC
// IAwareGetPublish(): the groups the object's awareness part is published in
int fn_8002FEDC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (o->unk40 != 0) {
            a_thread->PushInt(o->unk40->unk18);
        }
    }
    return GM_OK;
}

gmFunctionEntry lbl_80393730[] = {
    {"IAwareDestroy", fn_8002FCF8},
    {"IAwareSetPublish", fn_8002FD40},
    {"IAwareGetPublish", fn_8002FEDC},
};

// 0x8002FF44
void fn_8002FF44(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393730, 3);
}
