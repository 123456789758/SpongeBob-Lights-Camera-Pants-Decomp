// The file name is made up (the original's isn't known).
// The camera: setting it up from its data, its modes, putting it in RenderWare's camera, its shake,
// its view's planes, the objects it tracks, and its script functions. The gmfCamera functions' names
// are real (scripts) behind our gmf prefix; the other names are made up. MakeUnit is an extra copy
// (the original's linker stripped it); it stands before MakePlane because its float constants come
// first in the original's data.
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IMove.h"
#include "game/rendering/Viewport.h"
#include "engine/util/SharedString.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include "engine/camera/Camera.h"
#include "engine/camera/CameraMode.h"
#include "engine/math/Origin.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "engine/world/ObjectWorld.h"
#include <stdio.h>
#include <string.h>

// RenderWare (only the parts used)
extern "C" {
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float z);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float z);
RwCamera* RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
RwCamera* RwCameraSetViewOffset(RwCamera* camera, const RwV2d* offset);
}

// What draws the world for each camera
extern ViewportManager* g_viewportManager;

// The camera's modes (each made by its own unit)
CameraMode* CreateLookAtCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateFollowCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateFreeCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateDollyCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateSplineCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateChaseCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateBossCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateFramingCameraMode(Camera* a_camera, PartData* a_data);
CameraMode* CreateTrackCameraMode(Camera* a_camera, PartData* a_data);

// Moves plane by m
void TransformPlane(ViewPlane* a_plane, const RwMatrixTag* a_matrix);

// The script types of the objects and of the vectors
extern gmType GM_GAMEOBJECT;
extern gmType GM_VECTOR3;

inline Vector3::Vector3() {}

// The shortest a shake's offsets last, and how smoothly it can move between them
#pragma explicit_zero_data on
float g_minShakePeriod = 0.0f;
float g_minShakeSmoothness = 0.0f;
float g_maxShakeSmoothness = 1.0f;
#pragma explicit_zero_data reset

// 0x80023FF8
Camera::Camera(const GameObjectHandle& a_handle, int a_type)
    : GameObject(a_handle, a_type | TYPE_FLAG_CAMERA) {
    m_modeType = CAMERA_MODE_NONE;
    m_fovX = 1.0471976f;
    m_fovY = 0.75f * m_fovX;
    m_fovX = m_fovY * g_renderSystem->GetDisplayAspect();
    m_nearPlane = 0.3f;
    m_farPlane = 500.0f;
    m_weighted = false;
    m_startPosition = 0;
    m_startZone = 0;
    m_shake = 0;
    m_viewport = 0;
    m_extraMatrix = 0;
    m_extraMatrixPre = false;
}

// 0x800240EC
Camera::~Camera() {}

// 0x80024188
void Camera::Destroy() {
    if (m_viewport != 0) {
        m_viewport->RemoveCamera(this);
        m_viewport = 0;
    }
    if (m_shake != 0) {
        MemFree(m_shake);
        m_shake = 0;
    }
    if (m_extraMatrix != 0) {
        MemFree(m_extraMatrix);
        m_extraMatrix = 0;
    }
    if (m_startPosition != 0) {
        MemFree(m_startPosition);
        m_startPosition = 0;
    }
    GameObject::Destroy();
}

