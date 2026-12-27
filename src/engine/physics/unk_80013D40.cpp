// The file name is made up (the original's isn't known).
// The collision world: spatial indexes kept under keys, the objects added to them, queries (points,
// boxes, segments and sweeps) against what's in them, and moving objects through the world (sliding
// along what they hit), with the contacts and triggers that come of it (unk_80013D40.h). The names
// are made up.
// This file also emits weak copies the original's linker dropped (the plane's destructor, and the
// growable arrays' grow and destructor for ints and object pointers).
#include <cstdlib>
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/physics/unk_8000B398.h"
#include "engine/physics/unk_8000BE94.h"

// Counts the tests made (unk_80005780.cpp)
extern unsigned int lbl_804E671C;
// Slides vel along the planes with the given normals (unk_8001B384.cpp): false if it can't move
bool fn_8001B788(const Struct_80007C74* normals, int count, Struct_80007C74* vel);
// The transform taking a to b (unk_80093884.cpp)
void fn_80094AF4(Struct_80007BC8* out, const Struct_80007BC8* a, const Struct_80007BC8* b);

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

// The i'th index object o is in
static inline Struct_80008514* fn_index(const Struct_80009DAC* o, int i) {
    return o->unk68[i];
}

// The i'th trigger o is in
static inline Struct_8000BE94* fn_trigger(const Struct_80009DAC* o, int i) { return o->unk64[i]; }

// 0x80013D40
Struct_800146B8::Struct_800146B8() : unkE8(0x20), unkFC(sizeof(Struct_8000A0B4), 0x20) {
    unk110 = false;
    unk114 = 1;
    unk118 = 1;
    unk11C = 1;
    unk44 = 0;
}

// 0x80013EA0
Struct_800146B8::~Struct_800146B8() {}

// 0x80014060
bool Struct_800146B8::fn_80014060() {
    if (unk110) {
        unk110 = false;
        return true;
    }
    return false;
}

// 0x80014084
bool Struct_800146B8::fn_80014084() {
    if (unk110) {
        return false;
    }
    unk110 = true;
    return true;
}

// 0x800140A8
bool Struct_800146B8::fn_800140A8(unsigned int key, const Struct_80007C74& min,
                                  const Struct_80007C74& max) {
    if (unk110) {
        return false;
    }
    if (key == 0) {
        return false;
    }
    if (unkE8.fn_8001B14C(key) != 0) {
        return false;
    }
    Struct_80008514* index = new Struct_80008514(key, min, max);
    unkF4.fn_append(index);
    unkE8.fn_8001B238(key, index);
    return true;
}

// 0x80014184
bool Struct_800146B8::fn_80014184(unsigned int key) {
    if (unk110) {
        return false;
    }
    Struct_80008514** p = unkE8.fn_8001B14C(key);
    if (p != 0) {
        Struct_80008514* index = *p;
        unkE8.fn_8001B1A8(key);
        index->Struct_80008A8C::unk0->unk4 = index->Struct_80008A8C::unk4;
        index->Struct_80008A8C::unk4->unk0 = index->Struct_80008A8C::unk0;
        delete index;
        return true;
    }
    return false;
}

// 0x80014234
bool Struct_800146B8::fn_80014234(Struct_80009DAC* o, unsigned int key, bool direct) {
    if (unk110) {
        return false;
    }
    if (o->unk4C != 0) {
        return false;
    }
    if (direct) {
        fn_80014990();
        if (fn_800149DC(key) == 0) {
            return false;
        }
    } else {
        fn_8001F248(key, &o->unk30, &o->unk3C);
    }
    o->unk90 = unk48.unk4;
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        o->unk68[i] = unk48.unk0[i];
        unk48.unk0[i]->fn_80008644(o);
    }
    if (o->unk48 == 4) {
        fn_8001A8B0((Struct_8000BE94*)o);
    }
    fn_8001A9EC(o);
    o->unk4C = this;
    o->fn_8000A2B8();
    if (!direct) {
        fn_8001F720(o, true);
    }
    return true;
}

// 0x80014390
bool Struct_800146B8::fn_80014390(Struct_80009DAC* o, const Struct_80007C74* pad, unsigned int key) {
    if (unk110) {
        return false;
    }
    if (o->unk4C != 0) {
        return false;
    }
    if (o->unk48 != 1 && o->unk48 != 0) {
        return fn_80014234(o, key, false);
    }
    Struct_80007C74 p = o->unk30;
    if (!fn_80015C08(&p, &o->unk3C, pad, o->unk58, key, o)) {
        return false;
    }
    o->fn_80009ECC(&p);
    o->unk90 = unk48.unk4;
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        o->unk68[i] = unk48.unk0[i];
        unk48.unk0[i]->fn_80008644(o);
    }
    fn_8001A9EC(o);
    o->unk4C = this;
    o->fn_8000A2B8();
    fn_8001F720(o, false);
    return true;
}

// Forgets what an object stands on (this name is made up too: the function was inlined everywhere,
// so the original has no copy of its own)
void Struct_800146B8::fn_clearGround() {
    unk120 = 0;
    unk124 = -1;
    unk128.x = 0.0f;
    unk128.y = 1.0f;
    unk128.z = 0.0f;
}

// 0x800145E8
bool Struct_800146B8::fn_800145E8(Struct_80009DAC* o) {
    if (unk110) {
        return false;
    }
    if (o->unk4C != this) {
        return false;
    }
    o->fn_8000A2D8();
    for (int i = 0; i < o->unk90; i++) {
        o->unk68[i]->fn_800086C0(o);
    }
    fn_800147D0(o);
    o->unk4C = 0;
    return true;
}

// 0x800146B8
void Struct_800146B8::fn_800146B8(Struct_80009DAC* o) {
    if (o->unk50 != unk118) {
        switch (o->unk48) {
        case 5:
            unk58.fn_80009A94(o);
            break;
        case 4:
            unk78.fn_80009A94(o);
            break;
        default:
            unk68.fn_80009A94(o);
            break;
        }
        o->unk50 = unk118;
    }
}

// 0x800147D0
void Struct_800146B8::fn_800147D0(Struct_80009DAC* o) {
    switch (o->unk48) {
    case 5:
        unk58.fn_remove(o);
        break;
    case 4:
        unk78.fn_remove(o);
        break;
    default:
        unk68.fn_remove(o);
        break;
    }
}

// 0x80014990
void Struct_800146B8::fn_80014990() {
    unk48.fn_resize(0);
}

// 0x800149DC
Struct_80008514* Struct_800146B8::fn_800149DC(unsigned int key) {
    Struct_80008514** p = unkE8.fn_8001B14C(key);
    if (p != 0) {
        unk48.fn_80009A94(*p);
        return *p;
    }
    return 0;
}

