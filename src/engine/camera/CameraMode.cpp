// The file name is made up (the original's isn't known).
// The camera's base mode: where the camera is and what it looks at (in the space of what it's
// attached to), the field of view and roll, and the blend in from the last mode's. The names are
// made up.
#include "engine/camera/CameraMode.h"
#include "engine/memory/EngineHeap.h"
#include <math.h>

inline Vector3::Vector3() {}

// 0x8004CF80
CameraMode::CameraMode() : IThink(0, UPDATE_BY_OWNER, 0) {
    m_snapTarget = true;
    m_blend = 1.0f;
    m_blendRate = 1.0f;
    m_fov = 75.0f;
    m_blendFromFov = 75.0f;
    m_roll = 0.0f;
    m_blendFromRoll = 0.0f;
}

// 0x8004CFFC
CameraMode* CreateCameraMode(Camera* a_camera, PartData* a_data) {
    CameraMode* mode = new (MemAlloc(sizeof(CameraMode), 0)) CameraMode;
    mode->SetOwner(a_camera);
    return mode;
}

// The point a_distance along a_direction from a_from
static inline void OffsetAlong(Vector3* a_out, const Vector3& a_from, const Vector3& a_direction, float a_distance) {
    a_out->x = a_direction.x * a_distance + a_from.x;
    a_out->y = a_direction.y * a_distance + a_from.y;
    a_out->z = a_direction.z * a_distance + a_from.z;
}

// 0x8004D0AC
void CameraMode::SetOwner(GameObject* a_object) {
    Camera* camera = static_cast<Camera*>(a_object);
    const RwMatrixTag* matrix = &camera->m_frame->modelling;
    m_position = matrix->pos;
    m_blendFromPosition = m_position;
    OffsetAlong(&m_target, m_position, matrix->at, 3.0f);
    m_blendFromTarget = m_target;
    m_blendFromFov = m_fov = camera->m_fovX;
    m_snapTarget = true;
    m_blend = 1.0f;
    IComponent::m_owner = a_object;
}

// 0x8004D150
void CameraMode::Update(float a_dt) {
    Camera* camera = GetCamera();
    if (camera->IsShaking()) {
        camera->m_shake->Update(a_dt);
    }
}

// a_point placed by a_matrix
static inline void TransformPoint(Vector3* a_out, const RwV3d* a_point, const Transform* a_matrix) {
    a_out->x = a_point->x * a_matrix->m_right.x + a_point->y * a_matrix->m_up.x + a_point->z * a_matrix->m_at.x +
               a_matrix->m_pos.x;
    a_out->y = a_point->x * a_matrix->m_right.y + a_point->y * a_matrix->m_up.y + a_point->z * a_matrix->m_at.y +
               a_matrix->m_pos.y;
    a_out->z = a_point->x * a_matrix->m_right.z + a_point->y * a_matrix->m_up.z + a_point->z * a_matrix->m_at.z +
               a_matrix->m_pos.z;
}

// 0x8004D1A4
void CameraMode::BlendFrom(float a_time, float a_fov, float a_roll, const RwV3d* a_position,
                           const RwV3d* a_target) {
    m_snapTarget = true;
    if (a_time < 0.1f) {
        m_blend = 1.0f;
        m_blendRate = 100.0f;
    } else {
        m_blend = 0.0f;
        m_blendRate = 1.0f / a_time;
        IHierarchy* node = GetCamera()->m_hierarchy;
        if (node != 0 && node->GetParent() != 0) {
            // Into the space of what the camera's attached to
            GameObject* parent = node->GetParent()->GetOwner();
            Transform inverse;
            inverse.m_flags = 0;
            TransformInvert(&inverse, (Transform*)RwFrameGetLTM(parent->m_frame));
            TransformPoint(&m_blendFromPosition, a_position, &inverse);
            TransformPoint(&m_blendFromTarget, a_target, &inverse);
        } else {
            m_blendFromPosition = *a_position;
            m_blendFromTarget = *a_target;
        }
        m_blendFromFov = a_fov;
        m_blendFromRoll = a_roll;
    }
    if (GetCamera()->m_zoneCount != 0) {
        Update(0.0f);
    }
}

// 0x8004D404
void CameraMode::ApplyFov() {
    if (GetCamera() != 0) {
        GetCamera()->SetFov(m_fov);
    }
}

// 0x8004D438
void CameraMode::Release() {
    this->~CameraMode();
    MemFree(this);
}

// a_progress (0 to 1) eased in and out
static inline float EaseInOut(float a_progress) {
    return -0.5f * cosf(3.1415927f * a_progress) + 0.5f;
}

// The blend from a_from to a_to so far, placed by what the camera's attached to
static inline Vector3 BlendAndPlace(const CameraMode* a_mode, const Vector3& a_to, const Vector3& a_from) {
    Vector3 point;
    if (a_mode->m_blend < 1.0f) {
        float amount = EaseInOut(a_mode->m_blend);
        point.x = amount * (a_to.x - a_from.x) + a_from.x;
        point.y = amount * (a_to.y - a_from.y) + a_from.y;
        point.z = amount * (a_to.z - a_from.z) + a_from.z;
    } else {
        point.x = a_to.x;
        point.y = a_to.y;
        point.z = a_to.z;
    }
    IHierarchy* node = a_mode->IComponent::m_owner->m_hierarchy;
    if (node != 0 && node->GetParent() != 0) {
        PlacePoint(&point, RwFrameGetLTM(node->GetParent()->GetOwner()->m_frame));
    }
    return point;
}

// 0x8004D47C
Vector3 CameraMode::GetPosition() {
    return BlendAndPlace(this, m_position, m_blendFromPosition);
}

// 0x8004D5FC
Vector3 CameraMode::GetTarget() {
    return BlendAndPlace(this, m_target, m_blendFromTarget);
}

// From a_from to a_to, eased: a_cosine is the cosine of the blend's progress as an angle
static inline float EaseBetween(float a_from, float a_to, float a_cosine) {
    float amount = -0.5f * a_cosine + 0.5f;
    return amount * (a_to - a_from) + a_from;
}

// 0x8004D77C
float CameraMode::GetRoll() {
    if (m_blend < 1.0f) {
        return EaseBetween(m_blendFromRoll, m_roll, cosf(3.1415927f * m_blend));
    }
    return m_roll;
}
