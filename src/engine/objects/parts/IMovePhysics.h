#ifndef ENGINE_IMOVEPHYSICS_H
#define ENGINE_IMOVEPHYSICS_H

#include "engine/objects/parts/IMoveFrame.h"

// The file name is made up (the original's isn't known).
// The physics movement part (IMovePhysics.cpp). The names are made up; unknown things keep their
// address names.

// The physics movement part (kind 1)
class IMovePhysics : public IMove {
public:
    IMovePhysics() {
        m_isSpinning = false;
        m_isLooking = false;
        m_isRotating = false;
        m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
        m_velocityFrom.x = m_velocityFrom.y = m_velocityFrom.z = 0.0f;
        m_velocityBlendLeft = 0.0f;
        m_velocityBlendTime = 0.0f;
        m_isMoving = false;
        m_acceleration.x = m_acceleration.y = m_acceleration.z = 0.0f;
        m_isAccelerating = false;
        m_bounceLoss = 0.1f;
        m_bounces = false;
        m_bounceSpeedLost = 1.0f;
    }
    // 0x800402DC
    virtual ~IMovePhysics() {}
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x800402B0
    virtual int GetType() { return 1; }
    // 0x800402B8
    // Spin
    virtual Vector3 GetSpin() { return m_spin; }
    // Sets the spin (degrees a second), blending in over a_time
    virtual void SetSpin(float a_time, const Vector3* a_spin);
    // Turns it to a rotation (degrees) over a_time
    virtual void SetRotate(float a_time, float a_ease, const Vector3* a_angles);
    // 0x800402D4
    // Velocity
    virtual const Vector3* GetVelocity() { return &m_velocity; }
    // Sets the velocity, blending in over a_time
    virtual void SetVelocity(float a_time, const Vector3* a_velocity);
    virtual void ApplyImpulse(const Vector3* a_impulse);
    // Sets the acceleration
    virtual void SetAcceleration(const Vector3* a_acceleration);
    virtual void SetBounce(float a_bounceLoss, bool a_bounces);
    // Turns it to look at a point over a_time, the pitch kept in a range
    virtual void LookAt(float a_time, float a_ease, float a_minPitch, float a_maxPitch,
                        const Vector3* a_target);

    // Sets the velocity that lands it on a point after a_time
    void Throw(float a_time, const Vector3* a_target);

    /* 0x80 */ Vector3 m_spin;  // radians a second
    /* 0x8C */ Vector3 m_spinFrom;
    /* 0x98 */ float m_spinBlendLeft;
    /* 0x9C */ float m_spinBlendTime;
    /* 0xA0 */ float m_straightenTime;  // time since its axes were squared up
    /* 0xA4 */ RtQuat m_turnFrom;
    /* 0xB4 */ RtQuat m_turnTo;
    /* 0xC4 */ float m_turnTime;
    /* 0xC8 */ float m_turnDuration;
    /* 0xCC */ float m_turnEase;
    /* 0xD0 */ Vector3 m_velocity;
    /* 0xDC */ Vector3 m_velocityFrom;
    /* 0xE8 */ float m_velocityBlendLeft;
    /* 0xEC */ float m_velocityBlendTime;
    /* 0xF0 */ Vector3 m_acceleration;             // acceleration
    /* 0xFC */ float m_bounceLoss;        // part of the speed a bounce takes
    /* 0x100 */ float m_bounceSpeedLost;  // speed a bounce takes on top
    /* 0x104 */ bool m_isMoving;
    /* 0x105 */ bool m_isSpinning;
    /* 0x106 */ bool m_isAccelerating;
    /* 0x107 */ bool m_bounces;
    /* 0x108 */ bool m_isLooking;
    /* 0x109 */ bool m_isRotating;
};

// A quaternion from angles about x, y and z
void QuatFromAngles(float a_angleX, float a_angleY, float a_angleZ, RtQuat* a_quat);
void BindIMovePhysicsLib(gmMachine* a_machine, int a_type);

#endif
