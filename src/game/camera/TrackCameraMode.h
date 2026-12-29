#ifndef GAME_TRACKCAMERAMODE_H
#define GAME_TRACKCAMERAMODE_H

#include "engine/camera/CameraMode.h"
#include "engine/files/ResourceSystem.h"
#include "game/camera/CameraTrack.h"
#include "game/minigames/boatingschool/floorit/IThink_FI_Car.h"

// The file name is made up (the original's isn't known).
// The camera mode that follows a camera track (TrackCameraMode.cpp); the tracks are in
// CameraTrack.h. The names are made up; unknown ones keep their addresses.

// What the mode does with the camera's first target
enum TrackTargetMode {
    TRACK_TARGET_IGNORE = 0,
    TRACK_TARGET_ATTACH = 1,  // the track is taken in the target's space
    TRACK_TARGET_LOOK_AT = 2,
    TRACK_TARGET_COUNT
};

// What a track camera mode is made from
struct TrackCameraData {
    /* 0x00 */ int m_mode;
    /* 0x04 */ const char* m_trackName;
    /* 0x08 */ Vector3 m_posOffset;
    /* 0x14 */ Vector3 m_rotOffset;
    /* 0x20 */ bool m_autoPlay;
    /* 0x21 */ bool m_looping;
    /* 0x24 */ int m_targetMode;  // a TrackTargetMode
};

// A camera moving along a track
class TrackCameraMode : public CameraMode, public Signal {
public:
    TrackCameraMode() {
        m_trackTime = 0.0f;
        m_isPlaying = false;
        m_posOffset.x = m_posOffset.y = m_posOffset.z = 0.0f;
        m_rotOffset.x = m_rotOffset.y = m_rotOffset.z = 0.0f;
        m_looping = false;
        m_targetMode = TRACK_TARGET_IGNORE;
        m_track = 0;
        m_playSpeed = 1.0f;
        m_hasJumped = false;
        m_trackName = "";
#if AVOID_UB || FIX_BUGS
        // otherwise only set from level data
        m_autoPlay = false;
#endif
    }
    virtual ~TrackCameraMode();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Deactivate();

    bool LoadTrack(const char* a_name);
    void ReleaseTrack();
    // Goes back to the track's start
    void Reset();
    // Sends the scripts "CamTrack_Finished"
    void SignalFinished();

    /* 0x84 */ CameraTrack* m_track;
    /* 0x88 */ float m_trackTime;
    /* 0x8C */ bool m_isPlaying;
    /* 0x90 */ float m_playSpeed;
    /* 0x94 */ Vector3 m_posOffset;  // from the track
    /* 0xA0 */ Vector3 m_rotOffset;  // in degrees
    /* 0xAC */ bool m_hasJumped;     // m_trackTime was just set
    /* 0xAD */ bool m_autoPlay;      // plays as soon as a track is loaded
    /* 0xAE */ bool m_looping;
    /* 0xB0 */ int m_targetMode;     // a TrackTargetMode
    /* 0xB4 */ String m_trackName;
};

#endif
