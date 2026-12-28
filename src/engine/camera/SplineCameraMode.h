#ifndef ENGINE_SPLINECAMERAMODE_H
#define ENGINE_SPLINECAMERAMODE_H

#include "engine/camera/DollyCameraMode.h"

// The file name is made up (the original's isn't known).
// The camera's path mode (SplineCameraMode.cpp): the camera rides along a path, sliding along it to
// keep the objects it tracks at a distance, or as the right stick pushes it. The property names are
// real (strings); the other names are made up.

// What a path mode is made from
struct SplineCameraData {
    /* 0x00 */ int m_mode;
    // The path's name
    /* 0x04 */ const char* m_splineName;
    // The distance it keeps from the objects, and the least and most
    /* 0x08 */ float m_wantDistance;
    /* 0x0C */ float m_minDistance;
    /* 0x10 */ float m_maxDistance;
    // How long it takes to catch the objects up, and how fast it slides
    /* 0x14 */ float m_targetLerpTime;
    /* 0x18 */ float m_slideSpeed;
};

class SplineCameraMode : public CameraMode {
public:
    SplineCameraMode() : m_splineName() {
        m_wantDistance = 3.0f;
        m_minDistance = 1.0f;
        m_maxDistance = 4.0f;
        m_slideVelocity = 0.0f;
        m_targetLerpTime = 0.1f;
        m_slideSpeed = 5.0f;
    }
    // 0x80054110
    virtual ~SplineCameraMode() {}
    // Sets the distance it keeps from the objects, and the least and most
    void SetDistances(float a_want, float a_min, float a_max) {
        m_wantDistance = a_want;
        m_minDistance = a_min;
        m_maxDistance = a_max;
    }
    virtual void Update(float a_dt);
    // Sets a property ("Spline", "SetSplineSmooth", the distances, "TargetLerpTime" or
    // "SlideSpeed") from text
    virtual int SetProperty(const char* a_name, const char* a_value);

    // The path's name, and the path
    /* 0x74 */ String m_splineName;
    /* 0x78 */ GameObjectHandle m_spline;
    // Where on the path it is
    /* 0x7C */ float m_splinePosition;
    // The distance it keeps from the objects, and the least and most
    /* 0x80 */ float m_wantDistance;
    /* 0x84 */ float m_minDistance;
    /* 0x88 */ float m_maxDistance;
    // How fast it's sliding along the path, how long it takes to catch the objects up, and how
    // fast it slides
    /* 0x8C */ float m_slideVelocity;
    /* 0x90 */ float m_targetLerpTime;
    /* 0x94 */ float m_slideSpeed;
};

CameraMode* CreateSplineCameraMode(Camera* a_camera, PartData* a_data);

#endif
