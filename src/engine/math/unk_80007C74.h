#ifndef ENGINE_UNK_80007C74_H
#define ENGINE_UNK_80007C74_H

// Helpers of the vector Struct_80007C74 (unk_types.h) that the files using it share.

#include "engine/unk_types.h"

// Makes v a unit vector (a zero one stays zero); returns the length it had
inline float fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
    return len;
}

// The same, by pointer
inline void fn_normalize(Struct_80007C74* v) {
    float len = sqrtf(v->fn_lengthSq());
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float s = 1.0f / len;
        float x = v->x;
        float y = v->y;
        float z = v->z;
        x *= s;
        y *= s;
        z *= s;
        v->x = x;
        v->y = y;
        v->z = z;
    }
}

// v as a unit vector
inline Struct_80007C74 fn_normalized(Struct_80007C74 v) {
    fn_normalize(v);
    return v;
}

#endif
