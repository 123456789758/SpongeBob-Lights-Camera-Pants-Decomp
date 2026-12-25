// The file name is made up (the original's isn't known).
// A room: its resources and collision, the objects and lights in it, and drawing it (and the rooms
// seen through its portals). The names are made up.
// NON-MATCHING: 5 of 24 functions (constructor 98.8%, fn_vt34 91% - the frustum's vectors get
// constructed here but not in the original, fn_8006EE38, fn_vt3C and fn_8006F4C0 - register order).
#include "engine/world/unk_8006E550.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include <string.h>

// The frustum the rooms are being drawn through
extern Struct_80093398* lbl_804E67D0;
// The offset of a clump's extension data
extern int lbl_804E6944;

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, void* tolerance);
void fn_80351788(void* clump);
}

// An object's kind of light (what some objects keep at 0x74): its type (0x80 lit by the room,
// 1 the room's own light) and how far it reaches
enum { kLightRoom = 0x80 };
struct Struct_8006F5D8_Light {
    unsigned char unk0;
    unsigned char unk1;
    int unk4[4];
    float unk14;
};

// An object with a light
class Struct_8006F5D8_Object : public Struct_80021F3C {
public:
    int unk70;
    Struct_8006F5D8_Light* unk74;
};

// Whether o is a light of the given type
static inline bool fn_isLight(Struct_80021F3C* o, int type) {
    Struct_8006F5D8_Light* l = ((Struct_8006F5D8_Object*)o)->unk74;
    return (o->unk54 & 0x20) != 0 && l != 0 && l->unk1 == type;
}

// A clump (only its frame is used)
struct Struct_8006EB20_Clump {
    int unk0;
    RwFrame* unk4;
};

// The clump's collision mesh (its extension data)
struct Struct_8006EB20_Ext {
    int unk0;
    Struct_8000C478* unk4;
};

// Whatever's waiting to be told the rooms changed
void fn_80068798();

Struct_8006E550::Struct_8006E550(Struct_8005DF84* world, Struct_8006E550_Data* data) {
    // NON-MATCHING: register moves; register allocation, stack layout (1 fewer instruction than the original)
    unk24 = 0;
    unk28 = world;
    unk2C = data;
    unk30 = 0;
    unk44 = 0;
    unk58 = data->unk14;
    unk5C = data->unk18;
    unk60 = data->unk1C;
    unk64 = 0;
    unk68 = 0;
    if (strcmp(data->unk8, "zpw") != 0) {
        fn_80064490(world->fn_8005F4CC(data->unk20));
    }
    Struct_80007C74 min = data->unk28;
    Struct_80007C74 max = data->unk34;
    world->unk58->fn_800140A8((unsigned int)this, min, max);
}

Struct_8006E550::~Struct_8006E550() {
    fn_800644D4();
}

void Struct_8006E550::fn_vt20() {
    unk24 |= 4;
    fn_vt28();
    for (unsigned int i = 0; i < unk8C.unk4; i++) {
        Struct_8006440C* r = unk8C.unk0[i];
        r->~Struct_8006440C();
        fn_80095A24(r);
    }
    unk8C.fn_resize(0);
    unk28->unk58->fn_80014184((unsigned int)this);
    delete this;
}

// Whether all of the given state bits are set
static inline bool fn_hasState(const Struct_8006E550* r, unsigned int bits) {
    return (r->unk24 & bits) == bits;
}

bool Struct_8006E550::fn_vt24() {
    if (!fn_hasState(this, 4)) {
        unk24 |= 4;
        fn_80064504();
        for (unsigned int i = 0; i < unk8C.unk4; i++) {
            unk8C.unk0[i]->fn_80064504();
        }
        for (unsigned int i = 0; i < unk34.unk4; i++) {
            unk34.unk0[i]->fn_vt30();
        }
        fn_80068798();
    }
    return true;
}

bool Struct_8006E550::fn_vt28() {
    unsigned int i;
    if (fn_hasState(this, 4)) {
        fn_8006EC4C(4);
        if (unk44 != 0) {
            unk44 = 0;
        }
        if (Struct_8006440C::unk10) {
            fn_8006454C();
        }
        for (i = 0; i < unk34.unk4; i++) {
            Struct_80021F3C* o = unk34.unk0[i];
            if (!o->fn_80023760(false)) {
                o->fn_vt34();
            }
        }
        if (unk30 != 0) {
            if (unk30->unk4C != 0) {
                unk30->unk4C->fn_800145E8(unk30);
            }
            delete unk30;
            unk30 = 0;
        }
        for (i = 0; i < unk8C.unk4; i++) {
            unk8C.unk0[i]->fn_8006454C();
        }
    }
    return true;
}

