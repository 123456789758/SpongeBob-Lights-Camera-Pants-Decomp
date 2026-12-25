// The file name is made up (the original's isn't known).
// Helpers on game objects: the floor's height under a point, the collision parts (overlap tests),
// finding bones by frame names, the sound's name, and a small class that follows the object in a
// place. The names are made up.
// NON-MATCHING: 5 functions
#include "game/util/unk_8019C608.h"
#include "game/system/unk_800CB2A0.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8006E550.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

extern "C" {
RwFrame* RwFrameForAllChildren(RwFrame* frame, RwFrame* (*cb)(RwFrame* f, void* data), void* data);
}

// 0x8019C608
// The height of the floor under (x, z) in o's room (def if there's none)
float fn_8019C608(Struct_80021F3C* o, float x, float z, float def)
{
    float height = def;
    fn_8019C634(o, &height, x, z);
    return height;
}

// 0x8019C634
// Puts the floor's height under (x, z) in height (false if there's no floor)
bool fn_8019C634(const Struct_80021F3C* o, float* height, float x, float z)
{
    Struct_80007C74 from(x, 5000.0f, z);
    Struct_80007C74 to(x, -5000.0f, z);
    if (o->unk50 != 0 && o->unk50->unk58 != 0 && o->unk60[0] != 0) {
        Struct_80009DAC* room = o->unk60[0]->unk30;
        if (room != 0) {
            Struct_8000A870 hit;
            Struct_80009A94<Struct_80009DAC*> list;
            list.fn_80009A94(room);
            if (reinterpret_cast<Struct_800146B8*>(o->unk50->unk58)->fn_800158A0(&from, &to, &hit, &list)) {
                *height = hit.unkC.y;
                return true;
            }
        }
    }
    return false;
}

// 0x8019C75C
// The colour v gives (each axis from 0 to 1), with alpha a
RwRGBA fn_8019C75C(const Struct_80007C74* v, unsigned char a)
{
    RwRGBA c = {0, 0, 0, 0};
    c.red = 255.0f * v->x;
    c.green = 255.0f * v->y;
    c.blue = 255.0f * v->z;
    c.alpha = a;
    return c;
}

// 0x8019C7C4
// Makes an object from the data with the given name, in o's room
Struct_80021F3C* fn_8019C7C4(Struct_80021F3C* o, const char* from, bool children)
{
    if (o->unk50 != 0 && o->unk60[0] != 0 && o->unk60[0]->unk2C->unk8 != 0) {
        return o->unk50->fn_vt48(from, 0, o->unk60[0]->unk2C->unk8, children);
    }
    return 0;
}

// 0x8019C82C
// Finds the frame's deepest child (into data, if given)
RwFrame* fn_8019C82C(RwFrame* frame, void* data)
{
    if (data != 0) {
        *static_cast<RwFrame**>(data) = frame;
    }
    RwFrameForAllChildren(frame, fn_8019C82C, data);
    return frame;
}

// 0x8019C87C
// The bone under the frame with the given name in o's model (-1 if none)
int fn_8019C87C(Struct_80021F3C* o, const char* name)
{
    if (o->unk30 == 0) {
        return -1;
    }
    RpHAnimHierarchy* h = o->unk30->Struct_8001BF64::unk4;
    if (h == 0) {
        return -1;
    }
    RwFrame* frame = fn_800AE288(static_cast<RwFrame*>(h->unk14), name);
    if (frame == 0) {
        return -1;
    }
    RwFrame* child = 0;
    RwFrameForAllChildren(frame, fn_8019C82C, &child);
    if (child == 0) {
        return -1;
    }
    const char* bone = fn_800AE45C(child);
    if (bone == 0) {
        return -1;
    }
    Struct_8002CF54* tree = o->fn_80022E30();
    if (tree == 0) {
        return -1;
    }
    return tree->fn_8002D820(bone);
}

// 0x8019C94C
// The collision objects of every object but skip's that are switched on
void fn_8019C94C(Struct_80009A94<Struct_80009DAC*>* out, Struct_80026CAC skip)
{
    // NON-MATCHING: first draft
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (world != 0) {
        for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
            if (world->unk18C.unk0[i].unk0 != skip.unk0 && world->unk18C.unk0[i].unk0 != 0) {
                Struct_80021F3C* o = fn_getObjectCopy(world->unk18C.unk0[i]);
                if (o != 0 && o->unk2C != 0 && o->unk2C->unk18) {
                    Struct_80009DAC* c = o->unk2C->unk14;
                    if (c != 0) {
                        out->fn_80009A94(c);
                    }
                }
            }
        }
    }
}

