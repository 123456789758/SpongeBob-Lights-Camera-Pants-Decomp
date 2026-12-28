#ifndef GAME_RENDERMATRIX_H
#define GAME_RENDERMATRIX_H

#include "engine/objects/GameObject.h"

// The file name is made up (the original's isn't known).
// The game's matrix: RenderWare's as a class, with ways of setting it. The names are made up.

// A matrix (or a copy of the renderer's)
struct RenderMatrix {
    RenderMatrix() { m_matrix.flags = 0; }
    // One that scales by a_scale
    RenderMatrix(float a_scale) {
        Set(a_scale, 0.0f, 0.0f, 0.0f, 0.0f, a_scale, 0.0f, 0.0f, 0.0f, 0.0f, a_scale, 0.0f);
        SetFlags(0);
    }
    RenderMatrix(const RwMatrixTag& a_matrix) {
        m_matrix.right.x = a_matrix.right.x;
        m_matrix.right.y = a_matrix.right.y;
        m_matrix.right.z = a_matrix.right.z;
        m_matrix.flags = a_matrix.flags;
        m_matrix.up.x = a_matrix.up.x;
        m_matrix.up.y = a_matrix.up.y;
        m_matrix.up.z = a_matrix.up.z;
        m_matrix.pad1 = a_matrix.pad1;
        m_matrix.at.x = a_matrix.at.x;
        m_matrix.at.y = a_matrix.at.y;
        m_matrix.at.z = a_matrix.at.z;
        m_matrix.pad2 = a_matrix.pad2;
        m_matrix.pos.x = a_matrix.pos.x;
        m_matrix.pos.y = a_matrix.pos.y;
        m_matrix.pos.z = a_matrix.pos.z;
        m_matrix.pad3 = a_matrix.pad3;
    }

    // Takes the x of the right, up, at and position rows, then the y, then the z
    void Set(float a_rightX, float a_upX, float a_atX, float a_posX, float a_rightY, float a_upY, float a_atY,
             float a_posY, float a_rightZ, float a_upZ, float a_atZ, float a_posZ) {
        m_matrix.right.x = a_rightX;
        m_matrix.up.x = a_upX;
        m_matrix.at.x = a_atX;
        m_matrix.pos.x = a_posX;
        m_matrix.right.y = a_rightY;
        m_matrix.up.y = a_upY;
        m_matrix.at.y = a_atY;
        m_matrix.pos.y = a_posY;
        m_matrix.right.z = a_rightZ;
        m_matrix.up.z = a_upZ;
        m_matrix.at.z = a_atZ;
        m_matrix.pos.z = a_posZ;
    }
    // Sets the flags and the three padding words
    void SetFlags(int a_flags) {
        m_matrix.flags = a_flags;
        m_matrix.pad1 = a_flags;
        m_matrix.pad2 = a_flags;
        m_matrix.pad3 = a_flags;
    }
    // Sets its position and clears the identity flag
    void SetPosition(const Vector3& a_position) {
        m_matrix.pos.x = a_position.x;
        m_matrix.pos.y = a_position.y;
        m_matrix.pos.z = a_position.z;
        m_matrix.flags &= ~MATRIX_IDENTITY;
    }
    void SetIdentity() {
        Set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        SetFlags(0);
    }

    /* 0x00 */ RwMatrixTag m_matrix;
} __attribute__((aligned(16)));

inline const RenderMatrix& ToRenderMatrix(const RwMatrixTag& a_matrix) {
    return reinterpret_cast<const RenderMatrix&>(a_matrix);
}
// The object's matrix as the game's
inline const RenderMatrix& GetRenderMatrix(const GameObject* a_object) {
    return reinterpret_cast<const RenderMatrix&>(a_object->GetMatrix());
}
// Sets the position; the flags stay
inline void SetPosition(RenderMatrix& a_matrix, const Vector3& a_position) {
    a_matrix.m_matrix.pos.x = a_position.x;
    a_matrix.m_matrix.pos.y = a_position.y;
    a_matrix.m_matrix.pos.z = a_position.z;
}
// Makes a_matrix the object's transform
inline void SetObjectTransform(GameObject* a_object, RenderMatrix& a_matrix) {
    a_matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, &a_matrix.m_matrix, 0);
}

// Sets a_matrix to a turn about the x axis
inline void SetRotationX(RenderMatrix& a_matrix, float a_angle) {
    a_matrix.SetIdentity();
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.m_matrix.up.z = sine;
    a_matrix.m_matrix.up.y = cosine;
    a_matrix.m_matrix.at.z = cosine;
    a_matrix.m_matrix.at.y = -sine;
}

#endif
