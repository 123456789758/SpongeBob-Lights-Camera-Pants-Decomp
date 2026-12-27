#ifndef GAME_UNK_802A69F4_H
#define GAME_UNK_802A69F4_H

#include "engine/objects/unk_80021BB0.h"
#include <math.h>

// Turning a matrix about its up axis, and moving a point into the space a matrix is in. The names
// are made up.

// Turns one coordinate of two axes, by the angle whose cosine is c and sine is s
inline void fn_turnAxis(float& a, float& b, float c, float s) {
    float x = a;
    a = x * c + b * -s;
    b = x * s + b * c;
}

// Turns the two axes a and b round each other, by that angle
inline void fn_turnAxes(RwV3d& a, RwV3d& b, float c, float s) {
    fn_turnAxis(a.x, b.x, c, s);
    fn_turnAxis(a.y, b.y, c, s);
    fn_turnAxis(a.z, b.z, c, s);
}

// 0x802A69F4
// Turns a matrix about its up axis
inline void fn_802A69F4(RwMatrixTag* m, float angle) {
    fn_turnAxes(m->right, m->at, (float)cos(angle), (float)sin(angle));
}

// 0x802A6AC4
// Takes a point from a matrix's space into the world's
inline void fn_802A6AC4(const RwMatrixTag* m, Struct_80007C74* p) {
    float x = m->pos.x + (p->x * m->right.x + p->y * m->up.x + p->z * m->at.x);
    float y = m->pos.y + (p->x * m->right.y + p->y * m->up.y + p->z * m->at.y);
    float z = m->pos.z + (p->x * m->right.z + p->y * m->up.z + p->z * m->at.z);
    p->x = x;
    p->y = y;
    p->z = z;
}

#endif
