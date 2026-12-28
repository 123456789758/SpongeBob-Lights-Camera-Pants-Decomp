#ifndef GAME_IMOVEFLY_H
#define GAME_IMOVEFLY_H

// The file name is made up (the original's isn't known).
// IMoveFly, the flying movement part (kind 5): it flies to a target, turning to face it and keeping
// its up direction. The names are made up (after the IMoveFly script functions).

#include "engine/objects/parts/IMove.h"
#include "engine/objects/GameObject.h"
#include "game/util/RenderMatrix.h"

class gmMachine;

class IMoveFly : public IMove {
public:
    IMoveFly();
    // 0x800DF1F8
    virtual ~IMoveFly() {}
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x800DF1B8
    // The kind
    virtual int GetType() { return 5; }
    // 0x800DF1C0
    virtual Vector3* GetTarget() { return &m_target; }
    // 0x800DF194
    virtual void SetTarget(const Vector3* a_target) {
        m_target = *a_target;
    }
    // 0x800DF1C8
    // Top speed, acceleration, deceleration and speed
    virtual float GetTopSpeed() { return m_topSpeed; }
    // 0x800DF18C
    virtual void SetTopSpeed(float a_speed) { m_topSpeed = a_speed; }
    // 0x800DF1D0
    virtual float GetAcceleration() { return m_acceleration; }
    // 0x800DC060
    virtual void SetAcceleration(float a_acceleration) { m_acceleration = a_acceleration; }
    // 0x800DF1D8
    virtual float GetDeceleration() { return m_deceleration; }
    // 0x800DF184
    virtual void SetDeceleration(float a_deceleration) { m_deceleration = a_deceleration; }
    // 0x800DF1E0
    virtual float GetSpeed() { return m_speed; }
    // 0x800DF1B0
    virtual void SetSpeed(float a_speed) { m_speed = a_speed; }
    // 0x800DF1E8
    // Turn speed, in degrees a second
    virtual float GetTurnSpeed() { return 57.295776f * m_turnSpeed; }
    // 0x800DF174
    virtual void SetTurnSpeed(float a_degrees) { m_turnSpeed = 0.017453292f * a_degrees; }

    // Moves it by a_offset on the next update
    void MoveBy(const Vector3& a_offset) {
        m_hasMoveBy = true;
        m_moveBy.x += a_offset.x;
        m_moveBy.y += a_offset.y;
        m_moveBy.z += a_offset.z;
    }

    void TurnToTarget(float a_dt);
    // Rotates it by the turn from one direction to another, at most a_maxAngle; true once done
    bool RotateTowards(Vector3 a_from, Vector3 a_to, float a_maxAngle);
    // Also sends "DONE" on arrival
    void UpdateSpeed(float a_dt);
    void MoveForward(float a_dt);
    // Squares up the matrix every 5 seconds and applies it
    void ApplyMatrix(float a_dt);
    // Also sends "STUCK" if it can't move
    void UpdateActualVelocity(float a_dt);

    /* 0x80 */ RenderMatrix m_matrix;  // the frame's, during Update
    /* 0xC0 */ Vector3 m_target;
    /* 0xCC */ float m_speed;
    /* 0xD0 */ float m_topSpeed;
    /* 0xD4 */ float m_acceleration;
    /* 0xD8 */ float m_deceleration;
    /* 0xDC */ float m_turnSpeed;  // radians a second
    /* 0xE0 */ float m_upTurnSpeed;        // how fast its up direction turns
    /* 0xE4 */ float m_turnRadiusScale;
    /* 0xE8 */ Vector3 m_upVector;  // the up direction it keeps
    /* 0xF4 */ float m_squareUpTime;
    /* 0xF8 */ Vector3 m_actualVelocity;
    /* 0x104 */ float m_lastDt;
    /* 0x108 */ Vector3 m_moveBy;  // the offset MoveBy adds up
    /* 0x114 */ bool m_hasMoveBy;     // whether there is one
};

// Creates an IMoveFly from its data
IMove* CreateIMoveFly(GameObject* a_object, PartData* a_data);
void BindIMoveFlyLib(gmMachine* a_machine, int a_type);

#endif
