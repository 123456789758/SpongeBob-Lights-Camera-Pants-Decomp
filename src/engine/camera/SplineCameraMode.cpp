// The file name is made up (the original's isn't known).
// The camera's path mode: the camera rides along a path (found by name), sliding along it to stay
// between the least and most distance from the objects it tracks, or as the right stick pushes it,
// while it looks at them. The property names are real (strings); the other names are made up.
#include "engine/camera/SplineCameraMode.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/Spline.h"
#include "engine/input/Gamepad.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Vector3::Vector3() {}

// The most it moves towards the objects in a frame, and the most it slides (either way) to keep
// its distance
float g_maxSplineTargetStep = 1.0f;
float g_minSplineSlide = -3.0f;
float g_maxSplineSlide = 3.0f;

// 0x800533E0
CameraMode* CreateSplineCameraMode(Camera* a_camera, PartData* a_data) {
    SplineCameraMode* mode = new (MemAlloc(sizeof(SplineCameraMode), 0)) SplineCameraMode;
    mode->SetOwner(a_camera);
    const SplineCameraData* splineData = reinterpret_cast<const SplineCameraData*>(a_data);
    if (splineData != 0) {
        mode->m_splineName = splineData->m_splineName;
        mode->m_spline.m_value = 0;
        mode->m_snapTarget = true;
        mode->SetDistances(splineData->m_wantDistance, splineData->m_minDistance, splineData->m_maxDistance);
        mode->m_targetLerpTime = splineData->m_targetLerpTime;
        mode->m_slideSpeed = splineData->m_slideSpeed;
    }
    return mode;
}

