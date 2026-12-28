#ifndef ENGINE_TRANSFORM_H
#define ENGINE_TRANSFORM_H

// The file name is made up (the original's isn't known).
// The transform matrix and placing points by it. The names are made up; unknown things keep their
// address names.

#include "engine/EngineTypes.h"
#include "engine/math/RwMatrix.h"

// A 4x4 transform, 16-byte aligned: rows right, up, at and position, each followed by a word (the
// first one flags)
struct Transform {
    // Makes this the identity, a column at a time
    void SetIdentity() {
        m_right.x = 1.0f;
        m_up.x = 0.0f;
        m_at.x = 0.0f;
        m_pos.x = 0.0f;
        m_right.y = 0.0f;
        m_up.y = 1.0f;
        m_at.y = 0.0f;
        m_pos.y = 0.0f;
        m_right.z = 0.0f;
        m_up.z = 0.0f;
        m_at.z = 1.0f;
        m_pos.z = 0.0f;
        m_flags = 0;
        m_pad1 = 0;
        m_pad2 = 0;
        m_pad3 = 0;
    }
    /* 0x00 */ Vector3Inline m_right;
    /* 0x0C */ int m_flags;  // MATRIX_ flags
    /* 0x10 */ Vector3Inline m_up;
    /* 0x1C */ int m_pad1;
    /* 0x20 */ Vector3Inline m_at;
    /* 0x2C */ int m_pad2;
    /* 0x30 */ Vector3Inline m_pos;
    /* 0x3C */ int m_pad3;
} __attribute__((aligned(16)));

// Inverts a transform (MatrixUtil.cpp)
void TransformInvert(Transform* a_out, const Transform* a_in);

// a_point placed by a_transform
inline void TransformPoint(Vector3* a_out, const Vector3* a_point, const Transform* a_transform) {
    a_out->x = a_point->x * a_transform->m_right.x + a_point->y * a_transform->m_up.x +
               a_point->z * a_transform->m_at.x + a_transform->m_pos.x;
    a_out->y = a_point->x * a_transform->m_right.y + a_point->y * a_transform->m_up.y +
               a_point->z * a_transform->m_at.y + a_transform->m_pos.y;
    a_out->z = a_point->x * a_transform->m_right.z + a_point->y * a_transform->m_up.z +
               a_point->z * a_transform->m_at.z + a_transform->m_pos.z;
}

// a_vector turned by a_transform
inline void RotateVector(Vector3Inline* a_vector, const Transform* a_transform) {
    float newX = a_vector->x * a_transform->m_right.x + a_vector->y * a_transform->m_up.x +
                 a_vector->z * a_transform->m_at.x;
    float newY = a_vector->x * a_transform->m_right.y + a_vector->y * a_transform->m_up.y +
                 a_vector->z * a_transform->m_at.y;
    float newZ = a_vector->x * a_transform->m_right.z + a_vector->y * a_transform->m_up.z +
                 a_vector->z * a_transform->m_at.z;
    a_vector->x = newX;
    a_vector->y = newY;
    a_vector->z = newZ;
}

// a_vector placed by a_transform
inline void TransformInPlace(Vector3Inline* a_vector, const Transform* a_transform) {
    float newX = a_vector->x * a_transform->m_right.x + a_vector->y * a_transform->m_up.x +
                 a_vector->z * a_transform->m_at.x + a_transform->m_pos.x;
    float newY = a_vector->x * a_transform->m_right.y + a_vector->y * a_transform->m_up.y +
                 a_vector->z * a_transform->m_at.y + a_transform->m_pos.y;
    float newZ = a_vector->x * a_transform->m_right.z + a_vector->y * a_transform->m_up.z +
                 a_vector->z * a_transform->m_at.z + a_transform->m_pos.z;
    a_vector->x = newX;
    a_vector->y = newY;
    a_vector->z = newZ;
}

// a_vector turned by a_transform
inline void RotateVector(Vector3* a_vector, const Transform* a_transform) {
    float newX = a_vector->x * a_transform->m_right.x + a_vector->y * a_transform->m_up.x +
                 a_vector->z * a_transform->m_at.x;
    float newY = a_vector->x * a_transform->m_right.y + a_vector->y * a_transform->m_up.y +
                 a_vector->z * a_transform->m_at.y;
    float newZ = a_vector->x * a_transform->m_right.z + a_vector->y * a_transform->m_up.z +
                 a_vector->z * a_transform->m_at.z;
    a_vector->x = newX;
    a_vector->y = newY;
    a_vector->z = newZ;
}

// a_vector placed by a_transform
inline void TransformInPlace(Vector3* a_vector, const Transform* a_transform) {
    float newX = a_vector->x * a_transform->m_right.x + a_vector->y * a_transform->m_up.x +
                 a_vector->z * a_transform->m_at.x + a_transform->m_pos.x;
    float newY = a_vector->x * a_transform->m_right.y + a_vector->y * a_transform->m_up.y +
                 a_vector->z * a_transform->m_at.y + a_transform->m_pos.y;
    float newZ = a_vector->x * a_transform->m_right.z + a_vector->y * a_transform->m_up.z +
                 a_vector->z * a_transform->m_at.z + a_transform->m_pos.z;
    a_vector->x = newX;
    a_vector->y = newY;
    a_vector->z = newZ;
}

#endif