// 0x80014A6C
bool Struct_800146B8::fn_80014A6C(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  Struct_80009A94<Struct_80009DAC*>* out, int mask,
                                  unsigned int key, bool b9, bool b8) {
    if (key != 0) {
        fn_8001F248(key, center, extent);
    }
    Struct_80009BF8 f;
    f.unk4 = mask;
    f.unk0 = ++unk114;
    f.unk9 = b9;
    f.unk8 = b8;
    bool found = false;
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        Struct_80008514* index = unk48.unk0[i];
        if (index != 0 && index->fn_80008780(center, extent, &f, out)) {
            found = true;
        }
    }
    return found;
}

// 0x80014B50
bool Struct_800146B8::fn_80014B50(float radius, const Struct_80007C74* p, int mask,
                                  unsigned int key) {
    unk88.fn_resize(0);
    Struct_80007C74 extent;
    extent.x = extent.y = extent.z = radius;
    if (fn_80014A6C(p, &extent, &unk88, mask, key, false, false)) {
        return fn_80015610(radius, p, &unk88);
    }
    return false;
}

// 0x80014C88
bool Struct_800146B8::fn_80014C88(float radius, const Struct_80007C74* p, int mask,
                                  unsigned int key, Struct_80009DAC** hit) {
    unk88.fn_resize(0);
    Struct_80007C74 extent;
    extent.x = extent.y = extent.z = radius;
    if (fn_80014A6C(p, &extent, &unk88, mask, key, false, false)) {
        return fn_800156C0(radius, p, &unk88, hit);
    }
    return false;
}

// 0x80014DC8
bool Struct_800146B8::fn_80014DC8(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  int mask, unsigned int key) {
    unk88.fn_resize(0);
    if (fn_80014A6C(center, extent, &unk88, mask, key, false, false)) {
        return fn_8001576C(center, extent, &unk88);
    }
    return false;
}

// 0x80014EEC
bool Struct_800146B8::fn_80014EEC(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  int mask, unsigned int key, Struct_80009DAC** hit) {
    unk88.fn_resize(0);
    if (fn_80014A6C(center, extent, &unk88, mask, key, false, false)) {
        return fn_800157FC(center, extent, &unk88, hit);
    }
    return false;
}

// The center and half extents of the box from min to max
static inline void fn_boxFromCorners(const Struct_80007C74& min, const Struct_80007C74& max,
                                     Struct_80007C74* center, Struct_80007C74* extent) {
    extent->x = max.x - min.x;
    extent->y = max.y - min.y;
    extent->z = max.z - min.z;
    *extent *= 0.5f;
    center->x = min.x + extent->x;
    center->y = min.y + extent->y;
    center->z = min.z + extent->z;
}

// The objects passing mask touching the segment p0-p1, added to out (like fn_80014A6C)
inline bool Struct_800146B8::fn_segmentQuery(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                             Struct_80009A94<Struct_80009DAC*>* out, int mask,
                                             unsigned int key, bool b9, bool b8) {
    if (key != 0) {
        fn_8001F04C(key, p0, p1);
    }
    Struct_80009BF8 f;
    f.unk4 = mask;
    f.unk0 = ++unk114;
    f.unk9 = b9;
    f.unk8 = b8;
    bool found = false;
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        Struct_80008514* index = unk48.unk0[i];
        if (index != 0 && index->fn_800087A4(p0, p1, &f, out)) {
            found = true;
        }
    }
    return found;
}

// 0x80015018
bool Struct_800146B8::fn_80015018(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, int mask, unsigned int key) {
    unk88.fn_resize(0);
    if (fn_segmentQuery(p0, p1, &unk88, mask, key, false, false)) {
        return fn_800158A0(p0, p1, hit, &unk88);
    }
    return false;
}

// 0x80015144
bool Struct_800146B8::fn_80015144(float radius, const Struct_80007C74* p0,
                                  const Struct_80007C74* p1, Struct_8000A870* hit, int mask,
                                  unsigned int key) {
    Struct_80007C74 min;
    Struct_80007C74 max;
    Struct_80007C74 center;
    Struct_80007C74 extent;
    Struct_80007C74 r;
    r.x = r.y = r.z = radius;
    for (int i = 0; i < 3; i++) {
        if ((*p0)[i] < (*p1)[i]) {
            min[i] = (*p0)[i] - r[i];
            max[i] = (*p1)[i] + r[i];
        } else {
            min[i] = (*p1)[i] - r[i];
            max[i] = (*p0)[i] + r[i];
        }
    }
    fn_boxFromCorners(min, max, &center, &extent);
    unk88.fn_resize(0);
    if (fn_80014A6C(&center, &extent, &unk88, mask, key, false, false)) {
        return fn_800159A8(radius, p0, p1, hit, &unk88);
    }
    return false;
}

// 0x800153B4
bool Struct_800146B8::fn_800153B4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit, int mask,
                                  unsigned int key) {
    Struct_80007C74 min;
    Struct_80007C74 max;
    for (int i = 0; i < 3; i++) {
        if ((*p0)[i] < (*p1)[i]) {
            min[i] = (*p0)[i] - (*extent)[i];
            max[i] = (*p1)[i] + (*extent)[i];
        } else {
            min[i] = (*p1)[i] - (*extent)[i];
            max[i] = (*p0)[i] + (*extent)[i];
        }
    }
    Struct_80007C74 center;
    Struct_80007C74 e;
    fn_boxFromCorners(min, max, &center, &e);
    unk88.fn_resize(0);
    if (fn_80014A6C(&center, &e, &unk88, mask, key, false, false)) {
        return fn_80015AE0(p0, p1, extent, hit, &unk88);
    }
    return false;
}

// 0x80015610
bool Struct_800146B8::fn_80015610(float radius, const Struct_80007C74* p,
                                  Struct_80009A94<Struct_80009DAC*>* in) {
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_80009DAC* o = in->unk0[i];
        if (o != 0 && o->fn_8000A5A4((float*)p, 0, radius)) {
            return true;
        }
    }
    return false;
}

// 0x800156C0
bool Struct_800146B8::fn_800156C0(float radius, const Struct_80007C74* p,
                                  Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC** hit) {
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_80009DAC* o = in->unk0[i];
        if (o != 0 && o->fn_8000A5A4((float*)p, 0, radius)) {
            if (hit != 0) {
                *hit = o;
            }
            return true;
        }
    }
    return false;
}

// 0x8001576C
bool Struct_800146B8::fn_8001576C(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  Struct_80009A94<Struct_80009DAC*>* in) {
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_80009DAC* o = in->unk0[i];
        if (o != 0 && o->fn_8000A5AC(center, extent, 0)) {
            return true;
        }
    }
    return false;
}

// 0x800157FC
bool Struct_800146B8::fn_800157FC(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC** hit) {
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_80009DAC* o = in->unk0[i];
        if (o != 0 && o->fn_8000A5AC(center, extent, 0)) {
            if (hit != 0) {
                *hit = o;
            }
            return true;
        }
    }
    return false;
}

// 0x800158A0
bool Struct_800146B8::fn_800158A0(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, Struct_80009A94<Struct_80009DAC*>* in) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5BC(p0, p1, &h) && h.unk18 < best) {
            *hit = h;
            best = h.unk18;
        }
    }
    return best != 3.4028235e38f;
}

