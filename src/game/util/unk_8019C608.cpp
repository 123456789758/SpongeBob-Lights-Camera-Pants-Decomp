// The file name is made up (the original's isn't known).
// Helpers on game objects: the floor's height under a point, the collision parts (overlap tests),
// finding bones by frame names, and the sound's name. The names are made up.
#include "game/util/unk_8019C608.h"
#include "game/system/unk_800CB2A0.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8006E550.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"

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
            if (o->unk50->unk58->fn_800158A0(&from, &to, &hit, &list)) {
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
    RwFrame* frame = fn_800AE288(h->unk14, name);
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

// What o is touched by
static inline Struct_80009DAC* fn_collision(Struct_80021F3C* o) {
    return o->unk2C->unk14;
}

// 0x8019C94C
// The collision objects of every object but skip's that are switched on
void fn_8019C94C(Struct_80009A94<Struct_80009DAC*>* out, Struct_80026CAC skip)
{
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    if (world != 0) {
        for (int i = 0; i < world->unk18C.unk4; i++) {
            if (!(world->fn_players()[i] == skip) && world->fn_players()[i].unk0 != 0) {
                Struct_80021F3C* o = fn_getObjectCopy(world->fn_players()[i]);
                if (o != 0 && o->unk2C != 0 && o->unk2C->unk18) {
                    if (fn_collision(o) != 0) {
                        out->fn_80009A94(fn_collision(o));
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
    Struct_80021F3C* o = fn_getObject(h);
    if (o == 0 || o->unk2C == 0) {
        return false;
    }
    Struct_80009DAC* coll = fn_collision(o);
    if (coll == 0) {
        return false;
    }
    Struct_80009A94<Struct_80009DAC*> list;
    fn_8019C94C(&list, h);
    const Struct_80007C74* pos = coll->fn_center();
    const Struct_80007C74* size = coll->fn_extent();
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

// o's handle
static inline Struct_80026CAC fn_handleOf(const Struct_80021F3C* o) {
    return o->unk58;
}

// 0x8019CCF4
// The handle of the object in the contact that isn't h's
Struct_80026CAC fn_8019CCF4(const Struct_8000A0B4* c, const Struct_80026CAC* h)
{
    Struct_80021F3C* o = c->unk0.unk24->unkC->Struct_80023F8C::unk4;
    if (o->unk58.unk0 != h->unk0) {
        return fn_handleOf(o);
    }
    return fn_handleOf(c->unk28->unkC->Struct_80023F8C::unk4);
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
    Struct_800146B8* world = o->unk50->unk58;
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
    Struct_800146B8* world = o->unk50->unk58;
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
    Struct_800146B8* world = o->unk50->unk58;
    Struct_80009DAC* obj = o->unk2C->unk14;
    Struct_80009DAC* found = 0;
    unsigned int old5C;
    unsigned int old58;
    old58 = obj->unk58;
    old5C = obj->unk5C;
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

// Restarts p's clock at now; returns the seconds it had been (a third at most)
static inline float fn_restart(Struct_8002CE84* p, unsigned int now)
{
    float dt = 0.001f * (now - p->Struct_8002CE84_Base::unk4);
    p->Struct_8002CE84_Base::unk4 = now;
    dt = dt > 0.33333f ? 0.33333f : dt;
    return dt;
}

// 0x8019CFE0
// Starts and stops updating a part
void fn_8019CFE0(Struct_8002CE84* p, bool on)
{
    if (on) {
        p->unk1C = 0;
        // (how long it had been isn't used)
        fn_restart(p, lbl_804E67C8->unk130);
    } else {
        p->unk1C = -1;
        unsigned int interval = p->unk1C;
        if (p->Struct_8002CE84_Base::unk0 == 0) {
            p->Struct_8002CE84_Base::unk0 = interval;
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
