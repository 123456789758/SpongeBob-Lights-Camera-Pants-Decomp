// The file name is made up (the original's isn't known).
// RopeClimber, the climber on IThink_ClimbRope's rope: the stick moves it along the rope and pushes
// it sideways, and it swings as a damped pendulum. The names are made up.
// A leftover: no level places a HangingRope.
#include "game/objects/RopeClimber.h"
#include "game/objects/IThink_ClimbRope.h"
#include "game/objects/HangingRope.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/util/Clock.h"
#include "engine/math/Origin.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/VectorSet.h"
#include <math.h>

float g_minRopeSwingAngle = -1.5707964f;
float g_maxRopeSwingAngle = 1.5707964f;

// This unit has its own copy
inline Vector3::Vector3() {}

// 0x800C4A4C
RopeClimber::RopeClimber(IThink_ClimbRope* a_owner) {
    m_climbSpeed = 0.0f;
    m_swingDrag = 0.0f;
    m_swingFriction = 0.0f;
    m_anchor = g_origin;
    m_gravity = g_origin;
    m_minDistance = 0.0f;
    m_maxDistance = 0.0f;
    m_distance = 0.0f;
    m_lastDistance = 0.0f;
    m_angle = 0.0f;
    m_lastAngle = 0.0f;
    m_angularVelocity = 0.0f;
    m_lastEnd = g_origin;
    m_sidePush = 0.0f;
    m_sideInput = 0.0f;
    m_isKnocked = false;
    m_knockDuration = 0.0f;
    m_knockTime = 0.0f;
    m_knockSpeed = 0.0f;
    m_part = a_owner;
}

// 0x800C4AE8
void RopeClimber::Update(float a_dt) {
    HangingRope* rope = static_cast<HangingRope*>(m_part->IComponent::m_owner);
    m_sidePush = 0.0f;
    m_sideInput = 0.0f;
    if (!m_isKnocked) {
        float stickX = g_zeroVector2f.x;
        float stickY = g_zeroVector2f.y;
        Gamepad* pad = 0;
        if (!rope->m_isControllerLocked) {
            pad = g_input->GetPad(rope->m_controller, INPUT_GAME);
        }
        if (pad != 0) {
            int padX = pad->GetAxis(4);
            if (padX != 0) {
                stickX = padX / 127.0f;
            }
            int padY = pad->GetAxis(5);
            if (padY != 0) {
                stickY = padY / 127.0f;
            }
        } else {
            stickX = rope->m_inputX;
            stickY = rope->m_inputY;
        }
        if (stickX != 0.0f) {
            m_sidePush = -(0.1f * m_distance * stickX - m_sidePush);
            m_sideInput = stickX;
        }
        if (stickY != 0.0f) {
            m_lastDistance = m_distance;
            m_distance = a_dt * (m_climbSpeed * stickY) + m_distance;
            m_distance = Clamp(m_distance, m_minDistance, m_maxDistance);
        }
        rope->m_inputX = g_zeroVector2f.x;
        rope->m_inputY = g_zeroVector2f.y;
    } else {
        if (m_knockTime >= m_knockDuration) {
            m_isKnocked = false;
        } else {
            m_distance = a_dt * (m_knockSpeed * (float)cos(1.5707964f * (m_knockTime / m_knockDuration))) + m_distance;
            if (m_distance <= m_minDistance || m_distance >= m_maxDistance) {
                m_isKnocked = false;
            }
            m_distance = Clamp(m_distance, m_minDistance, m_maxDistance);
        }
        m_knockTime += a_dt;
    }
    Vector3 swing = GetDirection(true);
    float push = m_gravity.y * Dot(swing, Vector3(1.0f, 0.0f, 0.0f));
    m_angularVelocity = push * a_dt + m_angularVelocity;
    if (m_angularVelocity > 0.0f) {
        m_angularVelocity = -(m_swingFriction * a_dt - m_angularVelocity);
        if (m_angularVelocity < 0.0f) {
            m_angularVelocity = 0.0f;
        }
    } else if (m_angularVelocity < 0.0f) {
        m_angularVelocity = m_swingFriction * a_dt + m_angularVelocity;
        if (m_angularVelocity > 0.0f) {
            m_angularVelocity = 0.0f;
        }
    }
    Vector3 hang = GetDirection(false) * m_distance;
    Vector3 end;
    SetDifference(end, m_anchor, hang);
    float dist = sqrtf((end - m_lastEnd).LengthSquared());
    m_lastEnd = end;
    if (dist > 0.0f && a_dt > 0.0f) {
        float factor = 1.0f - dist / a_dt / m_swingDrag;
        if (factor < 0.0f) {
            factor = 1.0f;
        }
        m_angularVelocity = m_angularVelocity * factor;
    }
    m_lastAngle = m_angle;
    m_angle = m_angularVelocity * a_dt + m_angle;
    m_angle = Clamp(m_angle, g_minRopeSwingAngle, g_maxRopeSwingAngle);
}

