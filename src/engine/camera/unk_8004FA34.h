#ifndef ENGINE_UNK_8004FA34_H
#define ENGINE_UNK_8004FA34_H

#include "engine/camera/unk_8004EB88.h"

// The camera's follow mode (unk_8004FBA0.cpp): it stays behind the object the camera tracks, kept
// out of walls, turned by the right stick, and swung behind the object on a button.
// Placeholder names throughout.

class Struct_8004FC24 : public Struct_8004CF80 {
public:
    Struct_8004FC24() {
        unkAC = false;
        unkA8 = 0;
    }
    virtual ~Struct_8004FC24() {}
    virtual void fn_vt2C(float dt);
    // Sets a property ("dist" or "Reset") from text
    virtual bool fn_vt38(const char* name, const char* value);

    // Which way the stick last pushed it into a wall, across and up (-1, 0 or 1)
    signed char unk74;
    signed char unk75;
    // Where the object is (smoothed), and where the camera was
    Struct_80007C74 unk78;
    Struct_80007C74 unk84;
    // How fast it turns around the object, and moves up and down
    float unk90;
    float unk94;
    // The distance (as a scale) and the one it moves to
    float unk98;
    float unk9C;
    // The time since the object last moved up, and since it last hit a wall
    float unkA0;
    float unkA4;
    // Which way it swings round when blending (-1 or 1; 0 for not picked yet)
    int unkA8;
    // Whether it's to start again from behind the object, and whether it's swinging behind it
    bool unkAC;
    bool unkAD;
};

Struct_8004CF80* fn_8004FBA0(Struct_80023FF8* camera, Struct_80024768* data);

// Vector helpers (these copies are out of line in the follow mode's big update)
inline float fn_80051E04(const Struct_80007C74& v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}
inline void fn_80051B94(Struct_80007C74* v) {
    // NON-MATCHING: float register allocation (in the follow mode's out-of-line copy)
    float len = fn_80051E04(*v);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float s = 1.0f / len;
        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
}
inline void fn_80051CE0(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    out->x = a.y * b.z - a.z * b.y;
    out->y = a.z * b.x - a.x * b.z;
    out->z = a.x * b.y - a.y * b.x;
}
inline void fn_80051D20(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    out->x = a.x + b.x;
    out->y = a.y + b.y;
    out->z = a.z + b.z;
}
inline void fn_80051D54(Struct_80007C74* v, const Struct_80007C74& a, float s) {
    v->x = a.x * s + v->x;
    v->y = a.y * s + v->y;
    v->z = a.z * s + v->z;
}
inline void fn_80051D88(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    out->x = a.x - b.x;
    out->y = a.y - b.y;
    out->z = a.z - b.z;
}
// The distance between a and b
inline float fn_80051A6C(const Struct_80007C74& a, const Struct_80007C74& b) {
    return sqrtf((a - b).fn_lengthSq());
}
// v divided by its length len
inline void fn_80051DBC(Struct_80007C74* v, float len) {
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    }
    float s = 1.0f / len;
    v->x *= s;
    v->y *= s;
    v->z *= s;
}
// The point t of the way from a to b
inline void fn_80051F08(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b,
                        float t) {
    out->x = t * (b.x - a.x) + a.x;
    out->y = t * (b.y - a.y) + a.y;
    out->z = t * (b.z - a.z) + a.z;
}
inline void fn_80051F48(Struct_80007C74* v, const Struct_80007C74& a) {
    v->x += a.x;
    v->y += a.y;
    v->z += a.z;
}
// A matrix's at axis and position
inline void fn_800521C8(const RwMatrix* m, Struct_80007C74* out) {
    out->x = m->unk20.x;
    out->y = m->unk20.y;
    out->z = m->unk20.z;
}
inline void fn_800521E4(const RwMatrix* m, Struct_80007C74* out) {
    out->x = m->unk30.x;
    out->y = m->unk30.y;
    out->z = m->unk30.z;
}

#endif
