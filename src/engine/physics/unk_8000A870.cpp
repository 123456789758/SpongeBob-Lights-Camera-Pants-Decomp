// The file name is made up (the original's isn't known).
// The box's segment and sweep tests (unk_80009DAC.h). The names are made up.
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8000A5E0.h"

bool fn_800059D4(const Struct_800059D4* start, const Struct_800059D4* delta,
                 const Struct_800059D4* center, const Struct_800059D4* extent, float* t,
                 Struct_800059D4* normal, float radius);
bool fn_80005FA8(const Struct_800059D4* a0, const Struct_800059D4* a1, const Struct_800059D4* ea,
                 const Struct_800059D4* b0, const Struct_800059D4* b1, const Struct_800059D4* eb,
                 float* t);
bool fn_80007680(const Struct_800059D4* origin, const Struct_800059D4* extent,
                 const Struct_800059D4* center, const Struct_800059D4* end, float* t);
void fn_8000775C(const Struct_800059D4* a, const Struct_800059D4* ea, const Struct_800059D4* b,
                 const Struct_800059D4* eb, const Struct_800059D4* vel, Struct_800059D4* normal);
void fn_800079AC(const Struct_800059D4* center, const Struct_800059D4* extent,
                 const Struct_800059D4* point, Struct_800059D4* normal);

// Draws an object's box (set by whoever can draw; 0 otherwise)
extern void (*lbl_804E6708)(const Struct_80007C74* center, const Struct_80007C74* extent, void* arg,
                     Struct_80009DAC* o);

// The point t of the way from a to b
static inline void fn_lerp(Struct_80007C74* out, const Struct_80007C74* a, const Struct_80007C74* b,
                           float t) {
    out->x = t * (b->x - a->x) + a->x;
    out->y = t * (b->y - a->y) + a->y;
    out->z = t * (b->z - a->z) + a->z;
}

// The object's center and half extents, and a hit's normal and point, as the geometry functions take
// them
#define CENTER ((const Struct_800059D4*)&unk30)
#define EXTENT ((const Struct_800059D4*)&unk3C)
#define NORMAL ((Struct_800059D4*)&hit->unk0)
#define POINT ((Struct_800059D4*)&hit->unkC)

// 0x8000A870
bool Struct_8000A5E0::fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit) {
    if (fn_80007680(CENTER, EXTENT, (const Struct_800059D4*)p0, (const Struct_800059D4*)p1,
                    &hit->unk18)) {
        fn_lerp(&hit->unkC, p0, p1, hit->unk18);
        fn_800079AC(CENTER, EXTENT, POINT, NORMAL);
        hit->unk1C = -1;
        hit->unk24 = this;
        return true;
    }
    return false;
}

// 0x8000A948
bool Struct_8000A5E0::fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, float radius) {
    Struct_800059D4 d(p1->x - p0->x, p1->y - p0->y, p1->z - p0->z);
    if (fn_800059D4((const Struct_800059D4*)p0, &d, CENTER, EXTENT, &hit->unk18, NORMAL,
                    radius)) {
        fn_lerp(&hit->unkC, p0, p1, hit->unk18);
        hit->unk1C = -1;
        hit->unk24 = this;
        return true;
    }
    return false;
}

// 0x8000AA40
bool Struct_8000A5E0::fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit) {
    if (fn_80005FA8((const Struct_800059D4*)p0, (const Struct_800059D4*)p1,
                    (const Struct_800059D4*)extent, CENTER, CENTER, EXTENT, &hit->unk18)) {
        fn_lerp(&hit->unkC, p0, p1, hit->unk18);
        Struct_800059D4 d(p1->x - p0->x, p1->y - p0->y, p1->z - p0->z);
        fn_8000775C(POINT, (const Struct_800059D4*)extent, CENTER, EXTENT, &d, NORMAL);
        hit->unk1C = -1;
        hit->unk24 = this;
        return true;
    }
    return false;
}

// 0x8000AB20
void Struct_8000A5E0::fn_8000A5DC(void* arg) {
    lbl_804E6708(&unk30, &unk3C, arg, this);
}