// 0x8002421C
bool Camera::Init(World* a_world, ObjectData* a_data) {
    CameraData* cameraData = static_cast<CameraData*>(a_data);
    GameObject::Init(a_world, a_data);
    // The data's field of view is in degrees, up and down
    float fov = 0.017453292f * cameraData->m_fov;
    float aspect = g_renderSystem->GetDisplayAspect();
    fov = 0.75f * fov * aspect;
    SetFov(fov);
    m_viewOffsetX = cameraData->m_viewOffsetX;
    m_viewOffsetY = cameraData->m_viewOffsetY;
    m_nearPlane = cameraData->m_nearPlane;
    m_farPlane = cameraData->m_farPlane;
    m_trackNames = cameraData->m_trackNames;
    m_trackNames.TrimLeftChars("; \t");
    m_pendingNames = m_trackNames;
    m_weighted = cameraData->m_weighted != 0;
    if (m_startPosition == 0) {
        m_startPosition = (Vector3*)MemAlloc(sizeof(Vector3), 0);
    }
    *m_startPosition = Vector3(m_frame->modelling.pos);
    m_startZone = a_world->FindZone(cameraData->m_parentName);
    if (m_startZone == 0) {
        GameObject* object = a_world->FindObject(cameraData->m_parentName);
        if (object != 0 && object->m_zoneCount > 0) {
            m_startZone = object->m_zones[0];
        }
    }
    m_script = CreateIScript(this, 0, 0);
    ReleaseMove();
    if (cameraData->m_mode != 0) {
        int modeNumber = cameraData->m_mode->m_kind;
        CameraSetMode(modeNumber, cameraData->m_mode, 0.0f);
        PartData* modeData = cameraData->m_mode;
        if (modeNumber == CAMERA_MODE_LOOK_AT) {
            PartData* moveData = modeData->m_moveData;
            if (moveData != 0) {
                if (moveData->m_kind == 0) {
                    m_move = CreateIMovePhysics(this, moveData);
                } else if (moveData->m_kind == 1) {
                    m_move = CreateIMoveFrame(this, moveData, cameraData);
                } else if (moveData->m_kind == 3) {
                    m_move = CreateIMoveSpline(this, moveData);
                }
                if (m_move != 0) {
                    IMoveUpdateData update = {4, 0, false};
                    m_move->SetUpdateData(&update);
                }
            }
        }
    } else {
        ReleaseThink();
    }
    Viewport* drawer = g_viewportManager->GetFirstViewport();
    if (drawer != 0 && drawer->GetCamera() == 0) {
        drawer->PushCamera(this, true, 0.0f);
    }
    return true;
}

// 0x800244A4
bool Camera::ApplyTo(RwCamera* a_camera) {
    RwCameraSetNearClipPlane(a_camera, m_nearPlane);
    RwCameraSetFarClipPlane(a_camera, m_farPlane);
    RwFrameTransform(static_cast<RwFrame*>(a_camera->object.object.parent), RwFrameGetLTM(m_frame), 0);
    if (IsShaking()) {
        RwV3d offset;
        if (m_shake->m_period >= 0.01f) {
            float blend = m_shake->m_offsetTime / m_shake->m_period;
            float smooth = m_shake->m_smoothness;
            if (smooth > 0.001f) {
                float cosine = cos(3.1415927f * blend);
                blend += smooth * ((0.5f - 0.5f * cosine) - blend);
            }
            offset.x = blend * (m_shake->m_offset.x - m_shake->m_lastOffset.x) + m_shake->m_lastOffset.x;
            offset.y = blend * (m_shake->m_offset.y - m_shake->m_lastOffset.y) + m_shake->m_lastOffset.y;
            offset.z = blend * (m_shake->m_offset.z - m_shake->m_lastOffset.z) + m_shake->m_lastOffset.z;
        } else {
            offset = m_shake->m_offset;
        }
        RwFrameTranslate(static_cast<RwFrame*>(a_camera->object.object.parent), &offset, 1);
    }
    if (m_extraMatrix != 0) {
        if (m_extraMatrixPre) {
            RwFrameTransform(static_cast<RwFrame*>(a_camera->object.object.parent), m_extraMatrix, 1);
        } else {
            RwFrameTransform(static_cast<RwFrame*>(a_camera->object.object.parent), m_extraMatrix, 2);
        }
    }
    // Every so often its frame is made orthonormal again
    static int count = 0;
    if (count++ >= 100) {
        count = 0;
        RwFrameOrthoNormalize(static_cast<RwFrame*>(a_camera->object.object.parent));
    } else {
        static_cast<RwFrame*>(a_camera->object.object.parent)->modelling.flags |=
            MATRIX_UNIT_AXES | MATRIX_ORTHOGONAL_AXES;
        RwFrameGetLTM(static_cast<RwFrame*>(a_camera->object.object.parent))->flags |=
            MATRIX_UNIT_AXES | MATRIX_ORTHOGONAL_AXES;
    }
    float halfX = 0.5f * m_fovX;
    float halfY = 0.5f * m_fovY;
    if (m_viewport != 0) {
        halfX *= m_viewport->m_rect.m_width;
        halfY *= m_viewport->m_rect.m_height;
    }
    RwV2d window;
    window.x = tan(halfX);
    window.y = tan(halfY);
    if (window.x != a_camera->viewWindow.x || window.y != a_camera->viewWindow.y) {
        RwCameraSetViewWindow(a_camera, &window);
    }
    RwV2d offset;
    offset.x = window.x * m_viewOffsetX;
    offset.y = window.y * m_viewOffsetY;
    if (offset.x != a_camera->viewOffset.x || offset.y != a_camera->viewOffset.y) {
        RwCameraSetViewOffset(a_camera, &offset);
    }
    return true;
}