// 0x800159A8
bool Struct_800146B8::fn_800159A8(float radius, const Struct_80007C74* p0,
                                  const Struct_80007C74* p1, Struct_8000A870* hit,
                                  Struct_80009A94<Struct_80009DAC*>* in) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5C4(p0, p1, &h, radius) && h.unk18 < best &&
            fn_8001AB74(&h)) {
            *hit = h;
            best = h.unk18;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80015AE0
bool Struct_800146B8::fn_80015AE0(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit,
                                  Struct_80009A94<Struct_80009DAC*>* in) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5CC(p0, p1, extent, &h) && h.unk18 < best && fn_8001AB74(&h)) {
            *hit = h;
            best = h.unk18;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80015C08
bool Struct_800146B8::fn_80015C08(Struct_80007C74* p, const Struct_80007C74* extent,
                                  const Struct_80007C74* pad, int mask, unsigned int key,
                                  Struct_80009DAC* o) {
    if (unk110) {
        return false;
    }
    Struct_80007C74 e = *extent + *pad;
    fn_8001F248(key, p, &e);
    unkA8.fn_resize(0);
    if (fn_80014A6C(p, &e, &unkA8, mask, key, false, false)) {
        if (o != 0) {
            // Take o and the objects in its six-slot list out of the found ones
            for (unsigned int i = 0; i < unkA8.unk4;) {
                if (o->fn_isPart(unkA8[i])) {
                    unkA8.fn_removeAt(i);
                } else {
                    i++;
                }
            }
        }
        if (!fn_80015EA8(p, extent, pad, &unkA8)) {
            return false;
        }
    }
    return true;
}

// 0x80015EA8
bool Struct_800146B8::fn_80015EA8(Struct_80007C74* p, const Struct_80007C74* extent,
                                  const Struct_80007C74* pad,
                                  Struct_80009A94<Struct_80009DAC*>* in) {
    Struct_80007C74 dist;
    dist.x = dist.y = dist.z = 0.0f;
    Struct_80007C74 e = *extent + Struct_80007C74(0.02f, 0.02f, 0.02f);
    Struct_80007C74 start = *p;
    Struct_80007C74 step = *pad * 0.028571429f;
    for (int tries = 0; tries < 35; tries++) {
        bool blocked = false;
        for (unsigned int i = 0; i < in->unk4; i++) {
            if (in->unk0[i]->fn_8000A5AC(p, &e, 0)) {
                blocked = true;
                break;
            }
        }
        if (!blocked) {
            // Free: it's good if nothing solid is in the way back to where it started
            bool hidden = false;
            for (unsigned int i = 0; !hidden && i < in->unk4; i++) {
                Struct_80009DAC* o = in->unk0[i];
                switch (o->unk48) {
                case 2:
                case 3:
                case 5:
                    hidden = o->fn_8000A59C(&start, p, 0);
                    break;
                }
            }
            if (!hidden) {
                return true;
            }
        }
        Struct_80007C74 dir(fn_randRange(-1.0f, 1.0f), fn_randRange(0.0f, 1.0f),
                            fn_randRange(-1.0f, 1.0f));
        float len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        if (len == 0.0f) {
            dir.x = dir.y = dir.z = 0.0f;
        } else {
            float inv = 1.0f / len;
            dir.x *= inv;
            dir.y *= inv;
            dir.z *= inv;
        }
        dist += step;
        *p = start + Struct_80007C74(dir.x * dist.x, dir.y * dist.y, dir.z * dist.z);
    }
    return false;
}

// 0x80016304
bool Struct_800146B8::fn_80016304() {
    if (!unk110) {
        return false;
    }
    unk11C++;
    unkFC.fn_80095F34();
    lbl_804E671C = 0;
    unsigned int i;
    for (i = 0; i < unk58.unk4; i++) {
        fn_800194E4((Struct_8000B398*)unk58.unk0[i]);
    }
    for (i = 0; i < unk68.unk4; i++) {
        fn_80019118(unk68.unk0[i]);
    }
    for (i = 0; i < unk78.unk4; i++) {
        fn_80019868((Struct_8000BE94*)unk78.unk0[i]);
    }
    unk118++;
    unk68.fn_resize(0);
    unk58.fn_resize(0);
    unk78.fn_resize(0);
    return true;
}

// 0x80016474
bool Struct_800146B8::fn_80016474(Struct_80009DAC* o, int mode) {
    bool hit = true;
    Struct_80007C74 p = o->unk24;
    unk134.x = unk134.y = unk134.z = 0.0f;
    switch (mode) {
    case 0:
        o->fn_8000A2BC(&p);
        hit = false;
        break;
    case 1:
        switch (o->unk48) {
        case 1:
            hit = fn_800166D0(&unkA8, &o->unk30, &p, &o->unk3C);
            break;
        case 0:
            hit = fn_80018540(&unkA8, &o->unk30, &p, o->unk3C.x);
            break;
        }
        o->fn_8000A2BC(&p);
        break;
    case 2:
        switch (o->unk48) {
        case 1:
            hit = fn_800169D8(&unkA8, &o->unk30, &p, &o->unk3C);
            break;
        case 0:
            hit = fn_80018858(&unkA8, &o->unk30, &p, o->unk3C.x);
            break;
        }
        o->fn_8000A2BC(&p);
        break;
    case 3:
        switch (o->unk48) {
        case 1:
            hit = fn_80016F9C(&unkA8, &o->unk30, &p, &o->unk3C);
            break;
        case 0:
            hit = fn_80017DA0(&unkA8, &o->unk30, &p, o->unk3C.x);
            break;
        }
        o->fn_8000A2BC(&p);
        break;
    case 4:
        hit = fn_8001772C(&unkA8, &o->unk30, &p, &o->unk3C);
        o->fn_8000A2BC(&p);
        break;
    }
    if (hit) {
        o->unk9C |= 2;
    }
    o->unk18 = unk134;
    return hit;
}

// What's left of a move to end, from pos on a surface with normal n, mirrored off it
static inline Struct_80007C74 fn_bounce(const Struct_80007C74& end, const Struct_80007C74& n,
                                        const Struct_80007C74& pos) {
    Struct_8000DCDC plane(n, pos);
    float k = -2.0f * plane.fn_distance(end);
    Struct_80007C74 r;
    r.x = end.x + n.x * k - pos.x;
    r.y = end.y + n.y * k - pos.y;
    r.z = end.z + n.z * k - pos.z;
    return r;
}

// The point f of the way from a to b, in out
static inline void fn_lerp(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b,
                           float f) {
    out.x = a.x + f * (b.x - a.x);
    out.y = a.y + f * (b.y - a.y);
    out.z = a.z + f * (b.z - a.z);
}

// Makes v a direction (zero if it has none); returns the length it had
static inline float fn_directionInPlace(Struct_80007C74& v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
        return len;
    }
    v *= 1.0f / len;
    return len;
}

// The same for a sphere's slide
static inline float fn_directionSphereSlide(Struct_80007C74& v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
        return len;
    }
    float inv = 1.0f / len;
    float x = v.x * inv;
    v.x = x;
    v.y *= inv;
    v.z *= inv;
    return len;
}

