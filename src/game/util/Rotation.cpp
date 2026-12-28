// The file name is made up (the original's isn't known).
// Rotation helpers: a spinner that turns a matrix about an axis, getting up to speed over a set
// time, and turning a matrix a step at a time towards a direction, in space or about Y. The names
// are made up.
#include "game/util/Rotation.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/Quaternion.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>

// 0x801B81FC
SpinRotator::SpinRotator(const Vector3& a_axis, float a_rampTime, float a_speed)
    : m_axis(a_axis) {
    m_speed = a_speed;
    m_time = 0.0f;
    m_rampTime = a_rampTime;
}

// 0x801B8228
void SpinRotator::Restart() {
    m_time = 0.0f;
}

// 0x801B8234
void SpinRotator::Update(float a_dt, RwMatrixTag* a_matrix, const float* a_speed) {
    m_time += a_dt;
    float scale = 1.0f;
    if (m_rampTime > 0.0f && m_time < m_rampTime) {
        scale = Lesser(1.0f, m_time / m_rampTime);
    }
    if (a_speed != 0) {
        m_speed = *a_speed;
    }
    RtQuat rotation;
    QuatFromAxisAngle(&rotation, reinterpret_cast<const RwV3d*>(&m_axis), scale * (a_dt * m_speed), 1);
    MatrixPreRotate(a_matrix, &rotation);
}

// 0x801B82DC
bool TurnTowards(RwMatrixTag* a_matrix, Vector3* a_from, const Vector3* a_to,
                 const Vector3* a_axis, float a_step) {
    Normalize(const_cast<Vector3*>(a_to));
    Normalize(a_from);
    // Opposite ways: go round by way of the axis
    if (Dot(*a_from, *a_to) < -0.95f) {
        *const_cast<Vector3*>(a_to) = Cross(*a_from, *a_axis);
    }
    float angle = acosf(Clamp(Dot(*a_from, *a_to), -1.0f, 1.0f));
    if (angle > 0.000001f) {
        bool done = false;
        RtQuat rotation;
        QuatFromTo(&rotation, reinterpret_cast<const RwV3d*>(a_from), reinterpret_cast<const RwV3d*>(a_to));
        float fraction = a_step / angle;
        if (fraction >= 1.0f || fraction < 0.0f) {
            fraction = 1.0f;
            done = true;
        }
        RtQuat identity;
        identity.imag.x = identity.imag.y = identity.imag.z = 0.0f;
        identity.real = 1.0f;
        QuatSlerp(&rotation, &identity, &rotation, fraction);
        Vector3 pos(a_matrix->pos);
        MatrixRotate(a_matrix, &rotation);
        a_matrix->pos.x = pos.x;
        a_matrix->pos.y = pos.y;
        a_matrix->pos.z = pos.z;
        return done;
    }
    return true;
}

// The angle about Y from a_from to a_to; a_turn is a_step with its sign
static inline float AngleToAboutY(const Vector3& a_from, const Vector3& a_to, float a_step, float& a_turn) {
    a_turn = a_step;
    float angle = GetTurnAngle2D(a_from.x, a_from.z, a_to.x, a_to.z);
    if (angle < 0.0f) {
        a_turn = -a_turn;
    }
    return angle;
}

// 0x801B8720
bool TurnTowardsAboutY(RwMatrixTag* a_matrix, const Vector3* a_direction, float a_step) {
    float turn;
    float angle = AngleToAboutY(a_matrix->at, *a_direction, fabsf(a_step), turn);
    bool done = false;
    if (turn < -fabsf(angle)) {
        turn = -fabsf(angle);
        done = true;
    } else if (turn > fabsf(angle)) {
        done = true;
        turn = fabsf(angle);
    }
    turn = -turn;
    Vector3 pos(a_matrix->pos);
    RotateAboutY(a_matrix, turn);
    a_matrix->pos.x = pos.x;
    a_matrix->pos.y = pos.y;
    a_matrix->pos.z = pos.z;
    return done;
}
