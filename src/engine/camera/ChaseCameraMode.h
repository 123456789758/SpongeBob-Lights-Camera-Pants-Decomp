#ifndef ENGINE_CHASECAMERAMODE_H
#define ENGINE_CHASECAMERAMODE_H

#include "engine/camera/SplineCameraMode.h"

// The file name is made up (the original's isn't known).
// The camera's chase mode (ChaseCameraMode.cpp): it stays behind the object it tracks, the way the
// object faces, backing off as the object speeds up. The names are made up.

// What a chase mode is made from
struct ChaseCameraData {
    /* 0x00 */ int m_mode;
    /* 0x04 */ float m_speedDistance;  // how much the object's speed adds to the distance
    /* 0x08 */ float m_cameraLerpTime;  // how long it takes to catch up
    /* 0x0C */ float m_distance;        // how far behind it stays
    /* 0x10 */ float m_lookHeight;      // how far above the object it looks
    /* 0x14 */ float m_cameraHeight;    // how far above the object it stays
};

class ChaseCameraMode : public CameraMode {
public:
    ChaseCameraMode() {
        m_speedDistance = 0.0f;
        m_cameraLerpTime = 1.0f;
        m_distance = 3.0f;
        m_lookHeight = 1.0f;
        m_cameraHeight = 1.5f;
        m_useCameraFacing = false;
    }
    // 0x80054E54
    virtual ~ChaseCameraMode() {}
    virtual void Update(float a_dt);
    virtual int SetProperty(const char* a_name, const char* a_value);

    // Whether it goes the way the camera faces (not the object)
    /* 0x74 */ bool m_useCameraFacing;
    // How much the object's speed adds to the distance
    /* 0x78 */ float m_speedDistance;
    // How long it takes to catch up
    /* 0x7C */ float m_cameraLerpTime;
    // How far behind it stays
    /* 0x80 */ float m_distance;
    // How far above the object it looks, and how far above it it stays
    /* 0x84 */ float m_lookHeight;
    /* 0x88 */ float m_cameraHeight;
};

CameraMode* CreateChaseCameraMode(Camera* a_camera, PartData* a_data);

#endif
