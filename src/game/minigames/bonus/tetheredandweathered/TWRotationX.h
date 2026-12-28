#ifndef GAME_TWROTATIONX_H
#define GAME_TWROTATIONX_H

#include "game/util/RenderMatrix.h"

// Tethered & Weathered: A rotation about the x axis, for the carried kite.
// The file name is made up (the original's isn't known). The names are made up.

// 0x800FCC58
inline void TW_SetRotationX(RwMatrixTag* a_matrix, float a_angle) {
    SetIdentity(a_matrix);
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix->up.y = cosine;
    a_matrix->at.z = cosine;
    a_matrix->up.z = sine;
    a_matrix->at.y = -sine;
}

#endif
