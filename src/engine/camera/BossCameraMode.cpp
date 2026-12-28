// The file name is made up (the original's isn't known).
// The camera's boss mode: it follows the object the camera tracks from behind, turning (at a
// limited speed) to keep a boss (found by name) in front, lets the stick swing it across and up
// and down, keeps it out of walls, and finds the room the camera ends up in. Its properties can be
// set by name. The property names are real (strings); the other names are made up.
#include "engine/math/Vector3Normalize.h"
#include "engine/camera/BossCameraMode.h"
#include "engine/camera/CameraModeUtil.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include "engine/math/MatrixUtil.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Vector3::Vector3() {}

// The limits of the catch-ups
float g_minBossCameraDistance = 0.5f;
float g_maxBossTargetStep = 1.0f;
float g_maxBossStickXStep = 1.0f;
float g_minBossStickPitch = -1.0f;
float g_maxBossStickPitch = 1.0f;
float g_maxBossStickYStep = 1.0f;
float g_maxBossCameraStep = 1.0f;

// The turn by a_angle about the up axis (from an identity transform)
static inline void MakeYRotation(Transform* a_matrix, float a_angle) {
    a_matrix->m_right.x = 1.0f;
    a_matrix->m_up.x = 0.0f;
    a_matrix->m_at.x = 0.0f;
    a_matrix->m_pos.x = 0.0f;
    a_matrix->m_right.y = 0.0f;
    a_matrix->m_up.y = 1.0f;
    a_matrix->m_at.y = 0.0f;
    a_matrix->m_pos.y = 0.0f;
    a_matrix->m_right.z = 0.0f;
    a_matrix->m_up.z = 0.0f;
    a_matrix->m_at.z = 1.0f;
    a_matrix->m_pos.z = 0.0f;
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    a_matrix->m_right.x = cosine;
    a_matrix->m_at.x = sine;
    a_matrix->m_right.z = -sine;
    a_matrix->m_at.z = cosine;
}

// a_vector turned about the up axis by a_angle
static inline void TurnAboutY(Vector3* a_vector, float a_angle) {
    Transform matrix;
    MakeYRotation(&matrix, a_angle);
    Vector3 turned;
    TransformPoint(&turned, a_vector, &matrix);
    a_vector->x = turned.x;
    a_vector->y = turned.y;
    a_vector->z = turned.z;
}

// Moves a_point towards a_target by a_fraction of the way
static inline void MoveTowards(Vector3* a_point, const Vector3* a_target, float a_fraction) {
    a_point->x = a_fraction * (a_target->x - a_point->x) + a_point->x;
    a_point->y = a_fraction * (a_target->y - a_point->y) + a_point->y;
    a_point->z = a_fraction * (a_target->z - a_point->z) + a_point->z;
}

// 0x8004D874
CameraMode* CreateBossCameraMode(Camera* a_camera, PartData* a_data) {
    BossCameraMode* mode = new (MemAlloc(sizeof(BossCameraMode), 0)) BossCameraMode;
    mode->SetOwner(a_camera);
    const BossCameraData* bossData = reinterpret_cast<const BossCameraData*>(a_data);
    if (bossData != 0) {
        mode->m_targetLerpTime = bossData->m_targetLerpTime;
        mode->m_cameraLerpTime = bossData->m_cameraLerpTime;
        mode->m_targetDistance = Greater(bossData->m_targetDistance, g_minBossCameraDistance);
        mode->m_cameraHeight = bossData->m_cameraHeight;
        mode->m_turnSpeed = 0.017453292f * bossData->m_turnSpeed;
        mode->m_bossName = bossData->m_bossName;
        mode->m_seenBoss = false;
        mode->m_bossHeight = bossData->m_bossHeight;
        mode->m_yawRange = 0.017453292f * bossData->m_yawRange;
        mode->m_yawTime = bossData->m_yawTime;
        mode->m_pitchRange = 0.017453292f * bossData->m_pitchRange;
        mode->m_pitchTime = bossData->m_pitchTime;
        mode->m_addUpPitch = !bossData->m_absolutePitch;
        mode->m_invertPitch = bossData->m_invertPitch != 0;
    }
    return mode;
}