// Optimises a frame's matrices (and its children's)
static RwFrame* fn_8006EAB8(RwFrame* frame, void* data) {
    RwMatrixOptimize(&frame->unk10, 0);
    RwMatrixOptimize(RwFrameGetLTM(frame), 0);
    RwFrameForAllChildren(frame, fn_8006EAB8, data);
    return frame;
}

void Struct_8006E550::fn_vt0C() {
    unk44 = fn_800646AC(unk2C->unk24);
    if (unk44 != 0) {
        fn_8006EAB8(((Struct_8006EB20_Clump*)unk44)->unk4, 0);
        fn_800ADF84(static_cast<RpClump*>(unk44), &unk48);
        Struct_8006EB20_Ext* ext = (Struct_8006EB20_Ext*)((char*)unk44 + lbl_804E6944);
        if (ext->unk4 != 0) {
            unk30 = new Struct_8000B700;
            unk30->fn_8000B7C0(ext->unk4);
            unk30->unk58 = 1;
            unk30->unk5C = 0x106;
            unk28->unk58->fn_80014234(unk30, (unsigned int)this, true);
        }
    }
    if ((unk24 & 8) != 8) {
        fn_vt40();
    }
    unk24 |= 0x20;
}

void Struct_8006E550::fn_8006EC4C(unsigned int flags) {
    if ((unk24 & 0x20) == 0x20 && (unk24 & 8) == 8 && (flags & 8) != 0) {
        fn_vt40();
    }
    unk24 &= ~flags;
}

bool Struct_8006E550::fn_vt2C(Struct_80021F3C* o) {
    unk34.fn_80009A94(o);
    Struct_8006F5D8_Light* l;
    if ((o->unk54 & 0x20) && (l = ((Struct_8006F5D8_Object*)o)->unk74) != 0 && (int)l->unk1 == kLightRoom) {
        fn_8006F5D8(o);
    }
    return true;
}

bool Struct_8006E550::fn_vt30(Struct_80021F3C* o) {
    unsigned int i = unk34.fn_find(o);
    if (i != -1) {
        unk34.fn_removeAt(i);
        Struct_8006F5D8_Light* l;
        if ((o->unk54 & 0x20) && (l = ((Struct_8006F5D8_Object*)o)->unk74) != 0 && (int)l->unk1 == kLightRoom) {
            fn_8006F674(o);
        }
        return true;
    }
    return false;
}

void Struct_8006E550::fn_8006EE38(Struct_8006477C* r) {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    Struct_8006440C* u = new (fn_800959F4(sizeof(Struct_8006440C), 0)) Struct_8006440C;
    u->fn_80064490(r);
    unk8C.fn_80009A94(u);
}

// A portal (Struct_8001EBCC_Portal) as the frustum code takes it: its polygon and plane in this
// unit's vector and plane types. The collision unit (finished) declares them with Struct_800059D4,
// a vector type with different inline copies, so the two can't be one type until the vector
// types are merged.
struct Struct_8006EED0 {
    int unk0;
    int unk4;
    int unk8;
    Struct_80007C74* unkC;
    Struct_8000DCDC unk10;
    unsigned int unk20;
    int unk24;
    unsigned int unk28;
};

void Struct_8006E550::fn_vt34(Struct_80093398* frustum, Struct_8006E550* from) {
    // NON-MATCHING: register moves, integer arithmetic, ours makes a call that the original inlines; register allocation (8 more instructions than the original)
    lbl_804E67D0 = frustum;
    if (!Struct_8006440C::unk10) {
        return;
    }
    unk24 |= 1;
    if (unk44 != 0) {
        fn_80351788(unk44);
    }
    Struct_80093398 view;
    unk28->fn_800609CC(&unk34, false);
    unsigned int count = unk2C->unk40;
    for (unsigned int i = 0; i < count; i++) {
        Struct_8006EED0* p = (Struct_8006EED0*)unk2C->unk44[i];
        if (p->unk20 == -1 || (p->unk28 & 1) != 0) {
            continue;
        }
        Struct_8006E550* room = (Struct_8006E550*)unk28->unk20[p->unk20];
        if (room == from || room == 0) {
            continue;
        }
        if (frustum->fn_80093160(p->unkC, p->unk8, &p->unk10, &view)) {
            Struct_80175B84* top = fn_80176014();
            top->unk54 = view;
            top->unkF0 = 1;
            room->fn_vt34(&view, this);
        }
    }
}

