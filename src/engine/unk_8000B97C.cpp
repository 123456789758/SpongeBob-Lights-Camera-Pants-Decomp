// The file name is made up (the original's isn't known).
// The sphere (kind 0): a collidable tested as a sphere around the base's center
// (unk_80009DAC.h). The names are made up.
// NON-MATCHING: 1 of 11 functions differs (it has a note); .sdata2 also gets <math.h>'s unused
// weak sqrtf constants.
#include "engine/unk_80009DAC.h"
#include "engine/unk_8000B97C.h"

bool fn_800059D4(const Struct_800059D4* start, const Struct_800059D4* delta,
                 const Struct_800059D4* center, const Struct_800059D4* extent, float* t,
                 Struct_800059D4* normal, float radius);
bool fn_80005910(float* point, float* center, float* extent, float radius);
bool fn_800083E4(float radius, const Struct_800059D4* p, const Struct_80007C78* box);
bool fn_800122D4(const Struct_800059D4* center, float radius, float* point, float r);
bool fn_8001231C(const Struct_800059D4* c0, const Struct_800059D4* c1, const Struct_800059D4* p0,
                 const Struct_800059D4* p1, float* t, Struct_800059D4* point, float radius,
                 float r);
bool fn_800133E4(const Struct_800059D4* center, const Struct_800059D4* p0,
                 const Struct_800059D4* p1, float* t, Struct_800059D4* point, float radius);
bool fn_800136A4(const Struct_800059D4* center, float radius, const Struct_800059D4* p0,
                 const Struct_800059D4* p1);

// Draws an object's sphere (set by whoever can draw; 0 otherwise)
extern void (*lbl_804E6710)(const Struct_80007C74* center, void* arg, Struct_80009DAC* o,
                            float radius);

// The point t of the way from a to b
static inline void fn_lerp(Struct_80007C74* out, const Struct_80007C74* a, const Struct_80007C74* b,
                           float t) {
    out->x = t * (b->x - a->x) + a->x;
    out->y = t * (b->y - a->y) + a->y;
    out->z = t * (b->z - a->z) + a->z;
}

// The object's center, a vector, and a hit's normal and point, as the geometry functions take them
#define CENTER ((const Struct_800059D4*)&unk30)
#define VEC(p) ((const Struct_800059D4*)(p))
#define NORMAL ((Struct_800059D4*)&hit->unk0)
#define POINT ((Struct_800059D4*)&hit->unkC)

Struct_8000B97C::Struct_8000B97C() {
    unk48 = 0;
}

Struct_8000B97C::~Struct_8000B97C() {}

bool Struct_8000B97C::fn_8000BA20(float radius) {
    if (unk4C == 0) {
        unkA0 = radius;
        unk3C.x = unk3C.y = unk3C.z = unkA0;
        return true;
    }
    return false;
}

bool Struct_8000B97C::fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1, void*) {
    return fn_800136A4(CENTER, unkA0, VEC(p0), VEC(p1));
}

bool Struct_8000B97C::fn_8000A5A4(float* point, void*, float radius) {
    return fn_800122D4(CENTER, unkA0, point, radius);
}

bool Struct_8000B97C::fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  void*) {
    return fn_80005910(&unk30.x, (float*)center, (float*)extent, unkA0);
}

bool Struct_8000B97C::fn_8000A5B4(const Struct_80007C78* box, void*) {
    return fn_800083E4(unkA0, CENTER, box);
}

bool Struct_8000B97C::fn_8000A5BC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit) {
    if (fn_800133E4(CENTER, VEC(p0), VEC(p1), &hit->unk18, POINT, unkA0)) {
        hit->unk1C = -1;
        hit->unk24 = this;
        return true;
    }
    return false;
}

bool Struct_8000B97C::fn_8000A5C4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, float radius) {
    if (fn_8001231C(CENTER, CENTER, VEC(p0), VEC(p1), &hit->unk18, POINT, unkA0, radius)) {
        hit->unk0.x = hit->unkC.x - unk30.x;
        hit->unk0.y = hit->unkC.y - unk30.y;
        hit->unk0.z = hit->unkC.z - unk30.z;
        float len = sqrtf(hit->unk0.x * hit->unk0.x + hit->unk0.y * hit->unk0.y +
                          hit->unk0.z * hit->unk0.z);
        if (len == 0.0f) {
            hit->unk0.x = hit->unk0.y = hit->unk0.z = 0.0f;
        } else {
            float inv = 1.0f / len;
            hit->unk0.x *= inv;
            hit->unk0.y *= inv;
            hit->unk0.z *= inv;
        }
        hit->unk1C = -1;
        hit->unk24 = this;
        return true;
    }
    return false;
}

bool Struct_8000B97C::fn_8000A5CC(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit) {
    Struct_800059D4 d(p0->x - p1->x, p0->y - p1->y, p0->z - p1->z);
    if (fn_800059D4(CENTER, &d, VEC(p0), VEC(extent), &hit->unk18, NORMAL, unkA0)) {
        hit->unk0.x = -hit->unk0.x;
        hit->unk0.y = -hit->unk0.y;
        hit->unk0.z = -hit->unk0.z;
        fn_lerp(&hit->unkC, p0, p1, hit->unk18);
        hit->unk1C = -1;
        hit->unk24 = this;
        return true;
    }
    return false;
}

void Struct_8000B97C::fn_8000A5DC(void* arg) {
    // NON-MATCHING: the original copies this to r5 first and works from the copy
    lbl_804E6710(&unk30, arg, this, unkA0);
}