// 0x8004DA30
void BossCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* const camera = GetCamera();
    Gamepad* pad = g_input->GetPad(0, INPUT_GAME);
    GameObject* player = GetTrackedObject(camera, 0);
    if (player == 0) {
        camera->LookUpTracked();
        return;
    }

    // Find the boss
    GameObject* boss;
    if ((boss = GetObject(m_boss)) == 0 && m_bossName.Length() != 0 &&
        (boss = GetCamera()->m_world->FindObject(m_bossName.m_chars)) != 0) {
        m_boss = boss;
    }
    if (boss != 0) {
        const RwV3d& bossPos = boss->m_frame->modelling.pos;
        m_bossPosition.x = bossPos.x;
        m_bossPosition.y = bossPos.y;
        m_bossPosition.z = bossPos.z;
        m_seenBoss = true;
    } else if (!m_seenBoss) {
        return;
    }

    // The look: above the object, raised towards halfway up to the boss when the camera's close
    Vector3 camPos(camera->m_frame->modelling.pos);
    Vector3 look;
    Vector3 pos;
    look = player->m_frame->modelling.pos;
    look.y += 1.0f;
    float mid = 0.5f * (m_bossHeight + (look.y - 1.0f + m_bossPosition.y));
    if (mid > look.y) {
        float dist = sqrtf((look - camPos).LengthSquared());
        look.y = (dist / m_targetDistance) * (mid - look.y) + look.y;
    }
    if (m_snapTarget) {
        m_snapTarget = false;
        m_target = look;
        m_facing.x = m_bossPosition.x - m_target.x;
        m_facing.y = m_bossPosition.y - m_target.y;
        m_facing.z = m_bossPosition.z - m_target.z;
        m_facing.y = 0.0f;
        Normalize(m_facing);
        m_stickX = 0.0f;
        m_stickY = 0.0f;
    } else if (m_targetLerpTime < 0.01f) {
        m_target = look;
    } else {
        MoveTowards(&m_target, &look, Lesser(a_dt / m_targetLerpTime, g_maxBossTargetStep));
    }

    // The stick
    float stickX = 0.0f;
    float stickY = 0.0f;
    if (pad != 0) {
        stickX = pad->m_axes[2] / 127.0f;
        stickY = pad->m_axes[3] / 127.0f;
        if (m_invertPitch) {
            stickY = -stickY;
        }
    }
    if (m_yawTime < 0.01f) {
        m_stickX = stickX;
    } else {
        m_stickX = Lerp(m_stickX, stickX, Lesser(a_dt / m_yawTime, g_maxBossStickXStep));
    }
    if (m_addUpPitch) {
        m_stickY = Clamp(m_pitchTime * (stickY * a_dt) + m_stickY, g_minBossStickPitch, g_maxBossStickPitch);
    } else {
        if (m_pitchTime < 0.01f) {
            m_stickY = stickY;
        } else {
            m_stickY = Lerp(m_stickY, stickY, Lesser(a_dt / m_pitchTime, g_maxBossStickYStep));
        }
    }

    // Turn towards the boss
    pos.x = m_bossPosition.x - m_target.x;
    pos.y = m_bossPosition.y - m_target.y;
    pos.z = m_bossPosition.z - m_target.z;
    pos.y = 0.0f;
    float length = Normalize(pos);
    if (length > 0.5f && a_dt > 0.001f) {
        float angle;
        if (Dot(pos, m_facing) < 1.0f) {
#if AVOID_UB
            // rounding can take the dot product below -1, where acos has no answer
            angle = acos(Greater(Dot(pos, m_facing), -1.0f));
#else
            angle = acos(Dot(pos, m_facing));
#endif
        } else {
            angle = 0.0f;
        }
        float step;
        if (m_turnSpeed > 0.0f && angle > (step = m_turnSpeed * a_dt)) {
            Transform matrix;
            if (Dot(Vector3(m_facing.z, 0.0f, -m_facing.x), pos) < 0.0f) {
                MakeYRotation(&matrix, -m_turnSpeed * a_dt);
            } else {
                MakeYRotation(&matrix, step);
            }
            TransformInPlace(&m_facing, &matrix);
            pos = m_facing;
            Normalize(pos);
        } else {
            m_facing = pos;
        }
    } else {
        pos = m_facing;
    }

    // Swing it with the stick
    float pitch = m_stickY * m_pitchRange;
    float sine = sin(pitch);
    float cosine = cos(pitch);
    pos *= cosine;
    pos.y = sine;
    TurnAboutY(&pos, m_stickX * m_yawRange);

    // Where the camera wants to be, kept out of walls
    float back = -m_targetDistance;
    Vector3 wanted;
    wanted.x = pos.x * back + m_target.x;
    wanted.y = pos.y * back + m_target.y;
    wanted.z = pos.z * back + m_target.z;
    wanted.y += m_cameraHeight - 1.0f;
    CollisionHit hit;
    if (GetCamera()->m_world->m_collisionWorld->CastSphere(0.05f + 0.01f, &m_target, &wanted, &hit, GROUP_LEVEL_ONLY,
                                                           (unsigned int)player->m_zones[0])) {
        PullBack(&wanted, m_target, hit.m_fraction);
    }
    if (m_cameraLerpTime < 0.01f) {
        m_position = wanted;
    } else {
        MoveTowards(&m_position, &wanted, Lesser(a_dt / m_cameraLerpTime, g_maxBossCameraStep));
    }

    // Blend in from the last mode
    if (m_blend < 1.0f) {
        m_blend = m_blendRate * a_dt + m_blend;
        if (m_blend > 1.0f) {
            m_blend = 1.0f;
        }
        float ease = -0.5f * cosf(3.1415927f * m_blend) + 0.5f;
        pos.x = ease * (m_position.x - m_blendFromPosition.x) + m_blendFromPosition.x;
        pos.y = ease * (m_position.y - m_blendFromPosition.y) + m_blendFromPosition.y;
        pos.z = ease * (m_position.z - m_blendFromPosition.z) + m_blendFromPosition.z;
        look.x = ease * (m_target.x - m_blendFromTarget.x) + m_blendFromTarget.x;
        look.y = ease * (m_target.y - m_blendFromTarget.y) + m_blendFromTarget.y;
        look.z = ease * (m_target.z - m_blendFromTarget.z) + m_blendFromTarget.z;
        camera->SetFov(ease * (m_fov - m_blendFromFov) + m_blendFromFov);
    } else {
        pos = m_position;
        look = m_target;
    }
    Transform matrix;
    matrix.m_flags = 0;
    Vector3 up(0.0f, 1.0f, 0.0f);
    TransformLookAt(&matrix, &pos, &look, &up);
    matrix.m_flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(camera->m_frame, (RwMatrixTag*)&matrix, 0);

    // The room the camera ends up in
    ICollide* body;
    if (player->m_zoneCount != 0 && (body = player->m_collide) != 0 && body->m_object != 0) {
        look = *body->m_object->GetCenter();
        Zone* room;
        if (camera->m_zoneCount > 0) {
            room = camera->m_zones[0];
        } else {
            room = 0;
        }
        Zone* newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(player->m_zones[0], look, pos);
        if (newRoom != 0 && newRoom != room) {
            camera->SetZones(&newRoom, 1);
        }
    } else if (camera->m_zoneCount != 0) {
        Zone* room = camera->m_zones[0];
        Zone* newRoom = camera->m_world->m_collisionWorld->FindZoneAfterMove(room, camPos, pos);
        if (newRoom != 0 && newRoom != room) {
            camera->SetZones(&newRoom, 1);
        }
    }
}

// 0x8004E9DC
int BossCameraMode::SetProperty(const char* a_name, const char* a_value) {
    if (strcmp(a_name, "TargetLerpTime") == 0) {
        if (sscanf(a_value, "%f", &m_targetLerpTime) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "CameraLerpTime") == 0) {
        if (sscanf(a_value, "%f", &m_cameraLerpTime) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "TargetDistance") == 0) {
        if (sscanf(a_value, "%f", &m_targetDistance) > 0) {
            if (m_targetDistance < 0.5f) {
                m_targetDistance = 0.5f;
            }
            return 1;
        }
    } else if (strcmp(a_name, "CameraHeight") == 0) {
        if (sscanf(a_value, "%f", &m_cameraHeight) > 0) {
            return 1;
        }
    } else if (strcmp(a_name, "BossName") == 0) {
        m_bossName = a_value;
        m_seenBoss = false;
        return 1;
    }
    return 0;
}

// 0x8004EB88
BossCameraMode::~BossCameraMode() {}
