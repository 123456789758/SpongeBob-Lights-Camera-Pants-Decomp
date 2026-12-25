// The file name is made up (the original's isn't known).
// Awareness: an object's part that publishes it in some of 32 groups and looks for the objects
// published in others, keeping the ones in range and in its view cone (whose own cone it's in),
// and the manager keeping each group's parts in a tree and letting a few parts look each frame.
// Then the scripts' awareness functions (destroying an object's awareness part, and setting and
// getting the groups it's published in). The names are made up.
// NON-MATCHING: 8 functions are at 90-99% (register choice in the pool and iterator constructors,
// scheduling in the tree erase and the list functions); the rest match.
#include "engine/objects/parts/unk_8002EAFC.h"
#include "engine/objects/parts/unk_8002FCF8.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

Struct_8002EB70::~Struct_8002EB70() {}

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
    unsigned int unk0;
    unsigned int unk4;
    float unk8;
    float unkC;
    float unk10;
};

Struct_80023F8C* fn_8002EC4C(Struct_80021F3C* o, void* data) {
    // NON-MATCHING: register allocation
    Struct_8002EC4C* d = (Struct_8002EC4C*)data;
    Struct_8002EB70* p = new (fn_800959F4(sizeof(Struct_8002EB70), 0)) Struct_8002EB70;
    p->fn_vt10(o);
    p->unk18 = d->unk0;
    p->unk1C = d->unk4;
    p->unk10 = d->unk8;
    p->unk14 = d->unkC;
    p->unk16 = d->unk10;
    return p;
}

void Struct_8002EB70::fn_vt0C() {
    if (unk20 != 0) {
        unk20->fn_8002FAC4(this);
    }
    this->~Struct_8002EB70();
    fn_80095A24(this);
}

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

void Struct_8002EB70::fn_8002EE3C() {
    if (unk20 != 0) {
        unk20->fn_8002F3E8(this);
    }
}

Struct_8002EE6C::Struct_8002EE6C() : unk4(0x20), unk1C(0x10) {
    unk34 = 0;
    unk1C8 = 2;
    unk1CC = 0;
}

Struct_8002EE6C::~Struct_8002EE6C() {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    // Takes every part out of every group
    for (int i = 0; i < 32; i++) {
        for (;;) {
            Struct_80030048_Iter<Struct_8002EB70*> it(&unk48[i]);
            if (!it.fn_valid()) {
                break;
            }
            fn_8002FAC4(it.fn_get()->unkC);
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

void Struct_8002EE6C::fn_8002F2D4(Struct_8002EB70* p) {
    int group = 0;
    for (int mask = p->unk18; mask != 0; mask >>= 1, group++) {
        if (mask & 1) {
            unk48[group].fn_800300AC(fn_8002FC70(p));
        }
    }
}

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

void Struct_8002EE6C::fn_8002F3E8(Struct_8002EB70* p) {
    // NON-MATCHING: register allocation (integer and float)
    Struct_8002FBB4* seen = p->unk24;
    if (seen == 0) {
        seen = fn_8002FBB4();
    }
    seen->unk0.fn_resize(0);
    p->unk24 = seen;
    Struct_80021F3C* o = p->Struct_80023F8C::unk4;
    RwMatrix* m = RwFrameGetLTM(o->unk6C);
    float rangeSq = p->unk10 * p->unk10;
    Struct_80007C74 pos(m->unk30);
    Struct_80007C74 at(m->unk20);
    int group = 0;
    for (int mask = p->unk1C; mask != 0; mask >>= 1, group++) {
        if (!(mask & 1)) {
            continue;
        }
        for (Struct_80030048_Iter<Struct_8002EB70*> it(&unk48[group]); it.fn_valid(); it.fn_next()) {
            Struct_8002EE6C_Tree::Node* node = it.fn_get();
            Struct_80021F3C* oo = node->unkC->Struct_80023F8C::unk4;
            if (oo == o || !oo->unk10) {
                continue;
            }
            RwMatrix* om = RwFrameGetLTM(oo->unk6C);
            Struct_80007C74 d(om->unk30.x - pos.x, om->unk30.y - pos.y, om->unk30.z - pos.z);
            Struct_80007C74 oat(om->unk20);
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

void fn_8002FAB0(void* x, Struct_80023F8C* p) {
    Struct_8002EB70* a = static_cast<Struct_8002EB70*>(p);
    if (a->unk20 != 0) {
        return;
    }
    a->unk20 = (Struct_8002EE6C*)x;
}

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

Struct_8002FBB4* Struct_8002EE6C::fn_8002FBB4() {
    // NON-MATCHING: instruction order
    Struct_8002FBB4* r = unk34;
    if (r != 0) {
        unk34 = r->unk10;
        r->unk0.fn_resize(0);
        return r;
    }
    return new (unk1C.fn_alloc()) Struct_8002FBB4;
}

void Struct_8002EE6C::fn_8002FC60(Struct_8002FBB4* r) {
    r->unk10 = unk34;
    unk34 = r;
}

Struct_8002EE6C_Tree::Node* Struct_8002EE6C::fn_8002FC70(Struct_8002EB70* p) {
    // NON-MATCHING: instruction order; register allocation
    Struct_8002EE6C_Tree::Node* n = new (unk4.fn_alloc()) Struct_8002EE6C_Tree::Node;
    n->unkC = p;
    return n;
}

void Struct_8002EE6C::fn_8002FCE0(Struct_8002EE6C_Tree::Node* n) {
    unk4.fn_free(n);
}

// IAwareDestroy(): releases the object's awareness part
int fn_8002FCF8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        o->fn_80022AC8();
    }
    return GM_OK;
}

// IAwareSetPublish(groups): sets the groups the object's awareness part is published in
int fn_8002FD40(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    int groups = a_thread->ParamInt(0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8002EB70* p = static_cast<Struct_8002EB70*>(o->unk40);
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

// IAwareGetPublish(): the groups the object's awareness part is published in
int fn_8002FEDC(gmThread* a_thread) {
    // NON-MATCHING: register allocation
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8002EB70* p = static_cast<Struct_8002EB70*>(o->unk40);
        if (p != 0) {
            a_thread->PushInt(p->unk18);
        }
    }
    return GM_OK;
}

gmFunctionEntry lbl_80393730[] = {
    {"IAwareDestroy", fn_8002FCF8},
    {"IAwareSetPublish", fn_8002FD40},
    {"IAwareGetPublish", fn_8002FEDC},
};

void fn_8002FF44(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393730, 3);
}
