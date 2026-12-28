#ifndef ENGINE_CAMERAMODE_H
#define ENGINE_CAMERAMODE_H

#include "engine/camera/Camera.h"

// The file name is made up (the original's isn't known).
// The camera's base mode (CameraMode.cpp). The names (CameraMode too, after the scripts'
// CameraSetMode) are made up; unknown things keep their address names.

// What the camera does (follows something, looks at something, ...): where the camera is and what
// it looks at, and the blend in from the last mode's. Every other mode is one of these.
class CameraMode : public IThink {
public:
    CameraMode();
    // 0x8004D7E8
    virtual ~CameraMode() {}
    // Steps it on: only the camera's shake here
    virtual void Update(float a_dt);
    // 0x8004D850
    // Shows or hides it
    virtual void SetVisible(bool a_show) {}
    // Gives it to a camera (starting where the camera is)
    virtual void SetOwner(GameObject* a_object);
    // Blends in from the given position, target, field of view and roll over a_time
    virtual void BlendFrom(float a_time, float a_fov, float a_roll, const RwV3d* a_position, const RwV3d* a_target);
    // Sets the camera's field of view
    virtual void ApplyFov();
    // Releases it
    virtual void Release();

    // Where the camera is, and what it looks at (blended, and placed by what the camera's
    // attached to), and its roll
    Vector3 GetPosition();
    Vector3 GetTarget();
    float GetRoll();

    // The camera it moves
    Camera* GetCamera() { return static_cast<Camera*>(IComponent::m_owner); }

    // Whether the target jumps to where it's to be next (instead of moving there)
    /* 0x28 */ bool m_snapTarget;
    // How far it's blended in (it's done at 1), and how fast
    /* 0x2C */ float m_blend;  // how far
    /* 0x30 */ float m_blendRate;  // how fast
    // The field of view, and the one it blends from
    /* 0x34 */ float m_fov;  // the field of view
    /* 0x38 */ float m_blendFromFov;  // the one blended from
    // The roll it blends from, and the roll
    /* 0x3C */ float m_blendFromRoll;
    /* 0x40 */ float m_roll;
    // Where the camera is and what it looks at, and the ones it blends from
    /* 0x44 */ Vector3 m_position;  // where it is
    /* 0x50 */ Vector3 m_target;  // what it looks at
    /* 0x5C */ Vector3 m_blendFromPosition;  // the position blended from
    /* 0x68 */ Vector3 m_blendFromTarget;  // the target blended from
};

// The camera's mode
inline CameraMode* Camera::GetMode() {
    return static_cast<CameraMode*>(m_think);
}

// a_point placed by a RenderWare matrix
inline void PlacePoint(Vector3* a_out, const Vector3& a_point, const RwMatrixTag* a_matrix) {
    a_out->x = a_matrix->pos.x +
               (a_point.x * a_matrix->right.x + a_point.y * a_matrix->up.x + a_point.z * a_matrix->at.x);
    a_out->y = a_matrix->pos.y +
               (a_point.x * a_matrix->right.y + a_point.y * a_matrix->up.y + a_point.z * a_matrix->at.y);
    a_out->z = a_matrix->pos.z +
               (a_point.x * a_matrix->right.z + a_point.y * a_matrix->up.z + a_point.z * a_matrix->at.z);
}

// a_point placed by a RenderWare matrix, in place
inline void PlacePoint(Vector3* a_point, const RwMatrixTag* a_matrix) {
    float x = a_matrix->pos.x +
              (a_point->x * a_matrix->right.x + a_point->y * a_matrix->up.x + a_point->z * a_matrix->at.x);
    float y = a_matrix->pos.y +
              (a_point->x * a_matrix->right.y + a_point->y * a_matrix->up.y + a_point->z * a_matrix->at.y);
    float z = a_matrix->pos.z +
              (a_point->x * a_matrix->right.z + a_point->y * a_matrix->up.z + a_point->z * a_matrix->at.z);
    a_point->x = x;
    a_point->y = y;
    a_point->z = z;
}

// The object the camera's attached to (NULL if none)
inline GameObject* GetParentObject(GameObject* a_object) {
    IHierarchy* node = a_object->m_hierarchy;
    if (node != 0 && node->GetParent() != 0) {
        return node->GetParent()->GetOwner();
    }
    return 0;
}

// Makes the camera's base mode
CameraMode* CreateCameraMode(Camera* a_camera, PartData* a_data);

#endif
