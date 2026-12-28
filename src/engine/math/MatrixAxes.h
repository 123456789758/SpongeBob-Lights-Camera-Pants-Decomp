#ifndef ENGINE_MATRIXAXES_H
#define ENGINE_MATRIXAXES_H

// The file name is made up (the original's isn't known).
// Reading parts of a matrix. The names are made up.

#include "engine/math/RwMatrix.h"
#include "engine/EngineTypes.h"

// 0x800521C8
// Gets the at axis
inline void MatrixGetAt(const RwMatrixTag* a_matrix, Vector3* a_out) {
    a_out->x = a_matrix->at.x;
    a_out->y = a_matrix->at.y;
    a_out->z = a_matrix->at.z;
}
// 0x800521E4
// Gets the position
inline void MatrixGetPos(const RwMatrixTag* a_matrix, Vector3* a_out) {
    a_out->x = a_matrix->pos.x;
    a_out->y = a_matrix->pos.y;
    a_out->z = a_matrix->pos.z;
}

#endif
