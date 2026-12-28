#ifndef ENGINE_IMOVESPLINE_H
#define ENGINE_IMOVESPLINE_H

#include "engine/objects/parts/IMoveFrame.h"

// The file name is made up (the original's isn't known).
// The movement part that follows a path (IMoveSpline.cpp). The names are made up; unknown things
// keep their address names.

class Spline;

// The movement part that follows a path (kind 4)
class IMoveSpline : public IMove {
public:
    IMoveSpline();
    // 0x80041F20
    virtual ~IMoveSpline() {}
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x80041EF0
    virtual int GetType() { return 4; }
    // Also keeps the object's scale
    virtual void SetOwner(GameObject* a_object);
    // 0x80041EB8
    // Sets the path's name
    virtual void SetSpline(const char* a_name) {
        m_splineName = a_name;
        m_spline.m_value = 0;
    }
    // 0x80041EF8
    // Speed
    virtual float GetSpeed() { return m_speed; }
    // 0x80041EA0
    virtual void SetSpeed(float a_speed) { m_speed = a_speed; }
    // 0x80041F00
    // Whether it's going somewhere (rather than running along)
    virtual bool IsGoing() { return m_isGoing; }
    // 0x80041EA8
    virtual void SetGoing(bool a_isGoing) { m_isGoing = a_isGoing; }
    // 0x80041F08
    // Its place on the path: a point's index plus the fraction to the next
    virtual float GetSplinePosition() { return m_splinePosition; }
    // 0x80041EB0
    virtual void SetSplinePosition(float a_place) { m_splinePosition = a_place; }
    // 0x80041F10
    virtual float GetTargetPosition() { return m_targetPosition; }
    // 0x80041F18
    virtual void SetTargetPosition(float a_place) { m_targetPosition = a_place; }
    // 0x80041E98
    // How long it waits at the ends
    virtual void SetWaitTime(float a_time) { m_waitTime = a_time; }
    // 0x80041E90
    virtual void SetEase(float a_ease) { m_ease = a_ease; }
    // 0x80041E88
    virtual void SetTurnsWithPath(bool a_turnsWithPath) { m_turnsWithPath = a_turnsWithPath; }
    // 0x80041E6C
    // Radians, turned by while following the path
    virtual void SetAngles(const RwV3d* a_angles) { m_angles = *a_angles; }

    // The path, looked up by name the first time
    Spline* GetSpline();

    /* 0x80 */ String m_splineName;
    /* 0x84 */ GameObjectHandle m_spline;
    /* 0x88 */ float m_ease;
    /* 0x8C */ float m_waitTime;
    /* 0x90 */ float m_waitLeft;
    /* 0x94 */ bool m_turnsWithPath;
    /* 0x98 */ RwV3d m_angles;
    /* 0xA4 */ Vector3 m_scale;  // the object's
    /* 0xB0 */ bool m_isGoing;
    /* 0xB1 */ bool m_hasSignalledDone;
    /* 0xB4 */ float m_splinePosition;
    /* 0xB8 */ float m_targetPosition;
    /* 0xBC */ float m_speed;  // top speed
    /* 0xC0 */ float m_acceleration;
    /* 0xC4 */ float m_deceleration;
    /* 0xC8 */ float m_currentSpeed;
};

#endif
