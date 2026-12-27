#ifndef ENGINE_UNK_80007BC8_H
#define ENGINE_UNK_80007BC8_H

#include "engine/unk_types.h"

// A 4x4 transform, 16-byte aligned: rows right, up, at and position, each followed by a word (the
// first one flags). Named after the first function using it (as float rows).
struct Struct_80007BC8 {
    // Makes this the identity, a column at a time
    void fn_identity() {
        unk0.x = 1.0f;
        unk10.x = 0.0f;
        unk20.x = 0.0f;
        unk30.x = 0.0f;
        unk0.y = 0.0f;
        unk10.y = 1.0f;
        unk20.y = 0.0f;
        unk30.y = 0.0f;
        unk0.z = 0.0f;
        unk10.z = 0.0f;
        unk20.z = 1.0f;
        unk30.z = 0.0f;
        unkC = 0;
        unk1C = 0;
        unk2C = 0;
        unk3C = 0;
    }
    /* 0x00 */ Struct_800059D4 unk0;
    /* 0x0C */ int unkC;
    /* 0x10 */ Struct_800059D4 unk10;
    /* 0x1C */ int unk1C;
    /* 0x20 */ Struct_800059D4 unk20;
    /* 0x2C */ int unk2C;
    /* 0x30 */ Struct_800059D4 unk30;
    /* 0x3C */ int unk3C;
} __attribute__((aligned(16)));

// Inverts a transform (unk_80093884.cpp)
void fn_800948F4(Struct_80007BC8* out, const Struct_80007BC8* in);

// p placed by m
inline void fn_transform(Struct_80007C74* out, const Struct_80007C74* p, const Struct_80007BC8* m) {
    out->x = p->x * m->unk0.x + p->y * m->unk10.x + p->z * m->unk20.x + m->unk30.x;
    out->y = p->x * m->unk0.y + p->y * m->unk10.y + p->z * m->unk20.y + m->unk30.y;
    out->z = p->x * m->unk0.z + p->y * m->unk10.z + p->z * m->unk20.z + m->unk30.z;
}

// v turned by m
inline void fn_rotate(Struct_800059D4* v, const Struct_80007BC8* m) {
    float x = v->x * m->unk0.x + v->y * m->unk10.x + v->z * m->unk20.x;
    float y = v->x * m->unk0.y + v->y * m->unk10.y + v->z * m->unk20.y;
    float z = v->x * m->unk0.z + v->y * m->unk10.z + v->z * m->unk20.z;
    v->x = x;
    v->y = y;
    v->z = z;
}

// v placed by m
inline void fn_place(Struct_800059D4* v, const Struct_80007BC8* m) {
    float x = v->x * m->unk0.x + v->y * m->unk10.x + v->z * m->unk20.x + m->unk30.x;
    float y = v->x * m->unk0.y + v->y * m->unk10.y + v->z * m->unk20.y + m->unk30.y;
    float z = v->x * m->unk0.z + v->y * m->unk10.z + v->z * m->unk20.z + m->unk30.z;
    v->x = x;
    v->y = y;
    v->z = z;
}

// v turned by m
inline void fn_rotate(Struct_80007C74* v, const Struct_80007BC8* m) {
    float x = v->x * m->unk0.x + v->y * m->unk10.x + v->z * m->unk20.x;
    float y = v->x * m->unk0.y + v->y * m->unk10.y + v->z * m->unk20.y;
    float z = v->x * m->unk0.z + v->y * m->unk10.z + v->z * m->unk20.z;
    v->x = x;
    v->y = y;
    v->z = z;
}

// v placed by m
inline void fn_place(Struct_80007C74* v, const Struct_80007BC8* m) {
    float x = v->x * m->unk0.x + v->y * m->unk10.x + v->z * m->unk20.x + m->unk30.x;
    float y = v->x * m->unk0.y + v->y * m->unk10.y + v->z * m->unk20.y + m->unk30.y;
    float z = v->x * m->unk0.z + v->y * m->unk10.z + v->z * m->unk20.z + m->unk30.z;
    v->x = x;
    v->y = y;
    v->z = z;
}

#endif
