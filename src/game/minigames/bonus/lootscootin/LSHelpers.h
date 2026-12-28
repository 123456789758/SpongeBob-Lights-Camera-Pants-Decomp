#ifndef GAME_LSHELPERS_H
#define GAME_LSHELPERS_H

// Loot Scootin': Small helpers that more than one of its files uses. The file name is made up (the
// original's isn't known). The names are made up.

#include "engine/objects/GameObject.h"
#include "engine/math/VectorSet.h"
#include "engine/objects/parts/MoveHelpers.h"

// (declared as IThinkPlayer.cpp declares it)
extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);

// Puts the object's frame at the matrix, straightening the matrix out first
static inline void LS_SetOptimizedFrameMatrix(GameObject* a_object, Matrix* a_matrix) {
    RwMatrixOptimize(a_matrix, 0);
    a_matrix->flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, a_matrix, 0);
}

#endif
