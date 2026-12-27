#ifndef GAME_UNK_80234EAC_H
#define GAME_UNK_80234EAC_H

#include "engine/physics/unk_8000DCDC.h"

// Breakin' Out: A wall of the yard, for the watch light. Placeholder names throughout.

// Scales v to length 1 (zero if it has no length)
static inline void fn_makeUnit(Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// A wall of the yard: its ends, its plane, and how far the light is from it (worked out each frame)
struct Struct_8023009C_Wall {
    // 0x80234EAC
    Struct_8023009C_Wall(Struct_80007C74 p0, Struct_80007C74 p1) {
        unk0.x = p0.x;
        unk0.y = p0.y;
        unk0.z = p0.z;
        unkC.x = p1.x;
        unkC.y = p1.y;
        unkC.z = p1.z;
        Struct_80007C74 top = p0 + Struct_80007C74(0.0f, 1.0f, 0.0f);
        Struct_80007C74 up = top - p0;
        Struct_80007C74 edge = p1 - p0;
        unk18.unk0 = fn_cross(edge, up);
        fn_makeUnit(unk18.unk0);
        unk18.unkC = fn_dot(unk18.unk0, p0);
    }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_8000DCDC unk18;
    /* 0x28 */ float unk28;
};

#endif
