#ifndef ENGINE_FREECAMERAMODE_H
#define ENGINE_FREECAMERAMODE_H

#include "engine/camera/CameraModeUtil.h"

// The file name is made up (the original's isn't known).
// The camera's free mode (FreeCameraMode.cpp): flown about with the pad's sticks. The names are
// made up.

class FreeCameraMode : public CameraMode {
public:
    FreeCameraMode() {
        m_yaw = 0.0f;
        m_pitch = 0.0f;
    }
    // 0x80052830
    virtual ~FreeCameraMode() {}
    virtual void Update(float a_dt);

    // Which way it faces, and how far it looks up
    /* 0x74 */ float m_yaw;
    /* 0x78 */ float m_pitch;
};

CameraMode* CreateFreeCameraMode(Camera* a_camera, PartData* a_data);

#endif