// 0x800C4FEC
void RopeClimber::SetClimbSpeed(float a_speed) {
    m_climbSpeed = a_speed;
}

// 0x800C4FF4
void RopeClimber::SetSwingDrag(float a_drag) {
    m_swingDrag = a_drag;
}

// 0x800C4FFC
void RopeClimber::SetSwingFriction(float a_friction) {
    m_swingFriction = a_friction;
}

// 0x800C5004
void RopeClimber::SetAnchor(const Vector3* a_anchor) {
    m_anchor = *a_anchor;
}

// 0x800C5020
void RopeClimber::SetGravity(const Vector3* a_gravity) {
    m_gravity = *a_gravity;
}

// 0x800C503C
void RopeClimber::SetMinDistance(float a_distance) {
    m_minDistance = a_distance;
    m_lastDistance = m_distance = Clamp(m_distance, m_minDistance, m_maxDistance);
}

// 0x800C5074
void RopeClimber::SetMaxDistance(float a_distance) {
    m_maxDistance = a_distance;
    m_lastDistance = m_distance = Clamp(m_distance, m_minDistance, m_maxDistance);
}

// 0x800C50AC
float RopeClimber::GetDistance() const {
    return m_distance;
}

// 0x800C50B4
void RopeClimber::SetDistance(float a_distance) {
    m_distance = a_distance;
    m_lastDistance = m_distance = Clamp(m_distance, m_minDistance, m_maxDistance);
}

// 0x800C50EC
float RopeClimber::GetMoved() const {
    return m_distance - m_lastDistance;
}

// 0x800C50FC
Vector3 RopeClimber::GetDirection(bool a_lateral) const {
    Vector3 dir = g_origin;
    if (m_distance > 0.001f) {
        float dirX = m_distance * -sinf(m_angle);
        float dirY = m_distance * -cosf(m_angle);
        if (a_lateral) {
            dirX += m_sidePush * -sinf(1.507f + m_angle);
            dirY += m_sidePush * -cosf(1.507f + m_angle);
        }
        Vector3 hanging(dirX, dirY, 0.0f);
        dir = Normalized(hanging * -1.0f);
    }
    return dir;
}

// 0x800C5320
float RopeClimber::GetSideInput() const {
    return m_sideInput;
}

// 0x800C5328
void RopeClimber::KnockClimber(float a_duration, float a_speed) {
    m_isKnocked = true;
    m_knockDuration = a_duration;
    m_knockTime = 0.0f;
    m_knockSpeed = a_speed;
}

// 0x800C5344
bool RopeClimber::IsClimberKnocked() const {
    return m_isKnocked;
}

// 0x800C534C
int RopeClimber::GetSwingDirection() const {
    if (m_angle > m_lastAngle) {
        return 1;
    }
    if (m_angle < m_lastAngle) {
        return -1;
    }
    return 0;
}

// 0x800C5378
float RopeClimber::GetRotationAngle() const {
    return m_angle;
}

// 0x800C5380
void RopeClimber::SetAngularVelocity(float a_velocity) {
    m_angularVelocity = a_velocity;
}