// 0x80024768
void Camera::CameraSetMode(int a_mode, PartData* a_data, float a_blendTime) {
    bool drawn = false;
    if (m_viewport != 0 && m_viewport->GetCamera() == this) {
        drawn = true;
    }
    RwV3d pos;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    RwV3d target;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    float fov = m_fovX;
    float roll = 0.0f;
    if (drawn && m_think != 0) {
        CameraMode* const last = GetMode();
        if (a_blendTime >= 0.1f) {
            pos = m_frame->modelling.pos;
            target = last->GetTarget();
        } else {
            a_blendTime = 0.0f;
        }
        roll = last->GetRoll();
        last->ApplyFov();
    } else {
        a_blendTime = 0.0f;
    }
    m_modeType = a_mode;
    switch ((signed char)a_mode) {
    case CAMERA_MODE_NONE:
        SetThink(CreateCameraMode(this, a_data));
        break;
    case CAMERA_MODE_LOOK_AT:
        SetThink(CreateLookAtCameraMode(this, a_data));
        break;
    case CAMERA_MODE_FOLLOW:
        SetThink(CreateFollowCameraMode(this, a_data));
        break;
    case CAMERA_MODE_FREE:
        SetThink(CreateFreeCameraMode(this, a_data));
        break;
    case CAMERA_MODE_DOLLY:
        SetThink(CreateDollyCameraMode(this, a_data));
        break;
    case CAMERA_MODE_SPLINE:
        SetThink(CreateSplineCameraMode(this, a_data));
        break;
    case CAMERA_MODE_CHASE:
        SetThink(CreateChaseCameraMode(this, a_data));
        break;
    case CAMERA_MODE_BOSS:
        SetThink(CreateBossCameraMode(this, a_data));
        break;
    case CAMERA_MODE_FRAMING:
        SetThink(CreateFramingCameraMode(this, a_data));
        break;
    case CAMERA_MODE_TRACK:
        SetThink(CreateTrackCameraMode(this, a_data));
        break;
    default:
        ReleaseThink();
        break;
    }
    if (drawn && m_think != 0) {
        GetMode()->BlendFrom(a_blendTime, fov, roll, &pos, &target);
    }
}

// 0x80024A28
void Camera::SetFov(float a_fov) {
    m_fovX = a_fov;
    m_fovY = m_fovX / g_renderSystem->GetDisplayAspect();
}

// 0x80024A4C
void Camera::SetExtraTransform(const RwMatrixTag* a_matrix, bool a_pre) {
    if (m_extraMatrix == 0) {
        m_extraMatrix = (RwMatrixTag*)MemAlloc(sizeof(RwMatrixTag), 0);
    }
    *m_extraMatrix = *a_matrix;
    m_extraMatrixPre = a_pre;
}

// 0x80024B30
void Camera::CameraShake(float a_in, float a_hold, float a_out, float a_period, float a_smooth,
                         const Vector3* a_amount) {
    if (m_shake == 0) {
        m_shake = (CameraShakeState*)MemAlloc(sizeof(CameraShakeState), 0);
    }
    m_shake->m_time = 0.0f;
    m_shake->m_fadeInTime = a_in;
    m_shake->m_fadeOutTime = a_out;
    m_shake->m_endTime = a_out + (a_in + a_hold);
    m_shake->m_period = a_period > g_minShakePeriod ? a_period : g_minShakePeriod;
    m_shake->m_smoothness = a_period > 0.1f ? Clamp(a_smooth, g_minShakeSmoothness, g_maxShakeSmoothness) : 0.0f;
    m_shake->m_offsetTime = m_shake->m_period;
    m_shake->m_amount = *a_amount;
    m_shake->m_offset = Vector3(0.0f, 0.0f, 0.0f);
    m_shake->Update(0.0f);
}

