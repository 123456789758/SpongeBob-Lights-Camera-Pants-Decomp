#ifndef ENGINE_CAMERA_H
#define ENGINE_CAMERA_H

// The file name is made up (the original's isn't known).
// The camera (Camera.cpp). The script functions' names are real (scripts); the other names (Camera
// too, after those functions) are made up. Unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// The modes' numbers (CameraSetMode)
enum {
    CAMERA_MODE_NONE = -1,  // the base mode alone
    CAMERA_MODE_LOOK_AT,
    CAMERA_MODE_FOLLOW,
    CAMERA_MODE_FREE,
    CAMERA_MODE_DOLLY,
    CAMERA_MODE_SPLINE,
    CAMERA_MODE_CHASE,
    CAMERA_MODE_BOSS,
    CAMERA_MODE_FRAMING,  // the game's: frames the tracked objects
    CAMERA_MODE_TRACK     // the game's: follows a camera track
};

// The sides of the camera's view (GetViewPlane)
enum {
    VIEW_PLANE_NEAR,
    VIEW_PLANE_FAR,
    VIEW_PLANE_PLUS_X,
    VIEW_PLANE_MINUS_X,
    VIEW_PLANE_TOP,
    VIEW_PLANE_BOTTOM
};

// What a camera is made from
struct CameraData : public ObjectData {
    // Its mode
    /* 0x60 */ PartData* m_mode;
    // Its field of view (in degrees)
    /* 0x64 */ float m_fov;
    // Its view offset, and its near and far planes
    /* 0x68 */ float m_viewOffsetX;
    /* 0x6C */ float m_viewOffsetY;
    /* 0x70 */ float m_nearPlane;
    /* 0x74 */ float m_farPlane;
    // The objects it tracks
    /* 0x78 */ const char* m_trackNames;
    // Whether they're weighted
    /* 0x7C */ unsigned char m_weighted;
};

// A shake of the camera
struct CameraShakeState {
    void Update(float a_dt);

    // The time, the times it takes to start and to stop, and when it ends
    /* 0x00 */ float m_time;
    /* 0x04 */ float m_fadeInTime;
    /* 0x08 */ float m_fadeOutTime;
    /* 0x0C */ float m_endTime;
    // The time since the last offset and the time between them (below 0 once it's over)
    /* 0x10 */ float m_offsetTime;
    /* 0x14 */ float m_period;
    // How smoothly it moves between them
    /* 0x18 */ float m_smoothness;
    // How far it shakes, its offset and the last one
    /* 0x1C */ Vector3 m_amount;
    /* 0x28 */ Vector3 m_offset;
    /* 0x34 */ Vector3 m_lastOffset;
};

// An object the camera tracks, and how much it counts
struct TrackedObject {
    /* 0x00 */ GameObjectHandle m_handle;  // the object
    /* 0x04 */ float m_weight;
};

// A plane: its normal, and how far along the normal it is from the origin
struct ViewPlane {
    /* 0x00 */ Vector3 m_normal;  // the normal
    /* 0x0C */ float m_distance;    // the distance
};

struct RwCamera;
class Viewport;
class gmMachine;

// The camera
class Camera : public GameObject {
public:
    Camera(const GameObjectHandle& a_handle, int a_type);
    virtual ~Camera();
    virtual void Destroy();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80026920
    virtual unsigned int GetType() { return GOT_CAMERA; }
    // Puts it in RenderWare's camera
    virtual bool ApplyTo(RwCamera* a_camera);

    // Sets its mode, blending from the last one over a_blendTime
    void CameraSetMode(int a_mode, PartData* a_data, float a_blendTime);
    // Sets its field of view (across, in radians)
    void SetFov(float a_fov);
    // Sets a matrix to move it by after the rest (before its own if a_pre)
    void SetExtraTransform(const RwMatrixTag* a_matrix, bool a_pre);
    // Shakes it
    void CameraShake(float a_in, float a_hold, float a_out, float a_period, float a_smooth,
                     const Vector3* a_amount);
    // Puts it back where it started
    void Restore();
    // Lets its mode move it (and finds the room it's then in)
    bool CameraUpdate(bool a_findRoom);
    // One of its view's planes (in the world), and the one through three of its view's corners
    void GetViewPlane(int a_side, ViewPlane* a_plane);
    void MakePlane(unsigned char a_corner1, unsigned char a_corner2, unsigned char a_corner3,
                   ViewPlane* a_plane);
    Vector3 GetViewCorner(unsigned char a_corner);
    // Tracks only a_object, and adds it to the objects tracked (keeping the heaviest first)
    void TrackOnly(GameObject* a_object, float a_weight);
    void Track(GameObject* a_object, float a_weight);
    // Tracks nothing
    void CameraStopTracking();
    // Looks up the objects it was given to track (false if one isn't there)
    bool LookUpTracked();
    // Stops tracking a_object
    void RemoveTracked(GameObject* a_object);
    // Where the objects it tracks are, on average, raised by a_heightOffset (returns how many
    // there are; -1 if not all are there yet)
    int GetTrackedCentre(Vector3* a_out, float a_heightOffset);

    // Its mode (CameraMode.h)
    class CameraMode* GetMode();
    // Whether it's shaking
    bool IsShaking() { return m_shake != 0 && m_shake->m_period >= 0.0f; }
    void AppendTracked(GameObject* a_object, float a_weight) {
        TrackedObject& tracked = m_tracked.AddNew();
        tracked.m_handle = a_object;
        tracked.m_weight = a_weight;
    }

    // Its field of view, across and up (radians)
    /* 0x70 */ float m_fovX;
    /* 0x74 */ float m_fovY;
    // Its view offset
    /* 0x78 */ float m_viewOffsetX;
    /* 0x7C */ float m_viewOffsetY;
    // Its near and far planes
    /* 0x80 */ float m_nearPlane;
    /* 0x84 */ float m_farPlane;
    /* 0x88 */ signed char m_modeType;  // its mode's number (CAMERA_MODE_)
    // Whether the objects it tracks are weighted
    /* 0x89 */ bool m_weighted;
    // The objects it tracks, as given, and those still to look up
    /* 0x8C */ String m_trackNames;
    /* 0x90 */ String m_pendingNames;
    /* 0x94 */ CameraShakeState* m_shake;
    /* 0x98 */ RwMatrixTag* m_extraMatrix;
    /* 0x9C */ bool m_extraMatrixPre;
    /* 0xA0 */ Viewport* m_viewport;  // what draws it
    // Where it started, and the room it started in
    /* 0xA4 */ Vector3* m_startPosition;
    /* 0xA8 */ Zone* m_startZone;
    /* 0xAC */ Array<TrackedObject> m_tracked;  // the objects tracked
};

// Adds the camera's script functions to a_type
void BindCameraLib(gmMachine* a_machine, int a_type);

#endif
