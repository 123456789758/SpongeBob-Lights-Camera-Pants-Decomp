// The file name is made up (the original's isn't known).
// The camera mode that looks at the objects the camera tracks from where the camera is (or from
// what it's attached to): it turns to keep them in view, keeps the camera's roll, finds the room the
// camera ends up in, and now and then switches to the camera in its group that sees them best. Its
// properties are the time it takes to switch and whether it looks at the objects at all. The
// property names are real (strings); the other names are made up.
#include "engine/camera/CameraModeUtil.h"
#include "engine/objects/parts/IMove.h"
#include "game/rendering/Viewport.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Vector3::Vector3() {}

// The smallest step towards the objects a frame
float g_maxLookAtStep = 1.0f;

// 0x8004EC24
CameraMode* CreateLookAtCameraMode(Camera* a_camera, PartData* a_data) {
    LookAtCameraMode* mode = new (MemAlloc(sizeof(LookAtCameraMode), 0)) LookAtCameraMode;
    mode->SetOwner(a_camera);
    const LookAtCameraData* lookAtData = reinterpret_cast<const LookAtCameraData*>(a_data);
    if (lookAtData != 0) {
        mode->m_switchTime = lookAtData->m_switchTime;
        if (lookAtData->m_noTarget) {
            mode->m_noTarget = true;
        }
        mode->m_heightOffset = lookAtData->m_heightOffset;
    }
    // Keep the camera's roll
    RwMatrixTag* matrix = &a_camera->m_frame->modelling;
    float rightX = matrix->right.x;
    float rightY = matrix->right.y;
    float rightZ = matrix->right.z;
    if (fabsf(rightY) > 0.0001f) {
#if AVOID_UB
        // rounding can take the sine just past -1 or 1, where asin has no answer
        mode->m_roll = asin(Clamp(rightY / sqrtf(rightX * rightX + rightY * rightY + rightZ * rightZ), -1.0f, 1.0f));
#else
        mode->m_roll = asin(rightY / sqrtf(rightX * rightX + rightY * rightY + rightZ * rightZ));
#endif
    }
    return mode;
}

// 0x8004EE0C
void LookAtCameraMode::BlendFrom(float a_time, float a_fov, float a_roll, const RwV3d* a_position,
                                 const RwV3d* a_target) {
    float keep = m_switchTime;
    m_switchTime = a_time;
    CameraMode::BlendFrom(a_time, a_fov, a_roll, a_position, a_target);
    m_switchTime = keep;
}

// The group of cameras the camera is in (NULL if none)
static inline ObjectGroup* GetGroup(Camera* a_camera) {
    return a_camera->m_group;
}

// 0x8004EE54
void LookAtCameraMode::PickGroupCamera() {
    Camera* camera = static_cast<Camera*>(IComponent::m_owner);
    if (camera == 0) {
        return;
    }
    ObjectGroup* group = GetGroup(camera);
    if (group == 0) {
        return;
    }
    if (group->m_objects.m_size <= 1) {
        return;
    }
    Vector3 where;
    if (camera->GetTrackedCentre(&where, m_heightOffset) == 0) {
        return;
    }
    float best = 3.4028235e38f;
    GameObject* bestCamera = 0;
    for (unsigned int i = 0; i < group->m_objects.m_size; i++) {
        Camera* other = static_cast<Camera*>(group->m_objects.m_data[i]);
        if ((other->m_typeFlags & TYPE_FLAG_CAMERA) && other->m_modeType == CAMERA_MODE_LOOK_AT) {
            Vector3 pos = other->GetMode()->GetPosition();
            Vector3 seen = pos;
            float distance = (where - seen).LengthSquared();
            if (group->m_objects.m_data[i] == IComponent::m_owner) {
                // Keep to this one unless another is a good bit closer
                distance *= 0.8f * 0.8f;
            }
            if (distance < best &&
                static_cast<Camera*>(group->m_objects.m_data[i])->GetTrackedCentre(&seen, m_heightOffset) != 0) {
                if (!((where - seen).LengthSquared() > 0.01f)) {
                    bestCamera = group->m_objects.m_data[i];
                    best = distance;
                }
            }
        }
    }
    if (bestCamera != IComponent::m_owner) {
        camera->m_viewport->SwitchCamera(bestCamera, m_switchTime);
    }
}