void Struct_8006E550::fn_8006F0F0(int x) {
    if (unk2C->unkC != 0) {
        for (unsigned int i = 0; i < unk2C->unkC; i++) {
            ((Struct_8006E550*)unk28->unk20[unk2C->unk10[i]])->unk64 = x;
        }
        return;
    }
    for (unsigned int i = 0; i < unk28->unk1C; i++) {
        ((Struct_8006E550*)unk28->unk20[i])->unk64 = x;
    }
}

void Struct_8006E550::fn_8006F178() {
    if (!fn_hasState(this, 2)) {
        unk24 |= 2;
        for (unsigned int i = 0; i < unk34.unk4; i++) {
            unk34.unk0[i]->fn_vt40(true);
        }
    }
}

void Struct_8006E550::fn_8006F208() {
    if (fn_hasState(this, 2)) {
        unk24 &= ~2;
        for (unsigned int i = 0; i < unk34.unk4; i++) {
            if (!unk34.unk0[i]->fn_80023800(false)) {
                unk34.unk0[i]->fn_vt40(false);
            }
        }
    }
}

bool Struct_8006E550::fn_vt3C() const {
    // NON-MATCHING: register allocation, offsets or constants
    if (!Struct_8006440C::unk10) {
        return false;
    }
    unsigned int n = unk34.unk4;
    Struct_80021F3C** o = unk34.unk0;
    for (unsigned int i = 0; i < n; i++, o++) {
        if (!(*o)->unk10) {
            return false;
        }
        Struct_8001DA18* anim = (*o)->unk30;
        if (anim != 0 && !anim->fn_vt78()) {
            return false;
        }
    }
    return true;
}

void Struct_8006E550::fn_8006F360() {
    unsigned int i;
    unk6C.fn_resize(0);
    for (i = 0; i < unk34.unk4; i++) {
        Struct_80021F3C* o = unk34.unk0[i];
        Struct_8006F5D8_Light* l;
        if ((o->unk54 & 0x20) && (l = ((Struct_8006F5D8_Object*)o)->unk74) != 0 && (int)l->unk1 == 1 && unk6C.unk4 < 2) {
            unk6C.fn_80009A94(o->unk58);
        }
    }
    if (unk6C.unk4 == 0) {
        for (i = 0; i < unk28->unk68.unk4; i++) {
            unk6C.fn_80009A94(unk28->unk68.unk0[i]);
        }
    }
}

int Struct_8006E550::fn_8006F4C0(float r, Struct_80021F3C** out, int max,
                                 const Struct_80007C74* p) {
    // NON-MATCHING: register allocation
    unsigned int n = 0;
    unsigned int i;
    for (i = 0; i < unk7C.unk4; i++) {
        Struct_8006F5D8* e = &unk7C.unk0[i];
        float reach = r + e->unkC;
        if ((*p - e->unk0).fn_lengthSq() < reach * reach) {
            out[n++] = e->unk10;
            if (n == max) {
                break;
            }
        }
    }
    return n;
}

void Struct_8006E550::fn_8006F570() {
    for (unsigned int i = 0; i < unk7C.unk4; i++) {
        fn_8006F78C(&unk7C.unk0[i]);
    }
}

void Struct_8006E550::fn_8006F5D8(Struct_80021F3C* o) {
    Struct_8006F5D8& e = unk7C.fn_add();
    e.unk10 = o;
    RwMatrix* m = RwFrameGetLTM(o->unk6C);
    e.unk0.x = m->unk30.x;
    e.unk0.y = m->unk30.y;
    e.unk0.z = m->unk30.z;
    e.unkC = ((Struct_8006F5D8_Object*)o)->unk74->unk14;
}

void Struct_8006E550::fn_8006F674(Struct_80021F3C* o) {
    for (unsigned int i = 0; i < unk7C.unk4; i++) {
        if (unk7C.unk0[i].unk10 == o) {
            unk7C.fn_removeAt(i);
            return;
        }
    }
}

void Struct_8006E550::fn_vt40() {
    unk24 |= 0x10;
    for (unsigned int i = 0; i < unk34.unk4; i++) {
        unk34.unk0[i]->fn_vt28();
    }
}

void Struct_8006E550::fn_8006F78C(Struct_8006F5D8* e) {
    RwMatrix* m = RwFrameGetLTM(e->unk10->unk6C);
    e->unk0.x = m->unk30.x;
    e->unk0.y = m->unk30.y;
    e->unk0.z = m->unk30.z;
    e->unkC = ((Struct_8006F5D8_Object*)e->unk10)->unk74->unk14;
}
