// The file name is made up (the original's isn't known).
// A room: its resources and collision, the objects and lights in it, and drawing it (and the rooms
// seen through its portals). The names are made up.
#include "engine/world/unk_8006E550.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include "engine/world/unk_8035550C.h"
#include "engine/objects/unk_803508D0.h"
#include "engine/world/unk_8005C3B0.h"
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The frustum the rooms are being drawn through
extern Struct_80093398* lbl_804E67D0;
// The offset of a clump's extension data
extern int lbl_804E6944;

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, void* tolerance);
void fn_80351788(void* clump);
}

// The kinds (subtypes) of the lights some objects keep at 0x74: 0x80 lit by the room, 1 the room's
// own light
enum { kLightRoom = 0x80 };
// An object with a light
class Struct_8006F5D8_Object : public Struct_80021F3C {
public:
    /* 0x70 */ int unk70;
    /* 0x74 */ RpLight* unk74;
};

// Whether o is a light of the given type
static inline bool fn_isLight(Struct_80021F3C* o, int type) {
    RpLight* l = ((Struct_8006F5D8_Object*)o)->unk74;
    return (o->unk54 & 0x20) != 0 && l != 0 && l->object.object.subType == type;
}

// The clump's collision mesh (its extension data)
struct Struct_8006EB20_Ext {
    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_8000C478* unk4;
};

// Whatever's waiting to be told the rooms changed
void fn_80068798();

// 0x8006E550
Struct_8006E550::Struct_8006E550(Struct_8005DF84* world, Struct_8006E550_Data* data) {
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
        Struct_8006477C* r = world->fn_8005F4CC(data->unk20);
        fn_80064490(r);
    }
    world->unk58->fn_800140A8((unsigned int)this, Struct_80007C74(data->unk28), Struct_80007C74(data->unk34));
}

// 0x8006E6DC
Struct_8006E550::~Struct_8006E550() {
    fn_800644D4();
}

// 0x8006E7B8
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

// 0x8006E8B0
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

// 0x8006E974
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

// 0x8006EAB8
// Optimises a frame's matrices (and its children's)
static RwFrame* fn_8006EAB8(RwFrame* frame, void* data) {
    RwMatrixOptimize(&frame->unk10, 0);
    RwMatrixOptimize(RwFrameGetLTM(frame), 0);
    RwFrameForAllChildren(frame, fn_8006EAB8, data);
    return frame;
}

