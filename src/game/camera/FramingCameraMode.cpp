// The file name is made up (the original's isn't known).
// The camera mode that frames the objects the camera tracks: it backs off until they all fit its
// field of view. The names are made up; unknown ones keep their addresses.
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Player.h"
#include "game/camera/FramingCameraMode.h"
#include "engine/physics/Transform.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/camera/CameraModeUtil.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/world/Zone.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/math/Frustum.h"
#include "engine/math/MatrixUtil.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/objects/parts/Module.h"
#include "engine/cutscenes/CutScenePlayer.h"
#include "engine/math/VectorSet.h"

inline Vector3::Vector3() {}

// The most of the way to the new spot that one update moves the camera: forward, back, and both
float g_maxMoveInStep = 1.0f;
float g_maxMoveOutStep = 1.0f;
float g_maxFramingMoveStep = 1.0f;

bool IntersectPlanes(const Plane* a_first, const Plane* a_second, Vector3* a_point,
                     Vector3* a_direction, float a_epsilon);

static inline Vector3 GetViewDirection(const Camera* a_camera) {
    return a_camera->m_frame->modelling.at;
}

// 0x801CDD44
// The mode starts looking the way the camera does
CameraMode* CreateFramingCameraMode(Camera* a_camera, PartData* a_data) {
    FramingCameraMode* mode = new (MemAlloc(sizeof(FramingCameraMode), 0)) FramingCameraMode;
    mode->SetOwner(a_camera);
    Vector3 at = GetViewDirection(a_camera);
    Plane plane;
    plane.m_distance = Dot(at, mode->m_position);
    plane.m_normal = at;
    mode->SetViewPlane(&plane);
    if (a_data != 0) {
        FramingCameraData* settings = reinterpret_cast<FramingCameraData*>(a_data);
        mode->m_fovFractionX = settings->m_fovFractionX;
        mode->m_fovFractionY = settings->m_fovFractionY;
        mode->m_minDistance = settings->m_minDistance;
        mode->m_maxDistance = settings->m_maxDistance;
        mode->m_offset.x = settings->m_offsetX;
        mode->m_offset.y = settings->m_offsetY;
        mode->m_offset.z = settings->m_offsetZ;
        mode->m_moveTime = settings->m_moveTime;
        mode->m_moveInTime = settings->m_moveInTime;
        mode->m_moveOutTime = settings->m_moveOutTime;
        if (settings->m_limitHeight) {
            mode->SetHeightRange(settings->m_minHeight, settings->m_maxHeight);
        }
    }
    return mode;
}

// 0x801CDF34
void FramingCameraMode::SetViewPlane(const Plane* a_plane) {
    m_viewPlane = *a_plane;
    Vector3 right = CrossProduct(m_viewPlane.m_normal, Vector3(0.0f, 1.0f, 0.0f));
    Normalize(right);
    Vector3 up = CrossProduct(right, m_viewPlane.m_normal);
    Normalize(up);
    CopyToRw(m_axes.right, right);
    CopyToRw(m_axes.up, up);
    CopyToRw(m_axes.at, m_viewPlane.m_normal);
}

// Moves each of the four planes out until a_point is on its inner side
static inline void ExpandPlanes(Plane* a_planes, const Vector3& a_point) {
    for (int i = 0; i < 4; i++) {
        float distance = Dot(a_planes[i].m_normal, a_point);
        if (distance < a_planes[i].m_distance) {
            a_planes[i].m_distance = distance;
        }
    }
}

// Of two places along the view, the one farther back. Not Lesser, which changes the code here.
static inline float NearerOf(float a_first, float a_second) {
    return a_second < a_first ? a_second : a_first;
}

static inline float LimitBetween(float a_max, float a_value, float a_min) {
    return a_value < a_min ? a_min : (a_value > a_max ? a_max : a_value);
}

static inline Vector3 ObjectPosition(const GameObject* a_object) {
    return RwFrameGetLTM(a_object->m_frame)->pos;
}

// a_vector turned by a_matrix
static inline void RotateByAxes(Vector3& a_out, const Vector3& a_vector, const RwMatrixTag& a_matrix) {
    a_out.x = a_vector.x * a_matrix.right.x + a_vector.y * a_matrix.up.x + a_vector.z * a_matrix.at.x;
    a_out.y = a_vector.x * a_matrix.right.y + a_vector.y * a_matrix.up.y + a_vector.z * a_matrix.at.y;
    a_out.z = a_vector.x * a_matrix.right.z + a_vector.y * a_matrix.up.z + a_vector.z * a_matrix.at.z;
}

static inline void PointAlong(Vector3& a_out, const Vector3& a_start, const Vector3& a_direction,
                              float a_distance) {
    a_out.x = a_direction.x * a_distance + a_start.x;
    a_out.y = a_direction.y * a_distance + a_start.y;
    a_out.z = a_direction.z * a_distance + a_start.z;
}

