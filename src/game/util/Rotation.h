#ifndef GAME_ROTATION_H
#define GAME_ROTATION_H

#include "types.h"
#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/math/MatrixUtil.h"

// The file name is made up (the original's isn't known).
// Rotation helpers (Rotation.cpp): a spinner that gets up to speed, and turning a matrix
// towards a direction a step at a time. The names are made up.

// Spins a matrix about an axis
struct SpinRotator {
    SpinRotator(const Vector3& a_axis, float a_rampTime, float a_speed);
    // Starts getting up to speed again
    void Restart();
    // Turns the matrix on by a_dt, at *a_speed from now on if it's given
    void Update(float a_dt, RwMatrixTag* a_matrix, const float* a_speed);

    /* 0x00 */ Vector3 m_axis;
    /* 0x0C */ float m_time;  // the time it has been turning
    /* 0x10 */ float m_speed;
    /* 0x14 */ float m_rampTime;  // the time it takes to get up to speed
};

// Turns the matrix from a_from towards a_to by at most a_step (true once there). Both vectors are
// normalized in place (a_to despite its const); a_axis replaces a_to when they're opposite
bool TurnTowards(RwMatrixTag* a_matrix, Vector3* a_from, const Vector3* a_to,
                 const Vector3* a_axis, float a_step);
// Turns the matrix about Y towards a_direction by up to a_step (true once there)
bool TurnTowardsAboutY(RwMatrixTag* a_matrix, const Vector3* a_direction, float a_step);

#endif