// 0x8019CA58
// Whether h's object (a box) overlaps another object's, giving the way to it and its handle
bool fn_8019CA58(Struct_80026CAC h, Struct_80007C74* dir, unsigned int* other)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(h);
    if (o == 0 || o->unk2C == 0) {
        return false;
    }
    Struct_80009DAC* coll = o->unk2C->unk14;
    if (coll == 0) {
        return false;
    }
    Struct_80009A94<Struct_80009DAC*> list;
    fn_8019C94C(&list, h);
    const Struct_80007C74* pos = &coll->unk30;
    const Struct_80007C74* size = &coll->unk3C;
    if (coll->unk48 != 1) {
        return false;
    }
    for (unsigned int i = 0; i < list.unk4; i++) {
        Struct_80009DAC* c = list.unk0[i];
        if (c->unk58 == 4 && c != 0 && c->fn_8000A5AC(pos, size, 0)) {
            if (list.unk0[i]->unkC != 0 && list.unk0[i]->unkC->Struct_80023F8C::unk4 != 0) {
                *other = list.unk0[i]->unkC->Struct_80023F8C::unk4->unk58.unk0;
            }
            *dir = list.unk0[i]->unk30 - coll->unk30;
            return true;
        }
    }
    return false;
}

// 0x8019CCF4
// The handle of the object in the contact that isn't h's
Struct_80026CAC fn_8019CCF4(const Struct_8000A0B4* c, const Struct_80026CAC* h)
{
    // NON-MATCHING: first draft
    Struct_80021F3C* o = c->unk0.unk24->unkC->Struct_80023F8C::unk4;
    if (o->unk58.unk0 != h->unk0) {
        return o->unk58;
    }
    return c->unk28->unkC->Struct_80023F8C::unk4->unk58;
}

// 0x8019CD34
// Whether o's collision box is clear, giving where the thing it hits is (true if it's switched off)
bool fn_8019CD34(Struct_80021F3C* o, Struct_80007C74* hit)
{
    Struct_80030D80* part = o->unk2C;
    if (part->unk18) {
        return true;
    }
    part->fn_80030B20(RwFrameGetLTM(o->unk6C));
    Struct_800146B8* world = reinterpret_cast<Struct_800146B8*>(o->unk50->unk58);
    Struct_80009DAC* obj = o->unk2C->unk14;
    Struct_80009DAC* found = 0;
    if (!world->fn_80014EEC(&obj->unk30, &obj->unk3C, obj->unk58, 0, &found)) {
        o->unk2C->fn_vt20(true);
        return true;
    }
    if (hit != 0) {
        *hit = found->unk30;
    }
    return false;
}

// 0x8019CE1C
// As above, testing a sphere at the bottom of the object's box
bool fn_8019CE1C(Struct_80021F3C* o, Struct_80007C74* hit)
{
    Struct_80030D80* part = o->unk2C;
    if (part->unk18) {
        return true;
    }
    part->fn_80030B20(RwFrameGetLTM(o->unk6C));
    Struct_800146B8* world = reinterpret_cast<Struct_800146B8*>(o->unk50->unk58);
    Struct_80009DAC* obj = o->unk2C->unk14;
    Struct_80007C74 p = obj->unk30;
    Struct_80009DAC* found = 0;
    p.y -= obj->unk3C.y;
    if (!world->fn_80014C88(obj->unk3C.x, &p, obj->unk58, 0, &found)) {
        o->unk2C->fn_vt20(true);
        return true;
    }
    if (hit != 0) {
        *hit = found->unk30;
    }
    return false;
}

// 0x8019CF28
// Whether o's box is clear of everything with the given masks, giving where the thing it hits is
bool fn_8019CF28(Struct_80021F3C* o, unsigned int mask58, unsigned int mask5C, Struct_80007C74* hit)
{
    // NON-MATCHING: first draft
    Struct_800146B8* world = reinterpret_cast<Struct_800146B8*>(o->unk50->unk58);
    Struct_80009DAC* obj = o->unk2C->unk14;
    Struct_80009DAC* found = 0;
    unsigned int old5C = obj->unk5C;
    unsigned int old58 = obj->unk58;
    obj->unk58 = 0;
    obj->unk5C = 0;
    if (!world->fn_80014EEC(&obj->unk30, &obj->unk3C, mask58 | mask5C, 0, &found)) {
        obj->unk58 = mask58;
        obj->unk5C = mask5C;
        return true;
    }
    obj->unk58 = old58;
    obj->unk5C = old5C;
    if (hit != 0) {
        *hit = found->unk30;
    }
    return false;
}