// 0x80024CAC
void CameraShakeState::Update(float a_dt) {
    m_time += a_dt;
    float time = m_time;
    if (time >= m_endTime) {
        m_period = -1.0f;
        return;
    }
    if (m_period >= 0.01f) {
        m_offsetTime += a_dt;
        if (m_offsetTime < m_period) {
            return;
        }
        m_offsetTime = 0.0f;
        m_lastOffset = m_offset;
        time += m_period;
    }
    // From the time to how strongly it shakes
    //! @bug: with no fade-in and a period under 0.01, CameraShake's first call (a_dt 0) divides
    //! 0 by 0. Nothing uses this: no script calls CameraShake
#if AVOID_UB || FIX_BUGS
    if (time <= m_fadeInTime && m_fadeInTime != 0.0f)
#else
    if (time <= m_fadeInTime)
#endif
    {
        time = time / m_fadeInTime;
    } else if (time > m_endTime) {
        time = 0.0f;
    } else if (time > m_endTime - m_fadeOutTime) {
        time = (m_endTime - time) / m_fadeOutTime;
    } else {
        time = 1.0f;
    }
    m_offset.x = time * RandRange(-m_amount.x, m_amount.x);
    m_offset.y = time * RandRange(-m_amount.y, m_amount.y);
    m_offset.z = time * RandRange(-m_amount.z, m_amount.z);
}

// 0x80024E94
void Camera::Restore() {
    if (m_viewport != 0) {
        m_viewport->GetCamera();
    }
    Vector3 pos = g_origin;
    if (m_startPosition != 0) {
        pos = *m_startPosition;
    }
    m_frame->modelling.pos = pos;
    if (m_startZone != 0 && m_startZone != m_zones[0]) {
        SetZones(&m_startZone, 1);
    }
    CameraUpdate(false);
}

// 0x80024F5C
// Lets the mode move the camera and, if a_findRoom is set, finds the room it has moved into
bool Camera::CameraUpdate(bool a_findRoom) {
    if (m_think != 0) {
        CameraMode* mode = static_cast<CameraMode*>(m_think);
        Vector3 pos = mode->GetPosition();
        mode->SetOwner(this);
        if (a_findRoom) {
            Zone* lastRoom = GetZone(this);
            Zone* newRoom = GetCollisionWorld(this)->FindZoneAfterMove(lastRoom, pos, mode->GetPosition());
            if (newRoom != lastRoom) {
                SetZones(&newRoom, 1);
            }
        }
    }
    return true;
}

// 0x80025034
void Camera::GetViewPlane(int a_side, ViewPlane* a_plane) {
    switch (a_side) {
    case VIEW_PLANE_NEAR:
        MakePlane(0, 1, 2, a_plane);
        break;
    case VIEW_PLANE_FAR:
        MakePlane(4, 5, 6, a_plane);
        break;
    case VIEW_PLANE_PLUS_X:
        MakePlane(4, 3, 7, a_plane);
        break;
    case VIEW_PLANE_MINUS_X:
        MakePlane(5, 2, 6, a_plane);
        break;
    case VIEW_PLANE_TOP:
        MakePlane(5, 0, 1, a_plane);
        break;
    case VIEW_PLANE_BOTTOM:
        MakePlane(6, 3, 2, a_plane);
        break;
    }
}

// Makes a_vector a unit vector (one with no length is left as zero)
// Its own, not Vector3Normalize.h's, which changes the code here
static void MakeUnit(Vector3& a_vector) {
    float len = sqrtf(a_vector.LengthSquared());
    if (len == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        float inv = 1.0f / len;
        a_vector.x *= inv;
        a_vector.y *= inv;
        a_vector.z *= inv;
    }
}

// Half a view plane's size at distance 1 for the field of view across it
static inline float HalfViewSize(float a_angle) {
    return tan(0.5f * a_angle);
}

