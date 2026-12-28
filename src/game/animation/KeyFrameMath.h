#ifndef GAME_KEYFRAMEMATH_H
#define GAME_KEYFRAMEMATH_H

#include "engine/EngineTypes.h"
#include "engine/math/Quaternion.h"
#include "engine/math/RwMatrix.h"
#include <math.h>

// The file name is made up (the original's isn't known).
// The vector and quaternion math that the three key frame schemes share. The names are made up.

extern "C" double acos(double a_value);

// The matrix of a unit quaternion
inline void QuatToMatrix(RwMatrixTag* a_matrix, const RtQuat* a_quat) {
    RwV3d square;
    square.x = a_quat->imag.x * a_quat->imag.x;
    square.y = a_quat->imag.y * a_quat->imag.y;
    square.z = a_quat->imag.z * a_quat->imag.z;
    RwV3d cross;
    cross.x = a_quat->imag.y * a_quat->imag.z;
    cross.y = a_quat->imag.z * a_quat->imag.x;
    cross.z = a_quat->imag.x * a_quat->imag.y;
    RwV3d realProduct;
    realProduct.x = a_quat->real * a_quat->imag.x;
    realProduct.y = a_quat->real * a_quat->imag.y;
    realProduct.z = a_quat->real * a_quat->imag.z;
    a_matrix->right.x = 1.0f - 2.0f * (square.y + square.z);
    a_matrix->right.y = 2.0f * (cross.z + realProduct.z);
    a_matrix->right.z = 2.0f * (cross.y - realProduct.y);
    a_matrix->up.x = 2.0f * (cross.z - realProduct.z);
    a_matrix->up.y = 1.0f - 2.0f * (square.x + square.z);
    a_matrix->up.z = 2.0f * (cross.x + realProduct.x);
    a_matrix->at.x = 2.0f * (cross.y + realProduct.y);
    a_matrix->at.y = 2.0f * (cross.x - realProduct.x);
    a_matrix->at.z = 1.0f - 2.0f * (square.x + square.y);
    a_matrix->pos.x = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->pos.z = 0.0f;
    a_matrix->flags = MATRIX_UNIT_AXES | MATRIX_ORTHOGONAL_AXES;
}

// a_angle = its sine (between -pi and pi), as a polynomial
inline void SinInPlace(float& a_angle) {
    float square = a_angle * a_angle;
    float cube = square * a_angle;
    float rest = 8.3333337680e-03f
                 + square * (-1.9841270114e-04f
                             + square * (2.7557314297e-06f
                                         + square * (-2.5050759689e-08f + square * 1.5896910177e-10f)));
    a_angle += cube * (-1.6666667163e-01f + square * rest);
}

// The slerp weights of two quaternions from their dot product. a_toWeight is the fraction of the way
// from the first on entry.
inline void KeySlerpWeights(float a_dot, float& a_fromWeight, float& a_toWeight) {
    a_fromWeight = 1.0f - a_toWeight;
    if (!(a_dot >= 0.999f)) {
        float omega = acos(a_dot);
        float sine = omega;
        SinInPlace(sine);
        float inverseSine = 1.0f / sine;
        a_fromWeight *= omega;
        a_toWeight *= omega;
        SinInPlace(a_fromWeight);
        SinInPlace(a_toWeight);
        a_fromWeight *= inverseSine;
        a_toWeight *= inverseSine;
    }
}

// The same rotation
inline void NegateQuat(RtQuat* a_quat) {
    a_quat->imag.x = -a_quat->imag.x;
    a_quat->imag.y = -a_quat->imag.y;
    a_quat->imag.z = -a_quat->imag.z;
    a_quat->real = -a_quat->real;
}

inline void WeighQuats(RtQuat* a_out, const RtQuat* a_from, const RtQuat* a_to, float a_fromWeight,
                       float a_toWeight) {
    a_out->imag.x = a_fromWeight * a_from->imag.x + a_toWeight * a_to->imag.x;
    a_out->imag.y = a_fromWeight * a_from->imag.y + a_toWeight * a_to->imag.y;
    a_out->imag.z = a_fromWeight * a_from->imag.z + a_toWeight * a_to->imag.z;
    a_out->real = a_fromWeight * a_from->real + a_toWeight * a_to->real;
}

// The quaternion product (a_out is neither of the others)
inline void MultiplyQuats(RtQuat* a_out, RtQuat* a_left, RtQuat* a_right) {
    a_out->real = a_left->real * a_right->real
                  - (a_left->imag.x * a_right->imag.x + a_left->imag.y * a_right->imag.y
                     + a_left->imag.z * a_right->imag.z);
    a_out->imag.x = a_left->imag.y * a_right->imag.z - a_left->imag.z * a_right->imag.y;
    a_out->imag.y = a_left->imag.z * a_right->imag.x - a_left->imag.x * a_right->imag.z;
    a_out->imag.z = a_left->imag.x * a_right->imag.y - a_left->imag.y * a_right->imag.x;
    a_out->imag.x += a_right->imag.x * a_left->real;
    a_out->imag.y += a_right->imag.y * a_left->real;
    a_out->imag.z += a_right->imag.z * a_left->real;
    a_out->imag.x += a_left->imag.x * a_right->real;
    a_out->imag.y += a_left->imag.y * a_right->real;
    a_out->imag.z += a_left->imag.z * a_right->real;
}

// The opposite rotation (a_out isn't set if a_quat is zero)
inline void InvertQuat(RtQuat* a_out, const RtQuat* a_quat) {
    float lengthSquared = a_quat->imag.x * a_quat->imag.x + a_quat->imag.y * a_quat->imag.y
                          + a_quat->imag.z * a_quat->imag.z + a_quat->real * a_quat->real;
#if AVOID_UB
    // a zero quaternion would leave a_out unset: no rotation
    if (!(lengthSquared > 0.0f)) {
        a_out->real = 1.0f;
        a_out->imag.x = 0.0f;
        a_out->imag.y = 0.0f;
        a_out->imag.z = 0.0f;
    }
#endif
    if (lengthSquared > 0.0f) {
        float scale = 1.0f / lengthSquared;
        float negated = -scale;
        a_out->real = a_quat->real * scale;
        a_out->imag.x = a_quat->imag.x * negated;
        a_out->imag.y = a_quat->imag.y * negated;
        a_out->imag.z = a_quat->imag.z * negated;
    }
}

inline void LerpVector(RwV3d* a_out, const RwV3d* a_from, const RwV3d* a_to, float a_fraction) {
    a_out->x = Lerp(a_from->x, a_to->x, a_fraction);
    a_out->y = Lerp(a_from->y, a_to->y, a_fraction);
    a_out->z = Lerp(a_from->z, a_to->z, a_fraction);
}

#endif