// v scaled by s
static inline Struct_80007C74 fn_scaled(Struct_80007C74 v, float s) {
    v *= s;
    return v;
}

// Gives v's direction in dir (zero if it has none), for a sphere's move; returns v's length
static inline float fn_directionSphere(const Struct_80007C74& v, Struct_80007C74& dir) {
    float len = sqrtf(fn_dot(v, v));
    if (len == 0.0f) {
        dir.x = dir.y = dir.z = 0.0f;
        return len;
    }
    dir = fn_scaled(v, 1.0f / len);
    return len;
}

// The same for a box's move
static inline float fn_directionBox(Struct_80007C74 v, Struct_80007C74& dir) {
    dir = v;
    float len = sqrtf(fn_dot(v, v));
    if (len == 0.0f) {
        dir.x = dir.y = dir.z = 0.0f;
        return len;
    }
    v *= 1.0f / len;
    dir = v;
    return len;
}

// v's direction (zero if it has none) in dir; returns its length
static inline float fn_direction(const Struct_80007C74& v, Struct_80007C74& dir) {
    float x = v.x;
    float y = v.y;
    float z = v.z;
    float len = sqrtf(x * x + y * y + z * z);
    if (len == 0.0f) {
        x = y = z = 0.0f;
    } else {
        float inv = 1.0f / len;
        x *= inv;
        y *= inv;
        z *= inv;
    }
    dir.x = x;
    dir.y = y;
    dir.z = z;
    return len;
}

inline bool Struct_800146B8::fn_findBoxTime(Struct_80009A94<Struct_80009DAC*>* in,
                                            const Struct_80007C74* from, Struct_80007C74* to,
                                            const Struct_80007C74* extent, float* t) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5CC(from, to, extent, &h) && h.unk18 < best && fn_8001AB74(&h)) {
            *t = h.unk18;
            best = *t;
        }
    }
    return best != 3.4028235e38f;
}

// 0x800166D0
bool Struct_800146B8::fn_800166D0(Struct_80009A94<Struct_80009DAC*>* in,
                                  const Struct_80007C74* from, Struct_80007C74* to,
                                  const Struct_80007C74* extent) {
    Struct_80007C74 d(to->x - from->x, to->y - from->y, to->z - from->z);
    unk134 = d;
    float len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    Struct_80007C74 dir = d;
    if (len == 0.0f) {
        dir.x = dir.y = dir.z = 0.0f;
    } else {
        dir *= 1.0f / len;
    }
    float t;
    float reach = len + 0.01f;
    Struct_80007C74 end;
    end.x = from->x + dir.x * reach;
    end.y = from->y + dir.y * reach;
    end.z = from->z + dir.z * reach;
    if (fn_findBoxTime(in, from, &end, extent, &t)) {
        if (unk44 != 0 && t == 0.0f) {
            unk44->unk9C |= 0x10;
        }
        unk134.x = unk134.y = unk134.z = 0.0f;
        // Stop just short of what was hit
        float f = t - 0.01f / reach;
        if (f > 0.0f) {
            to->x = from->x + f * (end.x - from->x);
            to->y = from->y + f * (end.y - from->y);
            to->z = from->z + f * (end.z - from->z);
        } else {
            *to = *from;
        }
        return true;
    }
    return false;
}

inline bool Struct_800146B8::fn_findBoxNormal(Struct_80009A94<Struct_80009DAC*>* in,
                                              const Struct_80007C74* from, Struct_80007C74* to,
                                              const Struct_80007C74* extent, float* t,
                                              Struct_80007C74* n) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5CC(from, to, extent, &h) && h.unk18 < best && fn_8001AB74(&h)) {
            *t = h.unk18;
            *n = h.unk0;
            best = *t;
        }
    }
    return best != 3.4028235e38f;
}

inline bool Struct_800146B8::fn_findSphereNormal(Struct_80009A94<Struct_80009DAC*>* in,
                                                 const Struct_80007C74* from, Struct_80007C74* to,
                                                 float radius, float* t, Struct_80007C74* n) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5C4(from, to, &h, radius) && h.unk18 < best && fn_8001AB74(&h)) {
            *t = h.unk18;
            *n = h.unk0;
            best = *t;
        }
    }
    return best != 3.4028235e38f;
}

// 0x800169D8
bool Struct_800146B8::fn_800169D8(Struct_80009A94<Struct_80009DAC*>* in,
                                  const Struct_80007C74* from, Struct_80007C74* to,
                                  const Struct_80007C74* extent) {
    Struct_80007C74 d(to->x - from->x, to->y - from->y, to->z - from->z);
    unk134 = d;
    float len = fn_directionInPlace(d);
    Struct_80007C74 dir = d;
    int bounces;
    Struct_80007C74 end;
    Struct_80007C74 pos = *from;
    for (bounces = 0; bounces < 4; bounces++) {
        if (len < 0.0002f) {
            break;
        }
        float reach = len + 0.01f;
        end.x = pos.x + dir.x * reach;
        end.y = pos.y + dir.y * reach;
        end.z = pos.z + dir.z * reach;
        float t;
        Struct_80007C74 n;
        if (fn_findBoxNormal(in, &pos, &end, extent, &t, &n)) {
            if (unk44 != 0 && t == 0.0f) {
                unk44->unk9C |= 0x10;
            }
            float f = t - 0.01f / reach;
            if (f > 0.0f) {
                fn_lerp(pos, pos, end, f);
            }
        } else {
            pos.x += dir.x * len;
            pos.y += dir.y * len;
            pos.z += dir.z * len;
            *to = pos;
            return bounces != 0;
        }
        // Bounce what's left off the surface hit
        Struct_80007C74 r = fn_bounce(end, n, pos);
        unk134 = r;
        len = fn_direction(r, dir);
    }
    *to = pos;
    return bounces != 0;
}