// A corner of its view (0-3 near, 4-7 far, each going round (+x, +y), (-x, +y), (-x, -y), (+x, -y))
inline Vector3 Camera::GetViewCorner(unsigned char a_corner) {
    Vector3 corner;
    corner.x = corner.y = corner.z = 0.0f;  // not needed: all three are set below
    float halfWidth = HalfViewSize(m_fovX);
    float halfHeight = HalfViewSize(m_fovY);
    if (a_corner <= 3) {
        //! @bug: each near corner gets its own random depth, so the near plane comes out tilted.
        //! Nothing uses this: only the side and top planes are asked for, and they come out right
#if FIX_BUGS
        corner.z = m_nearPlane;
#else
        corner.z = RandRange(m_nearPlane, 2.0f);
#endif
    } else {
        corner.z = m_farPlane;
    }
    switch (a_corner) {
    case 0:
    case 3:
    case 4:
    case 7:
        corner.x = corner.z * halfWidth;
        break;
    default:
        corner.x = -corner.z * halfWidth;
        break;
    }
    switch (a_corner) {
    case 0:
    case 1:
    case 4:
    case 5:
        corner.y = corner.z * halfHeight;
        break;
    default:
        corner.y = -corner.z * halfHeight;
        break;
    }
    return corner;
}

// 0x80025110
void Camera::MakePlane(unsigned char a_corner1, unsigned char a_corner2, unsigned char a_corner3,
                       ViewPlane* a_plane) {
    Vector3 corner3 = GetViewCorner(a_corner3);
    Vector3 corner2 = GetViewCorner(a_corner2);
    Vector3 corner1 = GetViewCorner(a_corner1);
    a_plane->m_normal = Cross(corner3 - corner1, corner2 - corner1);
    MakeUnit(a_plane->m_normal);
    a_plane->m_distance = Dot(a_plane->m_normal, corner1);
    TransformPlane(a_plane, RwFrameGetLTM(m_frame));
}

// 0x8002563C
void Camera::TrackOnly(GameObject* a_object, float a_weight) {
    CameraStopTracking();
    if (a_object != 0) {
        AppendTracked(a_object, a_weight);
    }
}

// 0x800256D0
void Camera::Track(GameObject* a_object, float a_weight) {
    TrackedObject tracked;
    tracked.m_handle = a_object;
    tracked.m_weight = a_weight;
    for (unsigned int i = 0; i < m_tracked.m_size; i++) {
        if (m_tracked.m_data[i].m_weight < a_weight) {
            m_tracked.Insert(i, tracked);
            return;
        }
    }
    m_tracked.Add(tracked);
}

// 0x80025868
void Camera::CameraStopTracking() {
    m_pendingNames.Empty();
    m_tracked.Resize(0);
}

// 0x800258BC
bool Camera::LookUpTracked() {
    while (m_pendingNames.Length() != 0) {
        int end = m_pendingNames.FindFirst(';');
        String name;
        if (end < 0) {
            name = m_pendingNames;
        } else {
            name = m_pendingNames.Left(end);
        }
        name.TrimRight();
        // A name can be followed by its weight ("name:weight")
        float weight = 1.0f;
        if (name.FindFirst(':') >= 0) {
            int colon = name.FindFirst(':');
            sscanf(name.m_chars + colon + 1, "%f", &weight);
            name.Delete(colon, -1);
            name.TrimRight();
        }
        if (name.Length() != 0) {
            GameObject* object = m_world->FindObject(name.m_chars);
            if (object == 0) {
                return false;
            }
            TrackedObject& tracked = m_tracked.AddNew();
            tracked.m_handle = object;
            tracked.m_weight = weight;
        }
        if (end < 0) {
            m_pendingNames.Empty();
            return true;
        }
        m_pendingNames.Delete(0, end + 1);
        m_pendingNames.TrimLeft();
    }
    return true;
}

