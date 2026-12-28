#ifndef GAME_MATRIXROTATE_H
#define GAME_MATRIXROTATE_H

#include "engine/objects/GameObject.h"
#include <math.h>

// The file name is made up (the original's isn't known).
// Turning a matrix about its up axis, and transforming a point by a matrix. The names are made up.

// Turns one coordinate of two axes, given the angle's cosine and sine
inline void TurnAxis(float& a_first, float& a_second, float a_cosine, float a_sine) {
    float oldFirst = a_first;
    a_first = oldFirst * a_cosine + a_second * -a_sine;
    a_second = oldFirst * a_sine + a_second * a_cosine;
}

// Turns two axes round each other
inline void TurnAxes(RwV3d& a_first, RwV3d& a_second, float a_cosine, float a_sine) {
    TurnAxis(a_first.x, a_second.x, a_cosine, a_sine);
    TurnAxis(a_first.y, a_second.y, a_cosine, a_sine);
    TurnAxis(a_first.z, a_second.z, a_cosine, a_sine);
}

// 0x802A69F4
// Turns a matrix about its up axis
inline void RotateAboutUp(RwMatrixTag* a_matrix, float a_angle) {
    TurnAxes(a_matrix->right, a_matrix->at, (float)cos(a_angle), (float)sin(a_angle));
}

// 0x802A6AC4
// Takes a point from the matrix's space into the world's
inline void LocalToWorld(const RwMatrixTag* a_matrix, Vector3* a_point) {
    float worldX = a_matrix->pos.x + (a_point->x * a_matrix->right.x + a_point->y * a_matrix->up.x +
                                      a_point->z * a_matrix->at.x);
    float worldY = a_matrix->pos.y + (a_point->x * a_matrix->right.y + a_point->y * a_matrix->up.y +
                                      a_point->z * a_matrix->at.y);
    float worldZ = a_matrix->pos.z + (a_point->x * a_matrix->right.z + a_point->y * a_matrix->up.z +
                                      a_point->z * a_matrix->at.z);
    a_point->x = worldX;
    a_point->y = worldY;
    a_point->z = worldZ;
}

#endif