// 0x8019CFE0
// Starts and stops updating a part
void fn_8019CFE0(Struct_8002CE84* p, bool on)
{
    // NON-MATCHING: first draft
    if (on) {
        p->unk1C = 0;
        // (the original also works out how long it has been, and does nothing with it)
        unsigned int now = lbl_804E67C8->unk130;
        p->Struct_8002CE84_Base::unk4 = now;
    } else {
        p->unk1C = -1;
        if ((unsigned int)p->Struct_8002CE84_Base::unk0 == 0) {
            p->Struct_8002CE84_Base::unk0 = p->unk1C;
        } else {
            p->Struct_8002CE84_Base::unk0--;
        }
    }
    p->unk24 &= ~0x10;
}

// 0x8019D054
// Looks up the number whose name starts with name
bool Struct_8019D054::fn_8019D054(const Struct_8009A2A8& name, float* out) const
{
    Struct_8019D054_Data* data = unk0;
    if (data == 0) {
        return false;
    }
    for (unsigned int i = 0; i < data->unk2C.unk4; i++) {
        Struct_8019D054_Entry& e = data->unk2C[i];
        if (e.unk4.fn_8009B408(name.unk0) == 0) {
            *out = e.unk0;
            return true;
        }
    }
    return false;
}

// 0x8019D0E4
// The sound's name
Struct_8009A2A8 fn_8019D0E4(const Struct_800477D4* s)
{
    return s->unkC;
}

// 0x8019D108
Struct_8019D108::Struct_8019D108()
{
    fn_8019D2CC();
}

// 0x8019D14C
Struct_8019D108::~Struct_8019D108()
{
}

// 0x8019D194
// Its object (0 if none)
Struct_80021F3C* Struct_8019D108::fn_8019D194() const
{
    Struct_80021F3C* o = fn_getObjectCopy(unk8);
    return o != 0 ? o : 0;
}

// 0x8019D1E8
bool Struct_8019D108::fn_8019D1E8()
{
    return fn_getObject(unk8) != 0;
}

// 0x8019D22C
bool Struct_8019D108::fn_8019D22C()
{
    bool b = fn_getObject(unk8) != 0;
    if (b) {
        b = unkD;
    }
    return b;
}

// 0x8019D27C
bool Struct_8019D108::fn_8019D27C()
{
    bool b = fn_getObject(unk8) == 0;
    if (b) {
        b = unkC;
    }
    return b;
}

// 0x8019D2CC
// Forgets everything
void Struct_8019D108::fn_8019D2CC()
{
    unkD = false;
    unkC = false;
    unkE = false;
    unkF = false;
    unk10 = false;
    unk8.unk0 = 0;
    unk4 = 0.0f;
    unk14 = 0.0f;
    unk18 = 0.0f;
    unk1C = 1.0f;
}

// 0x8019D304
// Restarts its time
void Struct_8019D108::fn_8019D304()
{
    unk4 = 0.0f;
}

// 0x8019D310
// Called with an object that's there (on) or has left; false if it already has another
bool Struct_8019D108::fn_8019D310(Struct_80021F3C* o, float dt, bool on)
{
    if (on) {
        if (fn_getObject(unk8) != 0 && unk8.unk0 != o->unk58.unk0) {
            return false;
        }
        if (unk8.unk0 != o->unk58.unk0) {
            fn_8019D2CC();
            unk8 = o->unk58;
            unkD = true;
        } else {
            unkD = false;
            if (unkF) {
                unk4 += dt;
            } else if (unk4 > 0.0f && unk4 < 0.3f) {
                unk4 -= dt;
            }
        }
        return true;
    }
    if (unk8.unk0 == o->unk58.unk0) {
        unkC = true;
        unk8.unk0 = 0;
    } else {
        unkC = false;
    }
    return true;
}

// 0x8019D448
bool Struct_8019D108::fn_8019D448(float t)
{
    bool b = fn_getObject(unk8) != 0;
    if (b) {
        b = unk4 > t;
    }
    return b;
}