// 0x8006EB20
void Struct_8006E550::fn_vt0C() {
    unk44 = static_cast<RpClump*>(fn_800646AC(unk2C->unk24));
    if (unk44 != 0) {
        fn_8006EAB8(static_cast<RwFrame*>(unk44->object.parent), 0);
        fn_800ADF84(unk44, &unk48);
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

// 0x8006EC4C
void Struct_8006E550::fn_8006EC4C(unsigned int flags) {
    if ((unk24 & 0x20) == 0x20 && (unk24 & 8) == 8 && (flags & 8) != 0) {
        fn_vt40();
    }
    unk24 &= ~flags;
}

// 0x8006ECC0
bool Struct_8006E550::fn_vt2C(Struct_80021F3C* o) {
    unk34.fn_80009A94(o);
    RpLight* l;
    if ((o->unk54 & 0x20) && (l = ((Struct_8006F5D8_Object*)o)->unk74) != 0 && (int)l->object.object.subType == kLightRoom) {
        fn_8006F5D8(o);
    }
    return true;
}

// 0x8006ED60
bool Struct_8006E550::fn_vt30(Struct_80021F3C* o) {
    unsigned int i = unk34.fn_find(o);
    if (i != -1) {
        unk34.fn_removeAt(i);
        RpLight* l;
        if ((o->unk54 & 0x20) && (l = ((Struct_8006F5D8_Object*)o)->unk74) != 0 && (int)l->object.object.subType == kLightRoom) {
            fn_8006F674(o);
        }
        return true;
    }
    return false;
}

// 0x8006EE38
void Struct_8006E550::fn_8006EE38(Struct_8006477C* r) {
    Struct_8006440C* u = (Struct_8006440C*)fn_800959F4(sizeof(Struct_8006440C), 0);
    new (u) Struct_8006440C;
    u->fn_80064490(r);
    unk8C.fn_80009A94(u);
}

// A portal (Struct_8001EBCC_Portal) as the frustum code takes it: its polygon and plane in this
// unit's vector and plane types. The collision unit (finished) declares them with Struct_800059D4,
// a vector type with different inline copies, so the two can't be one type until the vector
// types are merged.
struct Struct_8006EED0 {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_80007C74* unkC;
    /* 0x10 */ Struct_8000DCDC unk10;
    /* 0x20 */ unsigned int unk20;
    /* 0x24 */ int unk24;
    /* 0x28 */ unsigned int unk28;
};

// How many portals the room has
static inline unsigned int fn_portalCount(const Struct_8006E550_Data* data) {
    return data->unk40;
}

// 0x8006EED0
void Struct_8006E550::fn_vt34(Struct_80093398* frustum, Struct_8006E550* from) {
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
    unsigned int count = fn_portalCount(unk2C);
    for (unsigned int i = 0; i < count; i++) {
        Struct_8006EED0* p = (Struct_8006EED0*)unk2C->unk44[i];
        if (p->unk20 == -1 || (p->unk28 & 1) != 0) {
            continue;
        }
        Struct_8006E550* room = unk28->unk20[p->unk20];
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

// 0x8006F0F0
void Struct_8006E550::fn_8006F0F0(int x) {
    if (unk2C->unkC != 0) {
        for (unsigned int i = 0; i < unk2C->unkC; i++) {
            unk28->unk20[unk2C->unk10[i]]->unk64 = x;
        }
        return;
    }
    for (unsigned int i = 0; i < unk28->unk1C; i++) {
        unk28->unk20[i]->unk64 = x;
    }
}

// 0x8006F178
void Struct_8006E550::fn_8006F178() {
    if (!fn_hasState(this, 2)) {
        unk24 |= 2;
        for (unsigned int i = 0; i < unk34.unk4; i++) {
            unk34.unk0[i]->fn_vt40(true);
        }
    }
}

// 0x8006F208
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

// 0x8006F2B0
bool Struct_8006E550::fn_vt3C() const {
    if (!Struct_8006440C::unk10) {
        return false;
    }
    unsigned int n;
    Struct_80021F3C** o = unk34.unk0;
    n = unk34.unk4;
    for (unsigned int i = 0; i < n; o++, i++) {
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

// 0x8006F360
void Struct_8006E550::fn_8006F360() {
    unsigned int i;
    unk6C.fn_resize(0);
    for (i = 0; i < unk34.unk4; i++) {
        Struct_80021F3C* o = unk34.unk0[i];
        RpLight* l;
        if ((o->unk54 & 0x20) && (l = ((Struct_8006F5D8_Object*)o)->unk74) != 0 && (int)l->object.object.subType == 1 && unk6C.unk4 < 2) {
            unk6C.fn_80009A94(o->unk58);
        }
    }
    if (unk6C.unk4 == 0) {
        for (i = 0; i < unk28->unk68.unk4; i++) {
            unk6C.fn_80009A94(unk28->unk68.unk0[i]);
        }
    }
}

// 0x8006F4C0
int Struct_8006E550::fn_8006F4C0(float r, Struct_80021F3C** out, int max,
                                 const Struct_80007C74* p) {
    Struct_8006F5D8* e;
    unsigned int i;
    unsigned int n = 0;
    for (i = 0; i < unk7C.unk4; i++) {
        e = &unk7C.unk0[i];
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

// 0x8006F570
void Struct_8006E550::fn_8006F570() {
    for (unsigned int i = 0; i < unk7C.unk4; i++) {
        fn_8006F78C(&unk7C.unk0[i]);
    }
}

// 0x8006F5D8
void Struct_8006E550::fn_8006F5D8(Struct_80021F3C* o) {
    Struct_8006F5D8& e = unk7C.fn_add();
    e.unk10 = o;
    RwMatrixTag* m = RwFrameGetLTM(o->unk6C);
    e.unk0.x = m->pos.x;
    e.unk0.y = m->pos.y;
    e.unk0.z = m->pos.z;
    e.unkC = ((Struct_8006F5D8_Object*)o)->unk74->radius;
}

// 0x8006F674
void Struct_8006E550::fn_8006F674(Struct_80021F3C* o) {
    for (unsigned int i = 0; i < unk7C.unk4; i++) {
        if (unk7C.unk0[i].unk10 == o) {
            unk7C.fn_removeAt(i);
            return;
        }
    }
}

// 0x8006F710
void Struct_8006E550::fn_vt40() {
    unk24 |= 0x10;
    for (unsigned int i = 0; i < unk34.unk4; i++) {
        unk34.unk0[i]->fn_vt28();
    }
}

// 0x8006F78C
void Struct_8006E550::fn_8006F78C(Struct_8006F5D8* e) {
    RwMatrixTag* m = RwFrameGetLTM(e->unk10->unk6C);
    e->unk0.x = m->pos.x;
    e->unk0.y = m->pos.y;
    e->unk0.z = m->pos.z;
    e->unkC = ((Struct_8006F5D8_Object*)e->unk10)->unk74->radius;
}
