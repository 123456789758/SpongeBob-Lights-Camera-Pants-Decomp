#ifndef ENGINE_MATRIXHELPERS_H
#define ENGINE_MATRIXHELPERS_H

// The file name is made up (the original's isn't known).
// Resetting, scaling, turning and moving a RenderWare matrix or its rows, and transforming a point
// by it. The names are made up.

#include "engine/math/RwMatrix.h"
#include "engine/EngineTypes.h"

// No turn, at the origin
inline void SetIdentity(RwMatrixTag& a_matrix) {
    a_matrix.right.x = 1.0f;
    a_matrix.up.x = 0.0f;
    a_matrix.at.x = 0.0f;
    a_matrix.pos.x = 0.0f;
    a_matrix.right.y = 0.0f;
    a_matrix.up.y = 1.0f;
    a_matrix.at.y = 0.0f;
    a_matrix.pos.y = 0.0f;
    a_matrix.right.z = 0.0f;
    a_matrix.up.z = 0.0f;
    a_matrix.at.z = 1.0f;
    a_matrix.pos.z = 0.0f;
    a_matrix.flags = 0;
    a_matrix.pad1 = 0;
    a_matrix.pad2 = 0;
    a_matrix.pad3 = 0;
}

// Scales the right, up and at axes
inline void ScaleAxes(RwMatrixTag& a_matrix, float a_right, float a_up, float a_at) {
    a_matrix.right.x *= a_right;
    a_matrix.right.y *= a_right;
    a_matrix.right.z *= a_right;
    a_matrix.up.x *= a_up;
    a_matrix.up.y *= a_up;
    a_matrix.up.z *= a_up;
    a_matrix.at.x *= a_at;
    a_matrix.at.y *= a_at;
    a_matrix.at.z *= a_at;
}

inline void ScaleAxes(RwMatrixTag& a_matrix, const Vector3& a_scale) {
    a_matrix.right.x *= a_scale.x;
    a_matrix.right.y *= a_scale.x;
    a_matrix.right.z *= a_scale.x;
    a_matrix.up.x *= a_scale.y;
    a_matrix.up.y *= a_scale.y;
    a_matrix.up.z *= a_scale.y;
    a_matrix.at.x *= a_scale.z;
    a_matrix.at.y *= a_scale.z;
    a_matrix.at.z *= a_scale.z;
}

// Turns a vector about y, or about z, by an angle's sine and cosine
inline void TurnRowAboutY(RwV3d& a_row, float a_sine, float a_cosine) {
    float oldX = a_row.x;
    a_row.x = a_row.x * a_cosine + a_row.z * a_sine;
    a_row.z = oldX * -a_sine + a_row.z * a_cosine;
}

inline void TurnRowAboutZ(RwV3d& a_row, float a_sine, float a_cosine) {
    float oldX = a_row.x;
    a_row.x = a_row.x * a_cosine + a_row.y * -a_sine;
    a_row.y = oldX * a_sine + a_row.y * a_cosine;
}

// Turn the matrix about its own x, y or z axis
inline void TurnAboutX(RwMatrixTag& a_matrix, float a_angle) {
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    float upX = a_matrix.up.x;
    a_matrix.up.x = a_matrix.up.x * cosine + a_matrix.at.x * sine;
    a_matrix.at.x = upX * -sine + a_matrix.at.x * cosine;
    float upY = a_matrix.up.y;
    a_matrix.up.y = a_matrix.up.y * cosine + a_matrix.at.y * sine;
    a_matrix.at.y = upY * -sine + a_matrix.at.y * cosine;
    float upZ = a_matrix.up.z;
    a_matrix.up.z = a_matrix.up.z * cosine + a_matrix.at.z * sine;
    a_matrix.at.z = upZ * -sine + a_matrix.at.z * cosine;
}

inline void TurnAboutY(RwMatrixTag& a_matrix, float a_angle) {
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    float rightX = a_matrix.right.x;
    a_matrix.right.x = a_matrix.right.x * cosine + a_matrix.at.x * -sine;
    a_matrix.at.x = rightX * sine + a_matrix.at.x * cosine;
    float rightY = a_matrix.right.y;
    a_matrix.right.y = a_matrix.right.y * cosine + a_matrix.at.y * -sine;
    a_matrix.at.y = rightY * sine + a_matrix.at.y * cosine;
    float rightZ = a_matrix.right.z;
    a_matrix.right.z = a_matrix.right.z * cosine + a_matrix.at.z * -sine;
    a_matrix.at.z = rightZ * sine + a_matrix.at.z * cosine;
}

