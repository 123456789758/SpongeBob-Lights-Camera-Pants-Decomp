// The file name is made up (the original's isn't known).
// The camera's track mode: the camera keeps the view it started with and slides along it (or stays
// on the plane it started on) to follow the objects it tracks, backing off far enough to fit them
// all in the view if it's asked to. The property names are real (strings); the other names are made
// up.
#include "engine/camera/DollyCameraMode.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/physics/CollisionMeshData.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Vector3::Vector3() {}

// The most the objects and the camera move towards where they're to be in a frame
float g_maxDollyTargetStep = 1.0f;
float g_maxDollyDistanceStep = 1.0f;
float g_maxDollyCameraStep = 1.0f;

// Aims a_matrix at a_target from a_eye
static inline void AimAt(Transform* a_matrix, const Vector3* a_eye, const Vector3* a_target) {
    BuildLookAt(a_matrix, a_eye, a_target);
}

// 0x800528B8
CameraMode* CreateDollyCameraMode(Camera* a_camera, PartData* a_data) {
    DollyCameraMode* mode = new (MemAlloc(sizeof(DollyCameraMode), 0)) DollyCameraMode;
    mode->SetOwner(a_camera);
    const RwMatrixTag* matrix = &a_camera->m_frame->modelling;
    Vector3 normal = matrix->at;
    Plane plane;
    plane.m_distance = Dot(normal, mode->m_position);
    plane.m_normal = normal;
    mode->m_direction = plane.m_normal;
    mode->m_planeDistance = plane.m_distance;
    const DollyCameraData* dollyData = reinterpret_cast<const DollyCameraData*>(a_data);
    if (dollyData != 0) {
        mode->m_targetLerpTime = dollyData->m_targetLerpTime;
        mode->m_distance = dollyData->m_distance;
        mode->m_heightOffset = dollyData->m_heightOffset;
        mode->m_fill = dollyData->m_fill;
        mode->m_offset.x = dollyData->m_offset.x;
        mode->m_offset.y = dollyData->m_offset.y;
        mode->m_offset.z = dollyData->m_offset.z;
        mode->m_cameraLerpTime = dollyData->m_cameraLerpTime;
    }
    return mode;
}

