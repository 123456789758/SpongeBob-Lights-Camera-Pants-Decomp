#ifndef GAME_ROPECLIMBER_H
#define GAME_ROPECLIMBER_H

// The file name is made up (the original's isn't known).
// RopeClimber, the climber on IThink_ClimbRope's rope: its distance down it and its swing. The
// names are made up (some after the script functions).
// A leftover: no level places a HangingRope.

#include "engine/EngineTypes.h"

class IThink_ClimbRope;

class RopeClimber {
public:
    RopeClimber(IThink_ClimbRope* a_owner);

    // Moves and swings with the stick
    void Update(float a_dt);
    // Which way the rope hangs; a_lateral adds the sideways push
    Vector3 GetDirection(bool a_lateral) const;

    void SetClimbSpeed(float a_speed);
    void SetSwingDrag(float a_drag);
    void SetSwingFriction(float a_friction);
    void SetAnchor(const Vector3* a_anchor);
    void SetGravity(const Vector3* a_gravity);
    void SetMinDistance(float a_distance);
    void SetMaxDistance(float a_distance);
    float GetDistance() const;
    void SetDistance(float a_distance);
    // Since the last step
    float GetMoved() const;
    float GetSideInput() const;
    // Moves it along the rope at a_speed (easing off) for a_duration
    void KnockClimber(float a_duration, float a_speed);
    bool IsClimberKnocked() const;
    // 1, -1 or 0
    int GetSwingDirection() const;
    float GetRotationAngle() const;
    void SetAngularVelocity(float a_velocity);

    /* 0x00 */ IThink_ClimbRope* m_part;
    /* 0x04 */ float m_climbSpeed;
    /* 0x08 */ float m_swingDrag;
    /* 0x0C */ float m_swingFriction;
    /* 0x10 */ Vector3 m_anchor;
    /* 0x1C */ Vector3 m_gravity;
    /* 0x28 */ float m_minDistance;
    /* 0x2C */ float m_maxDistance;
    /* 0x30 */ float m_distance;
    /* 0x34 */ float m_lastDistance;
    /* 0x38 */ float m_angle;
    /* 0x3C */ float m_lastAngle;
    /* 0x40 */ float m_angularVelocity;
    /* 0x44 */ Vector3 m_lastEnd;
    /* 0x50 */ float m_sidePush;
    /* 0x54 */ float m_sideInput;
    /* 0x58 */ bool m_isKnocked;
    /* 0x5C */ float m_knockDuration;
    /* 0x60 */ float m_knockTime;
    /* 0x64 */ float m_knockSpeed;
};

#endif
