#ifndef ENGINE_UNK_80096AA4_H
#define ENGINE_UNK_80096AA4_H

#include "engine/unk_types.h"

struct RwMatrix;

// RenderWare's quaternion: its vector part and its scalar part
struct RtQuat {
    RwV3d imag;
    float real;
};

// The quaternion functions (unk_80096AA4.cpp)
extern "C" {
// q from the rotation in m (made unit length if unit is set)
void fn_80096AAC(RtQuat* q, const RwMatrix* m, bool unit);
// The rotation taking direction a to direction b
void fn_80096F48(RtQuat* q, const RwV3d* a, const RwV3d* b);
// The rotation by angle (radians) about axis (made unit length if unit is set)
void fn_800970CC(RtQuat* q, const RwV3d* axis, float angle, int unit);
// q's rotation as angles about x, y and z
void fn_800972DC(const RtQuat* q, RwV3d* angles);
// q between a and b at t
void fn_800973CC(RtQuat* q, const RtQuat* a, const RtQuat* b, float t);
}

#endif