// 0x80025AB4
int Camera::GetTrackedCentre(Vector3* a_out, float a_heightOffset) {
    if (!LookUpTracked()) {
        return -1;
    }
    *a_out = Vector3(0.0f, 0.0f, 0.0f);
    unsigned int count = 0;
    if (m_weighted) {
        float weight;
        float total = 0.0f;
        for (unsigned int i = 0; i < m_tracked.m_size; i++) {
            GameObject* object = GetObject(m_tracked.m_data[i].m_handle);
            if (object != 0) {
                weight = m_tracked.m_data[i].m_weight;
                Vector3 pos = RwFrameGetLTM(object->m_frame)->pos;
                a_out->x += pos.x * weight;
                a_out->y += pos.y * weight;
                a_out->z += pos.z * weight;
                count++;
                total += m_tracked.m_data[i].m_weight;
            }
        }
        if (count == 0) {
            return 0;
        }
        if (fabsf(total) > 0.001f) {
            *a_out *= 1.0f / total;
        } else {
            *a_out = Vector3(0.0f, 0.0f, 0.0f);
        }
    } else {
        for (unsigned int i = 0; i < m_tracked.m_size; i++) {
            GameObject* object = GetObject(m_tracked.m_data[i].m_handle);
            if (object != 0) {
                *a_out += Vector3(RwFrameGetLTM(object->m_frame)->pos);
                count++;
            }
        }
        if (count > 1) {
            *a_out *= 1.0f / count;
        }
    }
    a_out->y += a_heightOffset;
    return count;
}

// 0x80025D64
int gmfCameraRestore(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA) != 0) {
        Camera* camera = static_cast<Camera*>(object);
        camera->Restore();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80025E94
int gmfCameraUpdate(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA) != 0) {
        Camera* camera = static_cast<Camera*>(object);
        GM_INT_PARAM(findRoom, 0, 0);
        camera->CameraUpdate(findRoom > 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80025FD4
int gmfCameraGetMode(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA) != 0) {
        Camera* camera = static_cast<Camera*>(object);
        a_thread->PushInt(camera->m_modeType);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80026048
int gmfCameraSetMode(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA) != 0) {
        Camera* camera = static_cast<Camera*>(object);
        GM_CHECK_INT_PARAM(mode, 0);
        GM_CHECK_FLOAT_PARAM(blendTime, 1);
        camera->CameraSetMode(mode, 0, blendTime);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80026118
int gmfCameraTrack(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA) != 0) {
        Camera* camera = static_cast<Camera*>(object);
        GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, track, 0);
        GM_INT_PARAM(only, 1, 0);
        GM_FLOAT_PARAM(weight, 2, 1.0f);
        if (only != 0) {
            camera->TrackOnly(track, weight);
        } else {
            camera->Track(track, weight);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Stops tracking a_object
inline void Camera::RemoveTracked(GameObject* a_object) {
    for (unsigned int i = 0; i < m_tracked.m_size; i++) {
        if (m_tracked.m_data[i].m_handle == a_object) {
            m_tracked.EraseOrdered(i);
            return;
        }
    }
    // It may not have been looked up yet
    if (m_pendingNames.Length() != 0) {
        int at = m_pendingNames.FindFirst(a_object->m_name.m_chars);
        if (at >= 0) {
            m_pendingNames.Delete(at, a_object->m_name.Length() + 1);
        }
    }
}

// 0x80026418
int gmfCameraStopTracking(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA) != 0) {
        Camera* camera = static_cast<Camera*>(object);
        if (GM_NUM_PARAMS == 0) {
            camera->CameraStopTracking();
            return GM_OK;
        }
        GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, track, 0);
        if (track != 0) {
            camera->RemoveTracked(track);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800265B4
int gmfCameraShake(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_CAMERA) != 0) {
        Camera* camera = static_cast<Camera*>(object);
        GM_CHECK_NUM_PARAMS(4);
        GM_FLOAT_PARAM(in, 0, 0.0f);
        GM_FLOAT_PARAM(hold, 1, 0.0f);
        GM_FLOAT_PARAM(out, 2, 1.0f);
        GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, amount, 3);
        GM_FLOAT_PARAM(period, 4, 0.0f);
        GM_FLOAT_PARAM(smooth, 5, 0.0f);
        camera->CameraShake(in, hold, out, period, smooth, amount);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_cameraLib[] = {
    {"CameraRestore", gmfCameraRestore},
    {"CameraUpdate", gmfCameraUpdate},
    {"CameraGetMode", gmfCameraGetMode},
    {"CameraSetMode", gmfCameraSetMode},
    {"CameraTrack", gmfCameraTrack},
    {"CameraStopTracking", gmfCameraStopTracking},
    {"CameraShake", gmfCameraShake},
};

// 0x80026814
void BindCameraLib(gmMachine* a_machine, gmType a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_cameraLib, ARRAY_SIZE(s_cameraLib));
}