// 0x80053500
void SplineCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* camera = GetCamera();
    Spline* path = static_cast<Spline*>(GetObject(m_spline));
    if (path == 0) {
        GameObject* found = camera->m_world->FindObject(m_splineName.m_chars);
        if (found == 0 || !(found->m_typeFlags & TYPE_FLAG_SPLINE)) {
            return;
        }
        path = static_cast<Spline*>(found);
        m_spline = path;
    }
    Vector3 target;
    if (camera->GetTrackedCentre(&target, 1.0f) < 0) {
        return;
    }
    Vector3 last = camera->m_frame->modelling.pos;
    Vector3 pos;
    Zone* room;
    bool moving = false;
    if (m_snapTarget) {
        m_snapTarget = false;
        m_target = target;
        m_slideVelocity = 0.0f;
        m_splinePosition = path->FindNearestPlace(-1.0f, &m_blendFromPosition);
        path->GetPosition(m_splinePosition, &m_position);
    } else {
        moving = fabsf(m_target.x - target.x) > 0.01f || fabsf(m_target.z - target.z) > 0.01f;
        if (m_targetLerpTime < 0.01f) {
            m_target = target;
        } else {
            float step = Lesser(a_dt / m_targetLerpTime, g_maxSplineTargetStep);
            m_target.x = step * (target.x - m_target.x) + m_target.x;
            m_target.y = step * (target.y - m_target.y) + m_target.y;
            m_target.z = step * (target.z - m_target.z) + m_target.z;
        }
    }

    // Slide to keep the distance
    pos.x = m_target.x - m_position.x;
    pos.y = m_target.y - m_position.y;
    pos.z = m_target.z - m_position.z;
    pos.y = 0.0f;
    float dist = Normalize(pos);
    float nearDistance = 0.1f * (m_maxDistance - m_wantDistance) + m_wantDistance;
    if (dist > 0.1f + nearDistance) {
        float nearest = path->FindNearestPlace(-1.0f, &m_target);
        float far = dist < m_maxDistance ? (dist - nearDistance) / (m_maxDistance - nearDistance) : 1.0f;
        float eased = -0.5f * cosf(3.1415927f * far) + 0.5f;
        float gap = path->GetDistanceBetween(m_splinePosition, nearest);
        float slide = Clamp(gap, g_minSplineSlide, g_maxSplineSlide);
        m_slideVelocity = Lerp(m_slideVelocity, m_slideSpeed * (eased * slide), 0.2f);
    } else if (moving && dist < m_minDistance) {
        float nearest = path->FindNearestPlace(-1.0f, &m_target);
        float closeness = 1.0f - dist / m_minDistance;
        float velocity = path->GetDistanceBetween(m_splinePosition, nearest) < 0.0f ? m_slideSpeed : -m_slideSpeed;
        float speed = 8.0f * (closeness * velocity);
        m_slideVelocity = Lerp(m_slideVelocity, speed, 0.2f);
    }

    // Slide as the stick pushes it
    Gamepad* pad = g_input->GetPad(0, INPUT_GAME);
    if (pad != 0) {
        float stickX = pad->m_axes[2] / -127.0f;
        float stickY = pad->m_axes[3] / -127.0f;
        RwMatrixTag* matrix = RwFrameGetLTM(camera->m_frame);
        const RwV3d& right = matrix->right;
        Vector3 push;
        push.x = right.x * stickX;
        push.y = right.y * stickX;
        push.z = right.z * stickX;
        Vector3 side = CrossProduct(Vector3(right), Vector3(0.0f, 1.0f, 0.0f));
        push.x += side.x * stickY;
        push.y += side.y * stickY;
        push.z += side.z * stickY;
        Vector3 along;
        path->GetDirection(m_splinePosition, &along);
        Normalize(along);
        m_slideVelocity = Lerp(m_slideVelocity, m_slideSpeed * Dot(along, push), 0.2f);
    }
    if (fabsf(m_slideVelocity) > 0.01f) {
        path->Advance(m_slideVelocity * a_dt, &m_splinePosition);
        path->GetPosition(m_splinePosition, &m_position);
    }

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
    } else {
        pos = m_position;
        target = m_target;
    }
    Transform matrix;
    matrix.m_flags = 0;
    Vector3 up(0.0f, 1.0f, 0.0f);
    TransformLookAt(&matrix, &pos, &target, &up);
    matrix.m_flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(camera->m_frame, (RwMatrixTag*)&matrix, 0);
    room = camera->m_zones[0];
    Zone* newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(room, last, pos);
    if (newRoom != room) {
        camera->SetZones(&newRoom, 1);
    }
}

// 0x80053E30
int SplineCameraMode::SetProperty(const char* a_name, const char* a_value) {
    if (strcmp(a_name, "Spline") == 0) {
        m_splineName = a_value;
        m_spline.m_value = 0;
        m_snapTarget = true;
        return 1;
    }
    if (strcmp(a_name, "SetSplineSmooth") == 0) {
        // A new path, blended onto over the given time
        char splineName[256];
        float time = 0.0f;
        sscanf(a_value, "%s %f", splineName, &time);
        float blend = time;
        m_splineName = splineName;
        m_spline.m_value = 0;
        m_snapTarget = true;
        if (blend > 0.1f) {
            m_blendFromPosition = m_position;
            m_blendFromTarget = m_target;
            m_blendFromFov = m_fov;
            m_blend = 0.0f;
            m_blendRate = 1.0f / blend;
            if (GetCamera()->m_zoneCount != 0) {
                Update(0.0f);
            }
        }
        return 1;
    }
    if (strcmp(a_name, "MinDist") == 0) {
        if (sscanf(a_value, "%f", &m_minDistance) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "MaxDist") == 0) {
        if (sscanf(a_value, "%f", &m_maxDistance) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "WantDist") == 0) {
        if (sscanf(a_value, "%f", &m_wantDistance) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "TargetLerpTime") == 0) {
        if (sscanf(a_value, "%f", &m_targetLerpTime) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "SlideSpeed") == 0 && sscanf(a_value, "%f", &m_slideSpeed) > 0) {
        return 1;
    }
    return 0;
}
