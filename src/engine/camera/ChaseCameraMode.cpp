// The file name is made up (the original's isn't known).
// The camera's chase mode: the camera stays behind the object it tracks (the way the object faces,
// or the way the camera does), further back the faster the object moves, pulled in short of walls,
// and kept between a little nearer and a little further than its distance. The property names are
// real (strings): "LockRotation" makes it go the way the camera faces; "TargetLerpTime" is
// misleading, as it sets how much the speed adds to the distance (nothing sends it, and the level
// data has 0). The other names are made up.
#include "engine/camera/ChaseCameraMode.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Vector3::Vector3() {}

// The most it moves towards where it's to be in a frame
float g_maxChaseCameraStep = 1.0f;

// 0x800541AC
CameraMode* CreateChaseCameraMode(Camera* a_camera, PartData* a_data) {
    ChaseCameraMode* mode = new (MemAlloc(sizeof(ChaseCameraMode), 0)) ChaseCameraMode;
    mode->SetOwner(a_camera);
    const ChaseCameraData* chaseData = reinterpret_cast<const ChaseCameraData*>(a_data);
    if (chaseData != 0) {
        mode->m_speedDistance = chaseData->m_speedDistance;
        mode->m_cameraLerpTime = chaseData->m_cameraLerpTime;
        mode->m_distance = chaseData->m_distance;
        //! @bug: overwritten below: m_lookHeight was meant, which stays 1 (mg_0028's cameras have 2.5).
        //! Not part of FIX_BUGS, as the car is then lower on the screen, behind the lap counter
#if FLOOR_IT_CAMERA_FIX
        mode->m_lookHeight = chaseData->m_lookHeight;
#else
        mode->m_cameraHeight = chaseData->m_lookHeight;
#endif
        mode->m_cameraHeight = chaseData->m_cameraHeight;
    }
    return mode;
}

// 0x8005428C
void ChaseCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* camera = static_cast<Camera*>(IComponent::m_owner);
    GameObject* player = GetTrackedObject(camera, 0);
    if (player != 0) {
        Vector3 last = camera->m_frame->modelling.pos;
        RwMatrixTag* frame = &player->m_frame->modelling;
        Vector3 target = frame->pos;
        if (m_useCameraFacing) {
            frame = &GetCamera()->m_frame->modelling;
        }
        target.y += m_lookHeight;
        if (m_snapTarget) {
            m_snapTarget = false;
            m_target = target;
        } else {
            m_target = target;
        }
        // Further back the faster it goes
        float dist = m_distance;
        IMoveBiPed* mover;
        if (player->m_move != 0 && player->m_move->GetType() == 3) {
            mover = static_cast<IMoveBiPed*>(player->m_move);
        } else {
            mover = 0;
        }
        if (mover != 0) {
            const Vector3* velocity = mover->GetImpulse();
            float speed = sqrtf(velocity->x * velocity->x + velocity->z * velocity->z);
            dist = m_speedDistance * (dist * speed) + dist;
        }
        Vector3 pos = frame->at;
        pos.y = 0.0f;
        Normalize(pos);
        Vector3 from = m_target;
        from.y += m_cameraHeight - m_lookHeight;
        float back = -dist;
        Vector3 to(pos.x * back + from.x, pos.y * back + from.y, pos.z * back + from.z);
        bool clear = true;
        CollisionHit hit;
        CollisionWorld* world = GetCamera()->m_world->m_collisionWorld;
        // (the radius is written as a sum: its constant differs from 0.06f in the last bit)
        if (player->m_zoneCount != 0 &&
            world->CastSphere(0.05f + 0.01f, &from, &to, &hit, GROUP_LEVEL_ONLY,
                              (unsigned int)player->m_zones[0])) {
            clear = false;
            PullBack(&to, from, hit.m_fraction);
        }
        if (m_cameraLerpTime < 0.1f) {
            m_position = to;
        } else {
            float step = Lesser(a_dt / m_cameraLerpTime, g_maxChaseCameraStep);
            m_position.x = step * (to.x - m_position.x) + m_position.x;
            m_position.y = step * (to.y - m_position.y) + m_position.y;
            m_position.z = step * (to.z - m_position.z) + m_position.z;
        }
        if (clear) {
            // Keep it from getting too near or too far
            Vector3 offset = m_position - m_target;
            float length = sqrtf(offset.LengthSquared());
            if (length > 1e-6f) {
                Vector3 dir = offset;
                float minLength = 0.95f * dist;
                float maxLength = 1.15f * dist;
                if (length < minLength) {
                    float height = m_position.y;
                    dir *= 1.0f / length;
                    dir *= minLength;
                    m_position = m_target + dir;
                    m_position.y = height;
                } else if (length > maxLength) {
                    float height = m_position.y;
                    dir *= 1.0f / length;
                    dir *= maxLength;
                    Vector3 farPoint = m_target + dir;
                    m_position *= 0.75f;
                    m_position += farPoint * 0.25f;
                    m_position.y = height;
                }
            }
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

        // Move into the room it's now in (from the object, if it's on the ground)
        CollisionObject* ground;
        if (player->m_zoneCount != 0 && player->m_collide != 0 &&
            (ground = player->m_collide->m_object) != 0) {
            target = ground->m_center;
            Zone* room = camera->m_zoneCount > 0 ? camera->m_zones[0] : 0;
            Zone* newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(player->m_zones[0], target, pos);
            if (newRoom != 0 && newRoom != room) {
                camera->SetZones(&newRoom, 1);
            }
        } else {
            if (camera->m_zoneCount != 0) {
                Zone* room = camera->m_zones[0];
                Zone* newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(room, last, pos);
                if (newRoom != 0 && newRoom != room) {
                    camera->SetZones(&newRoom, 1);
                }
            }
        }
    } else {
        camera->LookUpTracked();
    }
}

// 0x80054C8C
int ChaseCameraMode::SetProperty(const char* a_name, const char* a_value) {
    if (strcmp(a_name, "LockRotation") == 0) {
        int lock;
        if (sscanf(a_value, "%d", &lock) > 0) {
            if (lock != 0) {
                m_useCameraFacing = true;
            } else {
                m_useCameraFacing = false;
            }
        }
        return 1;
    }
    if (strcmp(a_name, "TargetLerpTime") == 0) {
        if (sscanf(a_value, "%f", &m_speedDistance) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "CameraLerpTime") == 0) {
        if (sscanf(a_value, "%f", &m_cameraLerpTime) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "TargetDistance") == 0) {
        if (sscanf(a_value, "%f", &m_distance) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "CameraHeight") == 0 && sscanf(a_value, "%f", &m_cameraHeight) > 0) {
        return 1;
    }
    return 0;
}
