#ifndef ENGINE_DOLLYCAMERAMODE_H
#define ENGINE_DOLLYCAMERAMODE_H

#include "engine/camera/FreeCameraMode.h"

// The file name is made up (the original's isn't known).
// The camera's track mode (DollyCameraMode.cpp): it slides along its view to keep the objects it
// tracks in front of it, at a set distance or far enough back to fit them all in. The property names
// are real (strings); the other names are made up.

// What a track mode is made from
struct DollyCameraData {
    /* 0x00 */ int m_mode;
    // How long it takes to catch the objects up, how far back it stays, and how far above them it
    // looks
    /* 0x04 */ float m_targetLerpTime;
    /* 0x08 */ float m_distance;
    /* 0x0C */ float m_heightOffset;
    // How much of the view the objects are to fill (0 or less for a set distance)
    /* 0x10 */ float m_fill;
    // An offset to the camera's position
    /* 0x14 */ Vector3 m_offset;
    // How long the camera takes to catch up
    /* 0x20 */ float m_cameraLerpTime;
};

class DollyCameraMode : public CameraMode {
public:
    DollyCameraMode() {
        m_targetLerpTime = 1.0f;
        m_cameraLerpTime = 0.0f;
        m_distance = -1.0f;
        m_heightOffset = 0.0f;
        m_direction.x = 1.0f;
        m_direction.y = 0.0f;
        m_direction.z = 0.0f;
        m_planeDistance = 0.0f;
        m_fill = -1.0f;
        m_offset.z = 0.0f;
        m_offset.y = 0.0f;
        m_offset.x = 0.0f;
    }
    // 0x80053358
    virtual ~DollyCameraMode() {}
    virtual void Update(float a_dt);
    // Sets a property ("TargetLerpTime" or "TargetDistance") from text
    virtual int SetProperty(const char* a_name, const char* a_value);

    // The way it looks, and how far along that its plane is
    /* 0x74 */ Vector3 m_direction;
    /* 0x80 */ float m_planeDistance;
    // As in DollyCameraData
    /* 0x84 */ float m_targetLerpTime;
    /* 0x88 */ float m_distance;
    /* 0x8C */ float m_heightOffset;
    /* 0x90 */ float m_fill;
    /* 0x94 */ Vector3 m_offset;
    /* 0xA0 */ float m_cameraLerpTime;
};

CameraMode* CreateDollyCameraMode(Camera* a_camera, PartData* a_data);

#endif