// 0x801CE200
// Puts the camera where every tracked object (and the top of its collision) is in view
void FramingCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    Camera* camera = static_cast<Camera*>(IComponent::m_owner);
    if (!camera->LookUpTracked() || camera->m_tracked.m_size == 0) {
        return;
    }
    Vector3 last = camera->m_frame->modelling.pos;
    Vector3 position = ObjectPosition(GetTrackedObject(camera, 0));
    position.y = Clamp(position.y, m_minHeight, m_maxHeight);
    float minDepth;
    float maxDepth;
    minDepth = maxDepth = Dot(m_viewPlane.m_normal, position);
    int count = camera->m_tracked.m_size;
    Vector3 eye;
    if (count > 1) {
        Vector3 fwd;
        Vector3 up;
        Vector3 right;
        right = m_axes.right;
        up = m_axes.up;
        fwd = m_axes.at;
        Frustum view;
        view.SetPerspective(camera->m_fovX * m_fovFractionX, camera->m_fovY * m_fovFractionY, 1.0f, 10.0f,
                            &position, &fwd, &right, &up);
        Plane* planes = view.m_planes;
        for (int i = 0; i < count; i++) {
            GameObject* object = GetTrackedObject(camera, i);
            position = ObjectPosition(object);
            position.y = Clamp(position.y, m_minHeight, m_maxHeight);
            if (i > 0) {
                float depth = Dot(fwd, position);
                if (depth < minDepth) {
                    minDepth = depth;
                }
                if (depth > maxDepth) {
                    maxDepth = depth;
                }
                ExpandPlanes(&planes[2], position);
            }
            if (object->m_collide != 0) {
                position.y = Clamp(position.y + object->m_collide->m_object->m_extent.y, m_minHeight, m_maxHeight);
                ExpandPlanes(&planes[2], position);
            }
        }
        Vector3 verticalPoint;
        Vector3 sidePoint;
        Vector3 dir;
        IntersectPlanes(&planes[4], &planes[5], &verticalPoint, &dir, 1e-6f);
        IntersectPlanes(&planes[2], &planes[3], &sidePoint, &dir, 1e-6f);
        float sideways = Dot(right, sidePoint);
        float upward = Dot(up, verticalPoint);
        float forward = LimitBetween(minDepth - m_minDistance,
                                     NearerOf(Dot(fwd, sidePoint), Dot(fwd, verticalPoint)),
                                     minDepth - m_maxDistance);
        sideways += m_offset.x;
        upward += m_offset.y;
        RotateByAxes(eye, Vector3(sideways, upward, forward + m_offset.z), m_axes);
    } else {
        Vector3 offset;
        RotateByAxes(offset, m_offset, m_axes);
        PointAlong(eye, position, m_viewPlane.m_normal, -m_minDistance);
        eye += offset;
    }

    // Ease the camera toward it
    if (m_snapTarget) {
        m_snapTarget = false;
        m_position = eye;
    } else {
        float oldDepth = Dot(m_viewPlane.m_normal, m_position);
        float eyeDepth = Dot(m_viewPlane.m_normal, eye);
        if (oldDepth < eyeDepth && m_moveInTime > 0.01f) {
            float step = Lesser(a_dt / m_moveInTime, g_maxMoveInStep);
            eyeDepth = step * (eyeDepth - oldDepth) + oldDepth;
        } else if (oldDepth > eyeDepth && m_moveOutTime > 0.01f) {
            float step = Lesser(a_dt / m_moveOutTime, g_maxMoveOutStep);
            eyeDepth = step * (eyeDepth - oldDepth) + oldDepth;
        }
        if (m_moveTime < 0.01f) {
            m_position = eye;
        } else {
            SetLerp(m_position, m_position, eye, Lesser(a_dt / m_moveTime, g_maxFramingMoveStep));
        }
        AddScaled(m_position, m_viewPlane.m_normal, eyeDepth - Dot(m_viewPlane.m_normal, m_position));
    }
    float mid = 0.5f * (maxDepth - minDepth) + minDepth;
    PointAlong(m_target, m_position, m_viewPlane.m_normal, mid - Dot(m_viewPlane.m_normal, m_position));

    // Blend in from the last mode
    Vector3 pos;
    Vector3 look;
    if (m_blend < 1.0f) {
        m_blend = m_blendRate * a_dt + m_blend;
        if (m_blend > 1.0f) {
            m_blend = 1.0f;
        }
        float fraction = -0.5f * cosf(3.1415927f * m_blend) + 0.5f;
        SetLerp(pos, m_blendFromPosition, m_position, fraction);
        SetLerp(look, m_blendFromTarget, m_target, fraction);
        camera->SetFov(fraction * (m_fov - m_blendFromFov) + m_blendFromFov);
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
    if (camera->m_zoneCount != 0) {
        Zone* room = camera->m_zones[0];
        Zone* now = camera->m_world->m_collisionWorld->FindZoneAfterMove(room, last, pos);
        if (now != 0 && now != room) {
            camera->SetZones(&now, 1);
        }
    }
}

// 0x801CECAC
FramingCameraMode::~FramingCameraMode() {
}
