#ifndef GAME_CAMERATRACK_H
#define GAME_CAMERATRACK_H

#include "engine/EngineTypes.h"
#include "engine/camera/CameraMode.h"
#include "engine/math/Quaternion.h"

// The file name is made up (the original's isn't known).
// The camera tracks (CameraTrack.cpp; the "camtrack" resources). The names are made up; unknown ones
// keep their addresses.

struct CameraTrackKey {
    CameraTrackKey();
    /* 0x00 */ unsigned int m_isCut;  // not 0: the camera doesn't move there from the key before
    /* 0x04 */ float m_time;
    /* 0x08 */ RwV3d m_position;
    /* 0x14 */ RtQuat m_rotation;
    /* 0x24 */ float m_fov;  // in degrees
};

class CameraTrack {
public:
    CameraTrack(unsigned short a_keyCount, unsigned short a_frameRate, float a_length)
        : m_keyCount(a_keyCount), m_frameRate(a_frameRate), m_length(a_length) {
        if (m_keyCount != 0) {
            m_keys = new CameraTrackKey[m_keyCount];
        } else {
            m_keys = 0;
        }
    }
    virtual ~CameraTrack();

    // The camera at a_time (false if the track doesn't cover it)
    bool GetAt(float a_time, Vector3* a_position, RtQuat* a_rotation, float* a_fov, bool a_loop);

    /* 0x04 */ CameraTrackKey* m_keys;
    /* 0x08 */ unsigned short m_keyCount;
    /* 0x0A */ unsigned short m_frameRate;  // keys a second; 30 in all the game's tracks
    /* 0x0C */ float m_length;  // in the keys' time
};

#endif
