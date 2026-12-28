#ifndef GAME_ST_ROTATION_H
#define GAME_ST_ROTATION_H

#include "engine/objects/GameObject.h"
#include <math.h>

// Surface Tension: Turning a vector about the y axis, for the bubble manager.
// The file name is made up (the original's isn't known). The names are made up.

// 0x8012F4B8
// Turns a_vector by a_matrix's rotation
inline void ST_RotateVector(const RwMatrixTag* a_matrix, Vector3* a_vector) {
    float rotatedX = a_vector->x * a_matrix->right.x + a_vector->y * a_matrix->up.x + a_vector->z * a_matrix->at.x;
    float rotatedY = a_vector->x * a_matrix->right.y + a_vector->y * a_matrix->up.y + a_vector->z * a_matrix->at.y;
    float rotatedZ = a_vector->x * a_matrix->right.z + a_vector->y * a_matrix->up.z + a_vector->z * a_matrix->at.z;
    a_vector->x = rotatedX;
    a_vector->y = rotatedY;
    a_vector->z = rotatedZ;
}

// 0x8012F51C
// Makes a_matrix a turn of a_angle radians about the y axis
inline void ST_SetYRotation(RwMatrixTag* a_matrix, float a_angle) {
    a_matrix->right.x = 1.0f;
    a_matrix->up.x = 0.0f;
    a_matrix->at.x = 0.0f;
    a_matrix->pos.x = 0.0f;
    a_matrix->right.y = 0.0f;
    a_matrix->up.y = 1.0f;
    a_matrix->at.y = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->right.z = 0.0f;
    a_matrix->up.z = 0.0f;
    a_matrix->at.z = 1.0f;
    a_matrix->pos.z = 0.0f;
    a_matrix->flags = 0;
    a_matrix->pad1 = 0;
    a_matrix->pad2 = 0;
    a_matrix->pad3 = 0;
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix->right.x = cosine;
    a_matrix->at.z = cosine;
    a_matrix->at.x = sine;
    a_matrix->right.z = -sine;
}

#endif
