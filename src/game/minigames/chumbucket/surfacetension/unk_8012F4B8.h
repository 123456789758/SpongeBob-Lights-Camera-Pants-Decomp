#ifndef GAME_UNK_8012F4B8_H
#define GAME_UNK_8012F4B8_H

#include "engine/objects/unk_80021BB0.h"
#include <math.h>

// Surface Tension: Turning a vector, for the bubble manager (unk_80127890.cpp). The names are made
// up.

// 0x8012F4B8
// Turns v by the rows of m
inline void fn_8012F4B8(const RwMatrixTag* m, Struct_80007C74* v) {
    float x = v->x * m->right.x + v->y * m->up.x + v->z * m->at.x;
    float y = v->x * m->right.y + v->y * m->up.y + v->z * m->at.y;
    float z = v->x * m->right.z + v->y * m->up.z + v->z * m->at.z;
    v->x = x;
    v->y = y;
    v->z = z;
}

// 0x8012F51C
// Makes m a turn by angle about the y axis
inline void fn_8012F51C(RwMatrixTag* m, float angle) {
    m->right.x = 1.0f;
    m->up.x = 0.0f;
    m->at.x = 0.0f;
    m->pos.x = 0.0f;
    m->right.y = 0.0f;
    m->up.y = 1.0f;
    m->at.y = 0.0f;
    m->pos.y = 0.0f;
    m->right.z = 0.0f;
    m->up.z = 0.0f;
    m->at.z = 1.0f;
    m->pos.z = 0.0f;
    m->flags = 0;
    m->pad1 = 0;
    m->pad2 = 0;
    m->pad3 = 0;
    float s = sinf(angle);
    float c = cosf(angle);
    m->right.x = c;
    m->at.z = c;
    m->at.x = s;
    m->right.z = -s;
}

#endif
