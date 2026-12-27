#ifndef ENGINE_UNK_80051A6C_H
#define ENGINE_UNK_80051A6C_H

#include "engine/unk_types.h"

// Vector helpers, giving their result through a pointer (unk_8004FBA0.cpp has their out of line
// copies)

// 0x80051E04
// A vector's length
inline float fn_80051E04(const Struct_80007C74& v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}
// 0x80051B94
// Makes v's length 1 (a zero one stays zero); gives the length it had
inline float fn_80051B94(Struct_80007C74* v) {
    float len = fn_80051E04(*v);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float s = 1.0f / len;
        v->x *= s;
        v->y *= s;
        v->z *= s;
    }
    return len;
}
// 0x80051CE0
inline void fn_80051CE0(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    out->x = a.y * b.z - a.z * b.y;
    out->y = a.z * b.x - a.x * b.z;
    out->z = a.x * b.y - a.y * b.x;
}
// 0x80051D20
inline void fn_80051D20(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    out->x = a.x + b.x;
    out->y = a.y + b.y;
    out->z = a.z + b.z;
}
// 0x80051D54
inline void fn_80051D54(Struct_80007C74* v, const Struct_80007C74& a, float s) {
    v->x = a.x * s + v->x;
    v->y = a.y * s + v->y;
    v->z = a.z * s + v->z;
}
// 0x80051D88
inline void fn_80051D88(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    out->x = a.x - b.x;
    out->y = a.y - b.y;
    out->z = a.z - b.z;
}
// 0x80051A6C
// The distance between a and b
inline float fn_80051A6C(const Struct_80007C74& a, const Struct_80007C74& b) {
    return sqrtf((a - b).fn_lengthSq());
}
// 0x80051DBC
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
// 0x80051F08
// The point t of the way from a to b
inline void fn_80051F08(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b,
                        float t) {
    out->x = t * (b.x - a.x) + a.x;
    out->y = t * (b.y - a.y) + a.y;
    out->z = t * (b.z - a.z) + a.z;
}
// 0x80051F48
inline void fn_80051F48(Struct_80007C74* v, const Struct_80007C74& a) {
    v->x += a.x;
    v->y += a.y;
    v->z += a.z;
}

#endif
