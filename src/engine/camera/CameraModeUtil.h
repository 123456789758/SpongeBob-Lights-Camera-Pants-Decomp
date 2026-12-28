#ifndef ENGINE_CAMERAMODEUTIL_H
#define ENGINE_CAMERAMODEUTIL_H

#include "engine/camera/CameraMode.h"
#include "engine/math/MatrixUtil.h"
#include "engine/physics/Transform.h"
#include "engine/world/World.h"

// The file name is made up (the original's isn't known).
// The camera's look-at mode (LookAtCameraMode.cpp) and helpers shared by the modes' files. The
// property names are real (strings); the other names are made up.

// What a look-at mode is made from
struct LookAtCameraData {
    /* 0x00 */ int m_mode;
    // How long it takes to switch cameras
    /* 0x04 */ float m_switchTime;
    // Whether it keeps looking ahead (not at the objects it follows)
    /* 0x08 */ bool m_noTarget;
    // How far above the objects it looks
    /* 0x0C */ float m_heightOffset;
};

// A mode looking at the objects the camera tracks (switching to the camera of the group that sees
// them best)
class LookAtCameraMode : public CameraMode {
public:
    LookAtCameraMode() {
        m_switchTime = 2.0f;
        m_noTarget = false;
        m_heightOffset = 1.0f;
        m_checkTime = 0.0f;
    }
    // 0x8004FB18
    virtual ~LookAtCameraMode() {}
    virtual void Update(float a_dt);
    virtual void BlendFrom(float a_time, float a_fov, float a_roll, const RwV3d* a_position, const RwV3d* a_target);
    // Switches to the camera in the group that sees the objects best
    virtual void PickGroupCamera();
    // Sets a property ("GroupLerpTime" or "NoTarget") from text
    virtual int SetProperty(const char* a_name, const char* a_value);

    // How long it takes to switch cameras
    /* 0x74 */ float m_switchTime;
    // Whether it keeps looking ahead
    /* 0x78 */ bool m_noTarget;
    // The time since it last looked for a better camera
    /* 0x7C */ float m_checkTime;
    // How far above the objects it looks
    /* 0x80 */ float m_heightOffset;
};

// Moves the camera into the room a move from a_from to a_to ends up in (both in the space of what
// it's attached to)
inline void MoveCameraRoom(Camera* a_camera, const Vector3& a_from, const Vector3& a_to) {
    Zone* room = a_camera->m_zones[0];
    Zone* newRoom;
    IHierarchy* node = a_camera->m_hierarchy;
    if (node != 0 && node->GetParent() != 0) {
        const RwMatrixTag* matrix = RwFrameGetLTM(node->GetParent()->GetOwner()->m_frame);
        Vector3 from;
        Vector3 to;
        PlacePoint(&from, a_from, matrix);
        PlacePoint(&to, a_to, matrix);
        newRoom = a_camera->m_world->m_collisionWorld->FindZoneAfterMove(room, from, to);
    } else {
        newRoom = a_camera->m_world->m_collisionWorld->FindZoneAfterMove(room, a_from, a_to);
    }
    if (newRoom != room) {
        a_camera->SetZones(&newRoom, 1);
    }
}

// a_matrix looking from a_eye to a_target, upright
inline void BuildLookAt(Transform* a_matrix, const Vector3* a_eye, const Vector3* a_target) {
    Vector3 up(0.0f, 1.0f, 0.0f);
    TransformLookAt(a_matrix, a_eye, a_target, &up);
}

// Pulls a_point back towards a_anchor, leaving it a_fraction of its way from there
inline void PullBack(Vector3* a_point, const Vector3& a_anchor, float a_fraction) {
    a_point->x = a_fraction * (a_point->x - a_anchor.x) + a_anchor.x;
    a_point->y = a_fraction * (a_point->y - a_anchor.y) + a_anchor.y;
    a_point->z = a_fraction * (a_point->z - a_anchor.z) + a_anchor.z;
}

// 0x80052200
// The a_index'th object the camera tracks (NULL if it's gone, and then it's taken out)
inline GameObject* GetTrackedObject(Camera* a_camera, unsigned int a_index) {
    if (a_index >= a_camera->m_tracked.m_size) {
        return 0;
    }
    GameObject* object = GetObject(a_camera->m_tracked.m_data[a_index].m_handle);
    if (object == 0) {
        a_camera->m_tracked.EraseOrdered(a_index);
    }
    return object;
}

CameraMode* CreateLookAtCameraMode(Camera* a_camera, PartData* a_data);

#endif