// 0x80016F9C
bool Struct_800146B8::fn_80016F9C(Struct_80009A94<Struct_80009DAC*>* in,
                                  const Struct_80007C74* from, Struct_80007C74* to,
                                  const Struct_80007C74* extent) {
    // The surfaces hit so far (four slides fill four; there's room for a fifth)
    Struct_80007C74 normals[5];
    int slides;
    int count = 0;
    float dy = to->y - from->y;
    Struct_80007C74 d(to->x - from->x, dy, to->z - from->z);
    unk134 = d;
    Struct_80007C74 dir;
    float len = fn_directionBox(d, dir);
    Struct_80007C74 vel;
    Struct_80007C74 end;
    Struct_80007C74 pos = *from;
    for (slides = 0; slides < 4; slides++) {
        if (len < 0.0002f) {
            break;
        }
        float reach = len + 0.01f;
        end.x = pos.x + dir.x * reach;
        end.y = pos.y + dir.y * reach;
        end.z = pos.z + dir.z * reach;
        float t;
        Struct_80007C74 n;
        if (fn_findBoxNormal(in, &pos, &end, extent, &t, &n)) {
            if (unk44 != 0 && t == 0.0f) {
                unk44->unk9C |= 0x10;
            }
            float f = t - 0.01f / reach;
            if (f > 0.0f) {
                fn_lerp(pos, pos, end, f);
            }
            len -= len * t;
        } else {
            pos.x += dir.x * len;
            pos.y += dir.y * len;
            pos.z += dir.z * len;
            *to = pos;
            return slides != 0;
        }
        // Slide what's left along every surface hit so far
        vel = dir * len;
        int i;
        for (i = 0; i < count; i++) {
            if (fn_dot(n, normals[i]) > 0.99f) {
                // The same surface again: push off it a little
                vel += n * 0.1f;
                break;
            }
        }
        if (i < count) {
            dir.x = vel.x;
            dir.y = vel.y;
            dir.z = vel.z;
            fn_directionInPlace(dir);
        } else {
            normals[count++] = n;
            if (!fn_8001B788(normals, count, &vel)) {
                *to = *from;
                return true;
            }
            dir.x = vel.x;
            dir.y = vel.y;
            dir.z = vel.z;
            unk134 = dir;
            len = fn_directionInPlace(dir);
        }
    }
    *to = pos;
    return slides != 0;
}

// Whether the box at p is in any of the objects in in
static inline bool fn_anyHit(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* p,
                             const Struct_80007C74* extent) {
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_80009DAC* o = in->unk0[i];
        if (o != 0 && o->fn_8000A5AC(p, extent, 0)) {
            return true;
        }
    }
    return false;
}

inline bool Struct_800146B8::fn_findGround(Struct_80009A94<Struct_80009DAC*>* in,
                                           Struct_80007C74* top, Struct_80007C74* p,
                                           const Struct_80007C74* e, float* t, Struct_80007C74* n,
                                           int* tri, Struct_80009DAC** ground) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5CC(top, p, e, &h) && h.unk18 < best && fn_8001AB74(&h)) {
            *t = h.unk18;
            *n = h.unk0;
            best = *t;
            *tri = h.unk1C;
            *ground = h.unk24;
        }
    }
    return best != 3.4028235e38f;
}

// 0x8001772C
bool Struct_800146B8::fn_8001772C(Struct_80009A94<Struct_80009DAC*>* in,
                                  const Struct_80007C74* from, Struct_80007C74* to,
                                  const Struct_80007C74* extent) {
    Struct_80007C74 start = *from;
    Struct_80007C74 want = *to;
    if (unk44 != 0) {
        unk44->unk9C &= ~8;
    }
    if (!fn_80016F9C(in, from, to, extent)) {
        return false;
    }
    // Blocked: if it was going sideways, try again with the box's bottom raised a step
    Struct_80007C74 d = want - start;
    float side = 0.0f;
    for (int i = 0; i < 3; i++) {
        if (i != 1) {
            side += d[i] * d[i];
        }
    }
    if (side < 0.0001f) {
        return true;
    }
    Struct_80007C74 min = *from - *extent;
    min.y += 0.32f;
    Struct_80007C74 max = *from + *extent;
    Struct_80007C74 c;
    Struct_80007C74 e;
    fn_boxFromCorners(min, max, &c, &e);
    Struct_80007C74 up = c - *from;
    Struct_80007C74 target = want + up;
    if (fn_80016F9C(in, &c, &target, &e)) {
        return true;
    }
    // Got past: drop back down onto what's there
    Struct_80007C74 top = target;
    Struct_80007C74 p = target;
    p.y -= 0.32f + 0.01f;
    float t;
    Struct_80007C74 n;
    int tri;
    Struct_80009DAC* ground;
    if (fn_findGround(in, &top, &p, &e, &t, &n, &tri, &ground)) {
        float f = t - 0.030303031f;
        if (f > 0.0f) {
            p.x = top.x + f * (p.x - top.x);
            p.y = top.y + f * (p.y - top.y);
            p.z = top.z + f * (p.z - top.z);
        } else {
            p = top;
        }
        if (n.y < 0.5f) {
            // A steep surface: only a step if it's low and the way is mostly up
            Struct_80007C74 v = (p + up) - *to;
            float l = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
            Struct_80007C74 vdir;
            if (l == 0.0f) {
                vdir.x = vdir.y = vdir.z = 0.0f;
            } else {
                float inv = 1.0f / l;
                vdir.x = v.x * inv;
                vdir.y = v.y * inv;
                vdir.z = v.z * inv;
            }
            if (vdir.y > 0.865f) {
                Struct_8000DBA0 poly;
                if (tri != -1 && ground->fn_8000A5D4(tri, &poly)) {
                    float high = -3.4028235e38f;
                    float low = 3.4028235e38f;
                    for (int i = 0; i < poly.unk10; i++) {
                        float y = poly.unkC[i].y;
                        if (y > high) {
                            high = y;
                        }
                        if (y < low) {
                            low = y;
                        }
                    }
                    if (high - low > 0.32f) {
                        return true;
                    }
                }
                if (unk44 != 0) {
                    unk44->unk9C |= 8;
                }
            }
        }
        unk120 = ground;
        unk124 = tri;
        unk128 = n;
    } else {
        p = target;
        p.y -= 0.32f;
    }
    p += up;
    if (fn_anyHit(in, &p, extent)) {
        return true;
    }
    *to = p;
    return true;
}

// 0x80017DA0
bool Struct_800146B8::fn_80017DA0(Struct_80009A94<Struct_80009DAC*>* in,
                                  const Struct_80007C74* from, Struct_80007C74* to,
                                  float radius) {
    // The surfaces hit so far (four slides fill four; there's room for a fifth)
    Struct_80007C74 normals[5];
    int slides;
    int count = 0;
    Struct_80007C74 d(to->x - from->x, to->y - from->y, to->z - from->z);
    unk134 = d;
    Struct_80007C74 dir;
    float len = fn_directionSphere(d, dir);
    Struct_80007C74 vel;
    Struct_80007C74 end;
    Struct_80007C74 pos = *from;
    for (slides = 0; slides < 4; slides++) {
        if (len < 0.0002f) {
            break;
        }
        float reach = len + 0.01f;
        end.x = pos.x + dir.x * reach;
        end.y = pos.y + dir.y * reach;
        end.z = pos.z + dir.z * reach;
        float t;
        Struct_80007C74 n;
        if (fn_findSphereNormal(in, &pos, &end, radius, &t, &n)) {
            if (unk44 != 0 && t == 0.0f) {
                unk44->unk9C |= 0x10;
            }
            float f = t - 0.01f / reach;
            if (f > 0.0f) {
                fn_lerp(pos, pos, end, f);
            }
            len -= len * t;
        } else {
            pos.x += dir.x * len;
            pos.y += dir.y * len;
            pos.z += dir.z * len;
            *to = pos;
            return slides != 0;
        }
        // Slide what's left along every surface hit so far
        vel = dir * len;
        int i;
        for (i = 0; i < count; i++) {
            if (fn_dot(n, normals[i]) > 0.99f) {
                // The same surface again: push off it a little
                vel += n * 0.1f;
                break;
            }
        }
        if (i < count) {
            dir = vel;
            fn_directionSphereSlide(dir);
        } else {
            normals[count++] = n;
            if (!fn_8001B788(normals, count, &vel)) {
                *to = *from;
                return true;
            }
            dir = vel;
            unk134 = dir;
            len = fn_directionSphereSlide(dir);
        }
    }
    *to = pos;
    return slides != 0;
}

