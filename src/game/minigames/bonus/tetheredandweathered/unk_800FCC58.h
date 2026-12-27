#ifndef GAME_UNK_800FCC58_H
#define GAME_UNK_800FCC58_H

#include "game/util/unk_80104D88_Matrix.h"

// Tethered & Weathered: A turn about the x axis, for the kite (unk_800F8B90.cpp). The names are made
// up.

// 0x800FCC58
// Makes m the rotation by angle about the x axis (about its up and at axes)
inline void fn_800FCC58(RwMatrixTag* m, float angle) {
    fn_identity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m->up.y = c;
    m->at.z = c;
    m->up.z = s;
    m->at.y = -s;
}

#endif
