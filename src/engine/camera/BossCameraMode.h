#ifndef ENGINE_BOSSCAMERAMODE_H
#define ENGINE_BOSSCAMERAMODE_H

#include "engine/camera/CameraMode.h"

// The file name is made up (the original's isn't known).
// The camera's boss mode (BossCameraMode.cpp). The names are made up.

// What a boss mode is made from
struct BossCameraData {
    /* 0x00 */ int m_mode;
    // How long the target and the camera take to catch up
    /* 0x04 */ float m_targetLerpTime;
    /* 0x08 */ float m_cameraLerpTime;
    // How far the camera stays from the target, and how high
    /* 0x0C */ float m_targetDistance;
    /* 0x10 */ float m_cameraHeight;
    // How fast it turns towards the boss (degrees a second)
    /* 0x14 */ float m_turnSpeed;
    // The boss's name
    /* 0x18 */ const char* m_bossName;
    // How high above the boss it looks
    /* 0x1C */ float m_bossHeight;
    // How far the stick turns it across (degrees) and how long that takes, and the same up and down
    /* 0x20 */ float m_yawRange;
    /* 0x24 */ float m_yawTime;
    /* 0x28 */ float m_pitchRange;
    /* 0x2C */ float m_pitchTime;
    // Whether the stick's up and down is followed (not added up), and whether it's inverted
    /* 0x30 */ bool m_absolutePitch;
    /* 0x31 */ unsigned char m_invertPitch;
};

// The boss mode: it follows the object the camera tracks from behind, turning to keep a boss (found
// by name) in front, and the stick swings it across and up and down
class BossCameraMode : public CameraMode {
public:
    BossCameraMode() {
        m_targetLerpTime = 1.0f;
        m_cameraLerpTime = 1.0f;
        m_targetDistance = 3.0f;
        m_cameraHeight = 1.5f;
        m_seenBoss = false;
        m_bossHeight = 0.0f;
        m_turnSpeed = 60.0f;
        m_facing.x = 1.0f;
        m_facing.y = 0.0f;
        m_facing.z = 0.0f;
        m_stickX = 0.0f;
        m_stickY = 0.0f;
        m_yawRange = 0.0f;
        m_yawTime = 0.3f;
        m_pitchRange = 0.0f;
        m_pitchTime = 0.3f;
        m_addUpPitch = false;
        m_invertPitch = false;
    }
    virtual ~BossCameraMode();
    virtual void Update(float a_dt);
    // Sets a property from text (false if it has no such property)
    virtual int SetProperty(const char* a_name, const char* a_value);

    // How long the target and the camera take to catch up
    /* 0x74 */ float m_targetLerpTime;
    /* 0x78 */ float m_cameraLerpTime;
    // How far the camera stays from the target, how high, and how fast it turns
    /* 0x7C */ float m_targetDistance;
    /* 0x80 */ float m_cameraHeight;
    /* 0x84 */ float m_turnSpeed;
    // The way the camera faces (across)
    /* 0x88 */ Vector3 m_facing;
    // The boss: its name, a handle to it, where it was last seen, and whether it's been seen
    /* 0x94 */ String m_bossName;
    /* 0x98 */ GameObjectHandle m_boss;
    /* 0x9C */ Vector3 m_bossPosition;
    /* 0xA8 */ bool m_seenBoss;
    // How high above the boss it looks
    /* 0xAC */ float m_bossHeight;
    // The stick, across and up and down (smoothed)
    /* 0xB0 */ float m_stickX;
    /* 0xB4 */ float m_stickY;
    // How far the stick turns it across and how long that takes, and the same up and down
    /* 0xB8 */ float m_yawRange;
    /* 0xBC */ float m_yawTime;
    /* 0xC0 */ float m_pitchRange;
    /* 0xC4 */ float m_pitchTime;
    // Whether the stick's up and down is added up, and whether it's inverted
    /* 0xC8 */ bool m_addUpPitch;
    /* 0xC9 */ bool m_invertPitch;
};

// Makes a boss mode for the camera
CameraMode* CreateBossCameraMode(Camera* a_camera, PartData* a_data);

#endif