inline bool Struct_800146B8::fn_findSphereTime(Struct_80009A94<Struct_80009DAC*>* in,
                                               const Struct_80007C74* from, Struct_80007C74* to,
                                               float radius, float* t) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5C4(from, to, &h, radius) && h.unk18 < best && fn_8001AB74(&h)) {
            *t = h.unk18;
            best = *t;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80018540
bool Struct_800146B8::fn_80018540(Struct_80009A94<Struct_80009DAC*>* in,
                                  const Struct_80007C74* from, Struct_80007C74* to,
                                  float radius) {
    Struct_80007C74 d(to->x - from->x, to->y - from->y, to->z - from->z);
    unk134 = d;
    Struct_80007C74 dir;
    float len = fn_directionSphere(d, dir);
    float t;
    float reach = len + 0.01f;
    Struct_80007C74 end;
    end.x = from->x + dir.x * reach;
    end.y = from->y + dir.y * reach;
    end.z = from->z + dir.z * reach;
    if (fn_findSphereTime(in, from, &end, radius, &t)) {
        if (unk44 != 0 && t == 0.0f) {
            unk44->unk9C |= 0x10;
        }
        unk134.x = unk134.y = unk134.z = 0.0f;
        // Stop just short of what was hit
        float f = t - 0.01f / reach;
        if (f > 0.0f) {
            to->x = from->x + f * (end.x - from->x);
            to->y = from->y + f * (end.y - from->y);
            to->z = from->z + f * (end.z - from->z);
        } else {
            *to = *from;
        }
        return true;
    }
    return false;
}

// 0x80018858
bool Struct_800146B8::fn_80018858(Struct_80009A94<Struct_80009DAC*>* in,
                                  const Struct_80007C74* from, Struct_80007C74* to,
                                  float radius) {
    float dy = to->y - from->y;
    Struct_80007C74 d(to->x - from->x, dy, to->z - from->z);
    unk134 = d;
    Struct_80007C74 dir = d;
    float len = fn_directionInPlace(dir);
    int bounces;
    Struct_80007C74 end;
    Struct_80007C74 pos = *from;
    for (bounces = 0; bounces < 4; bounces++) {
        if (len < 0.0002f) {
            break;
        }
        float reach = len + 0.01f;
        end.x = pos.x + dir.x * reach;
        end.y = pos.y + dir.y * reach;
        end.z = pos.z + dir.z * reach;
        float t;
        Struct_80007C74 n;
        if (fn_findSphereNormal(in, &pos, &end, radius, &t, &n)) {
            if (unk44 != 0 && t == 0.0f) {
                unk44->unk9C |= 0x10;
            }
            float f = t - 0.01f / reach;
            if (f > 0.0f) {
                fn_lerp(pos, pos, end, f);
            }
        } else {
            pos.x += dir.x * len;
            pos.y += dir.y * len;
            pos.z += dir.z * len;
            *to = pos;
            return bounces != 0;
        }
        // Bounce what's left off the surface hit
        Struct_80007C74 r = fn_bounce(end, n, pos);
        unk134 = r;
        len = fn_direction(r, dir);
    }
    *to = pos;
    return bounces != 0;
}

inline bool Struct_800146B8::fn_findBox(Struct_80009A94<Struct_80009DAC*>* in,
                                        const Struct_80007C74* from, const Struct_80007C74* to,
                                        const Struct_80007C74* extent, Struct_8000A870* hit) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5CC(from, to, extent, &h) && h.unk18 < best && fn_8001AB74(&h)) {
            *hit = h;
            best = h.unk18;
        }
    }
    return best != 3.4028235e38f;
}