inline void TurnAboutZ(RwMatrixTag& a_matrix, float a_angle) {
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    float rightX = a_matrix.right.x;
    a_matrix.right.x = a_matrix.right.x * cosine + a_matrix.up.x * sine;
    a_matrix.up.x = rightX * -sine + a_matrix.up.x * cosine;
    float rightY = a_matrix.right.y;
    a_matrix.right.y = a_matrix.right.y * cosine + a_matrix.up.y * sine;
    a_matrix.up.y = rightY * -sine + a_matrix.up.y * cosine;
    float rightZ = a_matrix.right.z;
    a_matrix.right.z = a_matrix.right.z * cosine + a_matrix.up.z * sine;
    a_matrix.up.z = rightZ * -sine + a_matrix.up.z * cosine;
}

// Moves the matrix, leaving its axes
inline void SetMatrixPos(RwMatrixTag& a_matrix, const Vector3& a_position) {
    a_matrix.pos.x = a_position.x;
    a_matrix.pos.y = a_position.y;
    a_matrix.pos.z = a_position.z;
}

// Turn the matrix about its own x, y or z axis, the angle in degrees
inline void TurnDegreesAboutX(RwMatrixTag& a_matrix, float a_degrees) {
    float angle = 0.017453292f * a_degrees;
    float sine = sinf(angle);
    float cosine = cosf(angle);
    float upX = a_matrix.up.x;
    a_matrix.up.x = a_matrix.up.x * cosine + a_matrix.at.x * sine;
    a_matrix.at.x = upX * -sine + a_matrix.at.x * cosine;
    float upY = a_matrix.up.y;
    a_matrix.up.y = a_matrix.up.y * cosine + a_matrix.at.y * sine;
    a_matrix.at.y = upY * -sine + a_matrix.at.y * cosine;
    float upZ = a_matrix.up.z;
    a_matrix.up.z = a_matrix.up.z * cosine + a_matrix.at.z * sine;
    a_matrix.at.z = upZ * -sine + a_matrix.at.z * cosine;
}

inline void TurnDegreesAboutY(RwMatrixTag& a_matrix, float a_degrees) {
    float angle = 0.017453292f * a_degrees;
    float sine = sinf(angle);
    float cosine = cosf(angle);
    float rightX = a_matrix.right.x;
    a_matrix.right.x = a_matrix.right.x * cosine + a_matrix.at.x * -sine;
    a_matrix.at.x = rightX * sine + a_matrix.at.x * cosine;
    float rightY = a_matrix.right.y;
    a_matrix.right.y = a_matrix.right.y * cosine + a_matrix.at.y * -sine;
    a_matrix.at.y = rightY * sine + a_matrix.at.y * cosine;
    float rightZ = a_matrix.right.z;
    a_matrix.right.z = a_matrix.right.z * cosine + a_matrix.at.z * -sine;
    a_matrix.at.z = rightZ * sine + a_matrix.at.z * cosine;
}

inline void TurnDegreesAboutZ(RwMatrixTag& a_matrix, float a_degrees) {
    float angle = 0.017453292f * a_degrees;
    float sine = sinf(angle);
    float cosine = cosf(angle);
    float rightX = a_matrix.right.x;
    a_matrix.right.x = a_matrix.right.x * cosine + a_matrix.up.x * sine;
    a_matrix.up.x = rightX * -sine + a_matrix.up.x * cosine;
    float rightY = a_matrix.right.y;
    a_matrix.right.y = a_matrix.right.y * cosine + a_matrix.up.y * sine;
    a_matrix.up.y = rightY * -sine + a_matrix.up.y * cosine;
    float rightZ = a_matrix.right.z;
    a_matrix.right.z = a_matrix.right.z * cosine + a_matrix.up.z * sine;
    a_matrix.up.z = rightZ * -sine + a_matrix.up.z * cosine;
}

// Turns the whole matrix, position and all, about the world's y axis
inline void RotateAboutY(RwMatrixTag* a_matrix, float a_angle) {
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    TurnRowAboutY(a_matrix->right, sine, cosine);
    TurnRowAboutY(a_matrix->up, sine, cosine);
    TurnRowAboutY(a_matrix->at, sine, cosine);
    TurnRowAboutY(a_matrix->pos, sine, cosine);
}

// a_point, given in a_matrix's space, in the world's
template <class Point>
inline void SetTransformed(Vector3& a_out, const RwMatrixTag& a_matrix, const Point& a_point) {
    a_out.x = a_matrix.pos.x + (a_point.x * a_matrix.right.x + a_point.y * a_matrix.up.x + a_point.z * a_matrix.at.x);
    a_out.y = a_matrix.pos.y + (a_point.x * a_matrix.right.y + a_point.y * a_matrix.up.y + a_point.z * a_matrix.at.y);
    a_out.z = a_matrix.pos.z + (a_point.x * a_matrix.right.z + a_point.y * a_matrix.up.z + a_point.z * a_matrix.at.z);
}

#endif
