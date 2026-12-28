#ifndef ENGINE_FOLLOWCAMERAMODE_H
#define ENGINE_FOLLOWCAMERAMODE_H

#include "engine/camera/CameraModeUtil.h"
#include "engine/math/VectorOps.h"
#include "engine/math/MatrixAxes.h"

// The file name is made up (the original's isn't known).
// The camera's follow mode (FollowCameraMode.cpp): it stays behind the object the camera tracks, kept
// out of walls, turned by the right stick, and swung behind the object on a button. The property
// names are real (strings); the other names are made up.

class FollowCameraMode : public CameraMode {
public:
    FollowCameraMode() {
        m_restart = false;
        m_swingDirection = 0;
    }
    // 0x800522B8
    virtual ~FollowCameraMode() {}
    virtual void Update(float a_dt);
    // Sets a property ("dist" or "Reset") from text
    virtual int SetProperty(const char* a_name, const char* a_value);

    // Which way the stick last pushed it into a wall, across and up (-1, 0 or 1)
    /* 0x74 */ signed char m_wallPushX;
    /* 0x75 */ signed char m_wallPushY;
    // Where the object is (smoothed), and where the camera was
    /* 0x78 */ Vector3 m_followed;
    /* 0x84 */ Vector3 m_lastEye;
    // How fast it turns around the object, and moves up and down
    /* 0x90 */ float m_turnSpeed;
    /* 0x94 */ float m_riseSpeed;
    // The distance (as a scale) and the one it moves to
    /* 0x98 */ float m_distanceScale;
    /* 0x9C */ float m_wantedScale;
    // The time since the object last moved up, and since it last hit a wall
    /* 0xA0 */ float m_airTime;
    /* 0xA4 */ float m_clearTime;
    // Which way it swings round when blending (-1 or 1; 0 for not picked yet)
    /* 0xA8 */ int m_swingDirection;
    // Whether it's to start again from behind the object, and whether it's swinging behind it
    /* 0xAC */ bool m_restart;
    /* 0xAD */ bool m_swinging;
};

CameraMode* CreateFollowCameraMode(Camera* a_camera, PartData* a_data);

#endif