inline bool Struct_800146B8::fn_findSphere(Struct_80009A94<Struct_80009DAC*>* in,
                                           Struct_80007C74* from, Struct_80007C74* to, float radius,
                                           Struct_8000A870* hit) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_8000A870 h;
        if (in->unk0[i]->fn_8000A5C4(from, to, &h, radius) && h.unk18 < best && fn_8001AB74(&h)) {
            *hit = h;
            best = h.unk18;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80018E2C
void Struct_800146B8::fn_80018E2C(Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC* o) {
    o->fn_8000A0E0(0, -1, 0);
    if (unk120 != 0) {
        o->fn_8000A0E0(unk120, unk124, &unk128);
        return;
    }
    // Nothing found on the way: look just below
    switch (o->unk48) {
    case 1: {
        Struct_80007C74 from = o->unk30;
        Struct_80007C74 to = from;
        to.y -= 0.05f;
        Struct_8000A870 hit;
        if (fn_findBox(in, &from, &to, o->fn_extent(), &hit)) {
            o->fn_8000A0E0(hit.unk24, hit.unk1C, &hit.unk0);
        }
        break;
    }
    case 0: {
        Struct_80007C74 from = o->unk30;
        Struct_80007C74 to = from;
        to.y -= 0.05f;
        Struct_8000A870 hit;
        if (fn_findSphere(in, &from, &to, o->unk3C.x, &hit)) {
            o->fn_8000A0E0(hit.unk24, hit.unk1C, &hit.unk0);
        }
        break;
    }
    }
}

// 0x80019118
bool Struct_800146B8::fn_80019118(Struct_80009DAC* o) {
    fn_clearGround();
    Struct_80007C74 center;
    Struct_80007C74 extent;
    o->fn_80009F64(&center, &extent);
    Struct_80007C74 old = o->unk30;
    extent.x += 0.01f;
    extent.y += 0.01f;
    extent.z += 0.01f;
    if (o->unk10 == 4) {
        center.y += 0.16f;
        extent.y += 0.16f;
    }
    fn_8001F248(o->unk68[0]->unk30, &center, &extent);
    unkA8.fn_resize(0);
    if (fn_80014A6C(&center, &extent, &unkA8, o->unk58, 0, false, true)) {
        unk44 = o;
        unk34.fn_resize(0);
        // Take o and the objects in its six-slot list out of the found ones
        for (unsigned int i = 0; i < unkA8.unk4;) {
            if (o->fn_isPart(unkA8[i])) {
                unkA8.fn_removeAt(i);
            } else {
                i++;
            }
        }
        fn_80016474(o, o->unk10);
        fn_80018E2C(&unkA8, o);
        fn_8001ACE0();
        unk44 = 0;
        unk34.fn_resize(0);
        fn_8001A5CC(&unkA8, o);
    } else {
        // Nothing near: it goes straight there
        o->fn_8000A0E0(0, -1, 0);
        Struct_80007C74* to = &o->unk24;
        o->unk18 = *to - o->unk30;
        o->fn_8000A2BC(to);
    }
    fn_8001A6B0(o);
    fn_8001A4B0(&old, o);
    fn_8001F720(o, false);
    return true;
}

// 0x800194E4
bool Struct_800146B8::fn_800194E4(Struct_8000B398* o) {
    Struct_80007C74 center;
    Struct_80007C74 extent;
    o->fn_80009F64(&center, &extent);
    Struct_80007C74 old = o->unk30;
    fn_8001F248(o->unk68[0]->unk30, &center, &extent);
    // How it moved
    Struct_80007BC8 was;
    was.unkC = 0;
    Struct_80007BC8 m;
    m.unkC = 0;
    for (int i = 0; i < 3; i++) {
        was.unk0[i] = o->unkA0.unk0[i];
        was.unk10[i] = o->unkA0.unk10[i];
        was.unk20[i] = o->unkA0.unk20[i];
        was.unk30[i] = o->unkA0.unk30[i];
    }
    fn_80094AF4(&m, &was, &o->unk140);
    o->fn_8000B1CC(&o->unk140);
    fn_8001A4B0(&old, o);
    fn_8001F720(o, false);
    unkB8.fn_resize(0);
    unkC8.fn_resize(0);
    if (o->unk130) {
        // Push what's in the way, crushing what can't get out
        if (fn_80014A6C(&center, &extent, &unkB8, o->unk5C, 0, true, false)) {
            for (unsigned int i = 0; i < unkB8.unk4; i++) {
                Struct_80009DAC* c = unkB8.unk0[i];
                if (c != o && !o->fn_8000A16C(c) && !fn_80019A2C(c, &m, false)) {
                    unkC8.fn_80009A94(c);
                }
            }
        }
    }
    // Carry what rides on it
    Struct_80008A8C* l = o->unk70.unk0;
    while (l != &o->unk70) {
        Struct_80008A8C* next = l->unk0;
        if (!fn_80019A2C((Struct_80009DAC*)l, &m, true)) {
            unkC8.fn_80009A94((Struct_80009DAC*)l);
        }
        l = next;
    }
    for (unsigned int i = 0; i < unkC8.unk4; i++) {
        Struct_80009DAC* c = unkC8.unk0[i];
        if (c->unk14 != 0) {
            c->unk14(c, o, 0, 0);
        }
    }
    return false;
}

// 0x80019868
bool Struct_800146B8::fn_80019868(Struct_8000BE94* t) {
    Struct_80007C74 old = t->unk30;
    t->fn_8000A2BC(&t->unk24);
    fn_8001A4B0(&old, t);
    fn_8001F720(t, false);
    unk48.fn_resize(0);
    for (int i = 0; i < t->unk90; i++) {
        unk48.fn_80009A94(fn_index(t, i));
    }
    unkA8.fn_resize(0);
    fn_80014A6C(t->fn_center(), t->fn_extent(), &unkA8, t->unk5C, 0, true, false);
    fn_8001A744(&unkA8, t);
    fn_8001A820(t);
    return true;
}

// Sets plane to the one through point v with normal n
static inline void fn_plane(Struct_8000DCDC* plane, Struct_80007C74* n, const Struct_80007C74& v) {
    plane->unkC = n->x * v.x + n->y * v.y + n->z * v.z;
    plane->unk0 = *n;
}

// Moves a box (half extents ext) from start to end against the objects around it: whether it hits
// one, and when (t, 0-1)
static inline bool fn_firstHit(Struct_800146B8* self, const Struct_80007C74* start,
                               const Struct_80007C74* end, const Struct_80007C74* ext, float* t) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < self->unkA8.unk4; i++) {
        Struct_8000A870 h;
        if (self->unkA8.unk0[i]->fn_8000A5CC(start, end, ext, &h) && h.unk18 < best &&
            self->fn_8001AB74(&h)) {
            *t = h.unk18;
            best = *t;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80019A2C
bool Struct_800146B8::fn_80019A2C(Struct_80009DAC* o, const Struct_80007BC8* m, bool riding) {
    if (o->unk48 != 1) {
        return false;
    }
    Struct_80007C74 c = o->unk30;
    Struct_80007C74 e = o->unk3C;
    e *= 2.0f;
    fn_8001F248(o->unk68[0]->unk30, &c, &e);
    unkA8.fn_resize(0);
    fn_80014A6C(&c, &e, &unkA8, o->unk58, 0, false, false);
    float t;
    bool moved = false;
    bool inside = false;
    Struct_80007C74 pos = o->unk30;
    Struct_80007C74 ext = o->unk3C;
    if (m != 0) {
        if (!riding) {
            for (unsigned int i = 0; i < unkA8.unk4; i++) {
                if (unkA8.unk0[i]->fn_8000A5AC(&pos, &ext, 0)) {
                    inside = true;
                    break;
                }
            }
        }
        if (inside || riding) {
            moved = true;
            fn_place(&pos, m);
        }
    }
    for (int tries = 0; tries < 4; tries++) {
        // Find the way out of what it's in (the sum of the faces' normals) and how deep it is
        float depth = 0.0f;
        bool first = true;
        bool clear = true;
        Struct_80007C74 out;
        for (unsigned int i = 0; i < unkA8.unk4; i++) {
            unkD8.fn_resize(0);
            Struct_80009DAC* c = unkA8.unk0[i];
            if (!o->fn_isPart(c) && c->fn_8000A5AC(&pos, &ext, &unkD8)) {
                if (unkD8.unk4 == 0) {
                    return false;
                }
                clear = false;
                for (unsigned int j = 0; j < unkD8.unk4; j++) {
                    Struct_8000DBA0 poly;
                    if (c->fn_8000A5D4(unkD8.unk0[j], &poly)) {
                        Struct_8000DCDC plane;
                        fn_plane(&plane, &poly.unk0, poly.unkC[0]);
                        const Struct_80007C74& n = poly.unk0;
                        float d = plane.fn_distance(pos);
                        float r = ext.x * fabsf(n.x) + ext.y * fabsf(n.y) + ext.z * fabsf(n.z);
                        int side;
                        if (d - r > 0.0f) {
                            side = 1;
                        } else if (d + r < 0.0f) {
                            side = -1;
                        } else {
                            side = 0;
                        }
                        if (side == 0 && d > 0.0f) {
                            float pen = r - d;
                            if (first) {
                                out = n;
                                first = false;
                            } else {
                                out += n;
                                float len = sqrtf(out.x * out.x + out.y * out.y + out.z * out.z);
                                if (len == 0.0f) {
                                    out.x = out.y = out.z = 0.0f;
                                } else {
                                    float inv = 1.0f / len;
                                    out.x *= inv;
                                    out.y *= inv;
                                    out.z *= inv;
                                }
                            }
                            if (pen > depth) {
                                depth = pen;
                            }
                        }
                    }
                }
            }
        }
        if (clear) {
            if (moved) {
                fn_8001A288(&unkA8, o, &(pos - o->unk30));
                if (!riding) {
                    o->unk9C |= 1;
                }
            }
            return true;
        }
        // Back out along that way
        depth *= 2.0f;
        if (depth < 0.01f) {
            depth = 0.01f;
        }
        Struct_80007C74 start = pos + out * depth;
        if (fn_firstHit(this, &start, &pos, &ext, &t)) {
            float f = t - 0.01f;
            if (f <= 0.0f) {
                pos = start;
            } else {
                pos.x = start.x + f * (pos.x - start.x);
                pos.y = start.y + f * (pos.y - start.y);
                pos.z = start.z + f * (pos.z - start.z);
            }
            moved = true;
        }
    }
    return false;
}

// 0x8001A288
bool Struct_800146B8::fn_8001A288(Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC* o,
                                  const Struct_80007C74* d) {
    if (o->unk50 != unk118) {
        Struct_80007C74 old;
        old.x = o->unk30.x;
        old.y = o->unk30.y;
        old.z = o->unk30.z;
        o->fn_8000A2BC(&(o->unk30 + *d));
        fn_8001A4B0(&old, o);
        fn_8001A5CC(in, o);
        fn_8001A6B0(o);
        fn_clearGround();
        fn_80018E2C(in, o);
        fn_8001F720(o, false);
    } else {
        // It moves this frame too: keep where it's going the same way off
        Struct_80007C74 left = o->unk24 - *o->fn_center();
        Struct_80007C74 old;
        old.x = o->unk30.x;
        old.y = o->unk30.y;
        old.z = o->unk30.z;
        o->fn_8000A2BC(&(o->unk30 + *d));
        fn_8001A4B0(&old, o);
        o->fn_80009F0C(&(o->unk30 + left));
    }
    return true;
}

// 0x8001A4B0
bool Struct_800146B8::fn_8001A4B0(const Struct_80007C74* old, Struct_80009DAC* o) {
    unsigned int keys[2];
    int count;
    if (fn_8001F3D0(o->unk68[0]->unk30, old, &o->unk30, &o->unk3C, keys, &count)) {
        int i;
        for (i = 0; i < o->unk90; i++) {
            o->unk68[i]->fn_800086C0(o);
        }
        o->unk90 = 0;
        for (i = 0; i < count; i++) {
            Struct_80008514** p = unkE8.fn_8001B14C(keys[i]);
            if (p != 0) {
                (*p)->fn_80008644(o);
                o->unk68[o->unk90++] = *p;
            } else {
                return false;
            }
        }
        return true;
    }
    return false;
}

// 0x8001A5CC
void Struct_800146B8::fn_8001A5CC(Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC* o) {
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_80009DAC* c = in->unk0[i];
        if (c->unk48 == 4) {
            Struct_8000BE94* t = (Struct_8000BE94*)c;
            if (t->unkA4.fn_find(o) == -1 && t->fn_8000C158(o)) {
                t->fn_8000C20C(o);
                o->fn_8000A458(t);
            }
        }
    }
}

// 0x8001A6B0
void Struct_800146B8::fn_8001A6B0(Struct_80009DAC* o) {
    for (int i = 0; i < o->unk8C; i++) {
        Struct_8000BE94* t = fn_trigger(o, i);
        if (!t->fn_8000C158(o)) {
            t->fn_8000C29C(o);
            o->fn_8000A500(t);
        }
    }
}

// 0x8001A744
void Struct_800146B8::fn_8001A744(Struct_80009A94<Struct_80009DAC*>* in, Struct_8000BE94* t) {
    for (unsigned int i = 0; i < in->unk4; i++) {
        Struct_80009DAC* o = in->unk0[i];
        if (o != t && t->unkA4.fn_find(o) == -1 && t->fn_8000C158(o)) {
            t->fn_8000C20C(o);
            o->fn_8000A458(t);
        }
    }
}

// 0x8001A820
void Struct_800146B8::fn_8001A820(Struct_8000BE94* t) {
    Struct_80009DAC* o;
    int i;
    for (i = 0; i < (int)t->unkA4.unk4; i++) {
        o = t->unkA4[i];
        // Gone if the last query didn't find it, or it no longer touches
        if (o->unk54 != unk114 || !t->fn_8000C158(o)) {
            t->fn_8000C29C(o);
            o->fn_8000A500(t);
        }
    }
}

// 0x8001A8B0
void Struct_800146B8::fn_8001A8B0(Struct_8000BE94* t) {
    unkA8.fn_resize(0);
    if (fn_80014A6C(t->fn_center(), t->fn_extent(), &unkA8, t->unk5C, 0, true, false)) {
        for (unsigned int i = 0; i < unkA8.unk4; i++) {
            Struct_80009DAC* o = unkA8.unk0[i];
            if (o != t && t->fn_8000C158(o)) {
                t->fn_8000C20C(o);
                o->fn_8000A458(t);
            }
        }
    }
}

// 0x8001A9EC
void Struct_800146B8::fn_8001A9EC(Struct_80009DAC* o) {
    unkA8.fn_resize(0);
    if (fn_80014A6C(o->fn_center(), o->fn_extent(), &unkA8, o->unk58, 0, false, false)) {
        for (unsigned int i = 0; i < unkA8.unk4; i++) {
            Struct_80009DAC* c = unkA8.unk0[i];
            if (c != o && c->unk48 == 4) {
                Struct_8000BE94* t = (Struct_8000BE94*)c;
                if (!o->fn_inTrigger(t) && t->fn_8000C158(o)) {
                    t->fn_8000C20C(o);
                    o->fn_8000A458(t);
                }
            }
        }
    }
}

// 0x8001AB74
bool Struct_800146B8::fn_8001AB74(Struct_8000A870* hit) {
    if (unk44 != 0) {
        bool touches = hit->unk24->fn_touchedBy(unk44->fn_group());
        bool touched = unk44->fn_touchedBy(hit->unk24->fn_group());
        if (touches || touched) {
            unsigned int i;
            for (i = 0; i < unk34.unk4; i++) {
                if (unk34.unk0[i].unk24 == hit->unk24) {
                    break;
                }
            }
            if (i == unk34.unk4) {
                unk34.fn_80009A94(*hit);
            }
        }
        return hit->unk24->fn_blocks(unk44->fn_group());
    }
    return true;
}

// 0x8001ACE0
bool Struct_800146B8::fn_8001ACE0() {
    for (unsigned int i = 0; i < unk34.unk4; i++) {
        Struct_8000A0B4* c = (Struct_8000A0B4*)unkFC.fn_80095BC8();
        c->unk0 = unk34.unk0[i];
        c->unk28 = unk44;
        unk44->fn_8000A55C(c);
        c = (Struct_8000A0B4*)unkFC.fn_80095BC8();
        c->unk0 = unk34.unk0[i];
        c->unk28 = unk44;
        c->unk0.unk24->fn_8000A55C(c);
        Struct_80009DAC* other = unk34.unk0[i].unk24;
        if (other->unk14 != 0) {
            other->unk14(other, unk44, 1, &unk34.unk0[i]);
        }
        if (unk44->unk14 != 0) {
            unk44->unk14(unk44, unk34.unk0[i].unk24, 1, &unk34.unk0[i]);
        }
    }
    return true;
}