// 0x80052A08
void DollyCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* camera = static_cast<Camera*>(IComponent::m_owner);
    Vector3 target;
    if (camera->GetTrackedCentre(&target, m_heightOffset) <= 0) {
        return;
    }
    Vector3 last = camera->m_frame->modelling.pos;
    if (m_snapTarget) {
        m_snapTarget = false;
        m_target = target;
    } else if (m_targetLerpTime < 0.01f) {
        m_target = target;
    } else {
        float step = Lesser(a_dt / m_targetLerpTime, g_maxDollyTargetStep);
        m_target.x = step * (target.x - m_target.x) + m_target.x;
        m_target.y = step * (target.y - m_target.y) + m_target.y;
        m_target.z = step * (target.z - m_target.z) + m_target.z;
    }
    if (m_fill > 0.0f) {
        // Back off far enough to fit the objects in the view
        float farthestSq = 0.0f;
        for (unsigned int i = 0; i < camera->m_tracked.m_size; i++) {
            //! @bug: a destroyed tracked object gives NULL here, which is read from. Doesn't happen in the game:
            //! Tethered & Weathered's script stops tracking the players before it swaps them, and
            //! Blistering Barnacles' camera is gone before a big barnacle can be plucked
#if FIX_BUGS
            GameObject* object = GetTrackedObject(camera, i);
            if (object == 0) {
                // Taken out of the list: the next one has moved into its place
                i--;
                continue;
            }
            RwMatrixTag* ltm = RwFrameGetLTM(object->m_frame);
#else
            RwMatrixTag* ltm = RwFrameGetLTM(GetTrackedObject(camera, i)->m_frame);
#endif
            Vector3 offset(m_target.x - ltm->pos.x, m_target.y - ltm->pos.y,
                           m_target.z - ltm->pos.z);
            float distanceSq = offset.LengthSquared();
            if (distanceSq > farthestSq) {
                farthestSq = distanceSq;
            }
        }
        float tangent = tan(m_fov / 2.0f * m_fill);
        float distance = sqrtf(farthestSq) / tangent;
        float current = Distance(last, m_target);
        if (m_targetLerpTime >= 0.01f) {
            float step = Lesser(a_dt / m_targetLerpTime, g_maxDollyDistanceStep);
            distance = step * (distance - current) + current;
        }
        float back = -Greater(distance, m_distance);
        m_position.x = m_direction.x * back + m_target.x;
        m_position.y = m_direction.y * back + m_target.y;
        m_position.z = m_direction.z * back + m_target.z;
    } else if (m_distance > 0.0f) {
        float back = -m_distance;
        m_position.x = m_direction.x * back + m_target.x;
        m_position.y = m_direction.y * back + m_target.y;
        m_position.z = m_direction.z * back + m_target.z;
    } else {
        // Stay on the plane
        float back = -(Dot(m_direction, m_target) - m_planeDistance);
        m_position.x = m_direction.x * back + m_target.x;
        m_position.y = m_direction.y * back + m_target.y;
        m_position.z = m_direction.z * back + m_target.z;
    }
    m_position.x += m_offset.x;
    m_position.y += m_offset.y;
    m_position.z += m_offset.z;

    Vector3 eye;
    Vector3 pos;
    float roll;
    if (m_blend < 1.0f) {
        m_blend = m_blendRate * a_dt + m_blend;
        if (m_blend > 1.0f) {
            m_blend = 1.0f;
        }
        float ease = -0.5f * cosf(3.1415927f * m_blend) + 0.5f;
        pos.x = ease * (m_position.x - m_blendFromPosition.x) + m_blendFromPosition.x;
        pos.y = ease * (m_position.y - m_blendFromPosition.y) + m_blendFromPosition.y;
        pos.z = ease * (m_position.z - m_blendFromPosition.z) + m_blendFromPosition.z;
        target.x = ease * (m_target.x - m_blendFromTarget.x) + m_blendFromTarget.x;
        target.y = ease * (m_target.y - m_blendFromTarget.y) + m_blendFromTarget.y;
        target.z = ease * (m_target.z - m_blendFromTarget.z) + m_blendFromTarget.z;
        camera->SetFov(ease * (m_fov - m_blendFromFov) + m_blendFromFov);
        roll = ease * (m_roll - m_blendFromRoll) + m_blendFromRoll;
    } else {
        pos = m_position;
        target = m_target;
        roll = m_roll;
    }
    Transform matrix;
    matrix.m_flags = 0;
    eye = pos;
    if (m_cameraLerpTime > 0.01f && m_blend >= 1.0f) {
        float step = Lesser(a_dt / m_cameraLerpTime, g_maxDollyCameraStep);
        eye.x = step * (pos.x - last.x) + last.x;
        eye.y = step * (pos.y - last.y) + last.y;
        eye.z = step * (pos.z - last.z) + last.z;
    }
    AimAt(&matrix, &eye, &target);
    if (fabsf(roll) > 0.001f) {
        // Turn it about its own z axis
        float sine = sinf(roll);
        float cosine = cosf(roll);
        float rightX = matrix.m_right.x;
        float rightY = matrix.m_right.y;
        float minus = -sine;
        float rightZ = matrix.m_right.z;
        matrix.m_right.x = rightX * cosine + matrix.m_up.x * sine;
        matrix.m_up.x = rightX * minus + matrix.m_up.x * cosine;
        matrix.m_right.y = rightY * cosine + matrix.m_up.y * sine;
        matrix.m_up.y = rightY * minus + matrix.m_up.y * cosine;
        matrix.m_right.z = rightZ * cosine + matrix.m_up.z * sine;
        matrix.m_up.z = rightZ * minus + matrix.m_up.z * cosine;
    }
    matrix.m_flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(camera->m_frame, (RwMatrixTag*)&matrix, 0);
    if (camera->m_zoneCount != 0) {
        Zone* room = camera->m_zones[0];
        Zone* newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(room, last, eye);
        if (newRoom != 0 && newRoom != room) {
            camera->SetZones(&newRoom, 1);
        }
    }
}

// 0x80053288
int DollyCameraMode::SetProperty(const char* a_name, const char* a_value) {
    if (strcmp(a_name, "TargetLerpTime") == 0) {
        if (sscanf(a_value, "%f", &m_targetLerpTime) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "TargetDistance") == 0 && sscanf(a_value, "%f", &m_distance) > 0) {
        return 1;
    }
    return 0;
}