// 0x8004F030
void LookAtCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* camera = GetCamera();
    Vector3 last = camera->m_frame->modelling.pos;
    Vector3 target;
    Vector3 pos;
    if (m_blend < 1.0f) {
        // Blending in: start from the blend's position, looking along it
        Transform matrix;
        matrix.m_flags = 0;
        Vector3 up(0.0f, 1.0f, 0.0f);
        TransformLookAt(&matrix, &m_position, &m_target, &up);
        matrix.m_flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(camera->m_frame, (RwMatrixTag*)&matrix, 0);
        MoveCameraRoom(camera, last, m_position);
        last = m_position;
    }
    if (camera->m_move != 0) {
        // Let the camera's movement part move it first
        camera->m_move->Update(a_dt);
        RwMatrixTag* frame = &camera->m_frame->modelling;
        m_position.x = frame->pos.x;
        m_position.y = frame->pos.y;
        m_position.z = frame->pos.z;
        MoveCameraRoom(camera, last, m_position);
        last = m_position;
    }
    int count = camera->GetTrackedCentre(&target, m_heightOffset);
    if (count < 0) {
        return;
    }
    IHierarchy* node = camera->m_hierarchy;
    if (node != 0 && node->GetParent() != 0) {
        GameObject* parent = node->GetParent()->GetOwner();
        Transform inverse;
        inverse.m_flags = 0;
        TransformInvert(&inverse, (Transform*)RwFrameGetLTM(parent->m_frame));
        TransformInPlace(&target, &inverse);
    }
    if (count != 0 && !m_noTarget) {
        if (m_snapTarget) {
            m_snapTarget = false;
            m_target = target;
        } else {
            float step = Lesser(a_dt / 0.4f, g_maxLookAtStep);
            m_target.x = step * (target.x - m_target.x) + m_target.x;
            m_target.y = step * (target.y - m_target.y) + m_target.y;
            m_target.z = step * (target.z - m_target.z) + m_target.z;
        }
    } else if (camera->m_move != 0) {
        // Look ahead
        RwMatrixTag* frame = &camera->m_frame->modelling;
        m_target.x = frame->at.x;
        m_target.y = frame->at.y;
        m_target.z = frame->at.z;
        m_target *= 3.0f;
        m_target += m_position;
    }
    if (m_blend >= 1.0f) {
        if (count != 0) {
            m_checkTime += a_dt;
            if (m_checkTime >= 0.1f) {
                m_checkTime = 0.0f;
                PickGroupCamera();
            }
        } else {
            return;
        }
    }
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
    Vector3 up(0.0f, 1.0f, 0.0f);
    TransformLookAt(&matrix, &pos, &target, &up);
    //! @bug: fabsf(roll) > 0.001f was meant: a negative roll is dropped. Nothing uses this: no camera
    //! drawn in the game with something to look at is placed with one
#if FIX_BUGS
    if (fabsf(roll) > 0.001f)
#else
    if (fabsf(roll > 0.001f))
#endif
    {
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
    MoveCameraRoom(camera, last, pos);
}

// 0x8004FA34
int LookAtCameraMode::SetProperty(const char* a_name, const char* a_value) {
    if (strcmp(a_name, "GroupLerpTime") == 0) {
        if (sscanf(a_value, "%f", &m_switchTime) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "NoTarget") == 0) {
        int noTarget;
        if (sscanf(a_value, "%d", &noTarget) > 0) {
            m_noTarget = noTarget > 0;
            return 1;
        }
    }
    return 0;
}
