#ifndef GAME_CHARGEMATRIX_H
#define GAME_CHARGEMATRIX_H

#include "game/util/RenderMatrix.h"
#include <math.h>

// Charge!: the matrix helper the turntable and the checkpoints share.
// The file name is made up (the original's isn't known), and so is the function's name.

// Makes a_matrix a rotation about y
inline void Charge_SetRotationY(RenderMatrix* a_matrix, float a_angle) {
    a_matrix->SetIdentity();
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix->m_matrix.right.x = cosine;
    a_matrix->m_matrix.at.z = cosine;
    a_matrix->m_matrix.at.x = sine;
    a_matrix->m_matrix.right.z = -sine;
}

#endif
