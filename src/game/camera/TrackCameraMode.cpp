// The file name is made up (the original's isn't known).
// The camera mode that follows a camera track, keeping an offset from it or looking at the camera's
// target, and its script functions. The names are made up except the script functions' after the gmf
// prefix (real); unknown ones keep their addresses.

#include "game/util/RenderMatrix.h"
#include "game/camera/TrackCameraMode.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/world/World.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmVector3Lib.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>
#include <new>

inline Vector3::Vector3() {}

#pragma explicit_zero_data on

int g_minTargetMode = 0;
int g_maxTargetMode = 3;
float g_minPlayPos = 0.0f;
float g_maxPlayPos = 1.0f;

void BindTrackCamLib(gmMachine* a_machine);
int gmfTrackCam_IsNotOnViewPort(gmThread* a_thread);

extern gmFunctionEntry s_trackCamLib[11];

static inline TrackCameraMode* GetTrackCamera(gmThread* a_thread);

static inline int ClampTargetMode(int a_mode) {
    if (a_mode < g_minTargetMode) {
        return g_minTargetMode;
    }
    if (a_mode > g_maxTargetMode) {
        return g_maxTargetMode;
    }
    return a_mode;
}

// 0x801FF988
CameraMode* CreateTrackCameraMode(Camera* a_camera, PartData* a_data) {
    TrackCameraMode* mode = (TrackCameraMode*)MemAlloc(sizeof(TrackCameraMode), 0);
    new (mode) TrackCameraMode;
    mode->SetOwner(a_camera);
    //! @bug: m_autoPlay is only set from a_data. A mode made without data would read it uninitialized
    //! when a track is loaded and might start playing by itself. Nothing uses this: no script calls
    //! CameraSetMode
    if (a_data != 0) {
        TrackCameraData* settings = (TrackCameraData*)a_data;
        mode->m_trackName = settings->m_trackName;
        mode->m_posOffset = settings->m_posOffset;
        mode->m_rotOffset = settings->m_rotOffset;
        mode->m_autoPlay = settings->m_autoPlay;
        mode->m_looping = settings->m_looping;
        mode->m_targetMode = ClampTargetMode(settings->m_targetMode);
    }
    BindTrackCamLib(g_scriptMachine);
    return mode;
}

// 0x801FFB54
bool TrackCameraMode::Activate() {
    return LoadTrack(m_trackName.CStr());
}

// 0x801FFB78
void TrackCameraMode::Deactivate() {
    ReleaseTrack();
}

// 0x801FFB98
bool TrackCameraMode::LoadTrack(const char* a_name) {
    ResourceFile* resource = LoadResourceOfType(a_name, FindResourceType("camtrack"), 0);
    if (resource != 0) {
        m_track = (CameraTrack*)resource->GetData();
        if (m_track == 0) {
            resource->Release();
            return false;
        }
        m_trackName = a_name;
        Reset();
        if (m_autoPlay) {
            m_isPlaying = true;
        }
        return true;
    }
    return false;
}

// 0x801FFC54
void TrackCameraMode::ReleaseTrack() {
    if (m_track != 0) {
        ResourceFile* resource = FindResource(m_trackName.CStr());
        if (resource != 0) {
            resource->Release();
        }
    }
    m_track = 0;
}

// The camera's tracked object at a_index (NULL if it has none; one that's gone is taken off the list)
static inline GameObject* GetTrackedTarget(Camera* a_camera, unsigned int a_index) {
    if (a_index >= a_camera->m_tracked.m_size) {
        return 0;
    }
    GameObject* target = GetObject(a_camera->m_tracked.m_data[a_index].m_handle);
    if (target == 0) {
        a_camera->m_tracked.EraseOrdered(a_index);
    }
    return target;
}

// Moves a_vector back towards a_from: a_fraction 0 gives a_from
static inline void BlendFromStart(Vector3& a_vector, const Vector3& a_from, float a_fraction) {
    a_vector.x = (a_vector.x - a_from.x) * a_fraction + a_from.x;
    a_vector.y = (a_vector.y - a_from.y) * a_fraction + a_from.y;
    a_vector.z = (a_vector.z - a_from.z) * a_fraction + a_from.z;
}

static inline void CopyMatrix(RwMatrixTag* a_destination, const RwMatrixTag* a_source) {
    a_destination->right.x = a_source->right.x;
    a_destination->right.y = a_source->right.y;
    a_destination->right.z = a_source->right.z;
    a_destination->flags = a_source->flags;
    a_destination->up.x = a_source->up.x;
    a_destination->up.y = a_source->up.y;
    a_destination->up.z = a_source->up.z;
    a_destination->pad1 = a_source->pad1;
    a_destination->at.x = a_source->at.x;
    a_destination->at.y = a_source->at.y;
    a_destination->at.z = a_source->at.z;
    a_destination->pad2 = a_source->pad2;
    a_destination->pos.x = a_source->pos.x;
    a_destination->pos.y = a_source->pos.y;
    a_destination->pos.z = a_source->pos.z;
    a_destination->pad3 = a_source->pad3;
}

// Turns the whole matrix, position and all, about the world's z axis
inline void RotateMatrixZ(RwMatrixTag* a_matrix, float a_angle) {
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    TurnRowAboutZ(a_matrix->right, sine, cosine);
    TurnRowAboutZ(a_matrix->up, sine, cosine);
    TurnRowAboutZ(a_matrix->at, sine, cosine);
    TurnRowAboutZ(a_matrix->pos, sine, cosine);
}

static inline void NegateVector(RwV3d& a_vector) {
    Vector3 negated(-a_vector.x, -a_vector.y, -a_vector.z);
    a_vector.x = negated.x;
    a_vector.y = negated.y;
    a_vector.z = negated.z;
}

// 0x801FFCA4
// Puts the camera where the track has it, with the offsets and the target applied
void TrackCameraMode::Update(float a_dt) {
    CameraMode::Update(a_dt);
    if (m_track != 0) {
        Camera* camera = GetCamera();
        bool tracking = m_targetMode != TRACK_TARGET_IGNORE && camera->LookUpTracked();
        GameObject* target = 0;
        if (tracking) {
            target = GetTrackedTarget(camera, 0);
            if (target == 0) {
                tracking = false;
            }
        }
        if (m_isPlaying && !m_hasJumped) {
            m_trackTime += a_dt * m_playSpeed;
        }
        if (m_isPlaying || tracking || m_blend < 1.0f || m_hasJumped) {
            Vector3 pos;
            RtQuat rotation;
            float fov;
            if (m_track->GetAt(m_trackTime, &pos, &rotation, &fov, m_looping)) {
                Matrix matrix = camera->m_frame->modelling;
                Vector3 oldPos = matrix.pos;
                if (m_targetMode == TRACK_TARGET_LOOK_AT && tracking) {
                    Vector3 at;
                    at.x = at.y = at.z = 0.0f;
                    camera->GetTrackedCentre(&at, 0.0f);
                    Vector3 up(0.0f, 1.0f, 0.0f);
                    TransformLookAt(reinterpret_cast<Transform*>(&matrix), &pos, &at, &up);
                } else {
                    MatrixFromQuat(&matrix, &rotation);
                    NegateVector(matrix.at);
                    NegateVector(matrix.right);
                    matrix.pos.x = pos.x;
                    matrix.pos.y = pos.y;
                    matrix.pos.z = pos.z;
                }

                // The offset, turned about each axis in turn
                RenderMatrix offset;
                SetRotationX(offset, 0.017453292f * m_rotOffset.x);
                RotateAboutY(&offset.m_matrix, 0.017453292f * m_rotOffset.y);
                RotateMatrixZ(&offset.m_matrix, 0.017453292f * m_rotOffset.z);
                SetPosition(offset, m_posOffset);
                MatrixAppend(&matrix, &offset.m_matrix);
                if (m_targetMode == TRACK_TARGET_ATTACH && tracking) {
                    CopyMatrix(&offset.m_matrix, RwFrameGetLTM(target->m_frame));
                    MatrixAppend(&matrix, &offset.m_matrix);
                }

                m_position.x = matrix.pos.x;
                m_position.y = matrix.pos.y;
                m_position.z = matrix.pos.z;
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(camera->m_frame, &matrix, 0);
                fov = 0.017453292f * fov;
                m_fov = 0.75f * fov * g_renderSystem->GetDisplayAspect();
                camera->SetFov(m_fov);
                m_target.x = matrix.at.x;
                m_target.y = matrix.at.y;
                m_target.z = matrix.at.z;
                m_target *= 3.0f;
                m_target += m_position;

                if (m_blend < 1.0f) {
                    m_blend += m_blendRate * a_dt;
                    if (m_blend > 1.0f) {
                        m_blend = 1.0f;
                    }
                    float fraction = -0.5f * cosf(3.1415927f * m_blend) + 0.5f;
                    BlendFromStart(m_position, m_blendFromPosition, fraction);
                    BlendFromStart(m_target, m_blendFromTarget, fraction);
                    camera->SetFov((m_fov - m_blendFromFov) * fraction + m_blendFromFov);
                    Vector3 up(0.0f, 1.0f, 0.0f);
                    TransformLookAt(reinterpret_cast<Transform*>(&matrix), &m_position, &m_target, &up);
                    matrix.flags &= ~MATRIX_IDENTITY;
                    RwFrameTransform(camera->m_frame, &matrix, 0);
                }

                if (m_hasJumped && target != 0) {
                    if (g_world != 0 && target->m_zoneCount != 0) {
                        g_world->MoveObject(camera, target->m_zones[0], &matrix);
                    }
                } else if (camera->m_zoneCount != 0) {
                    Zone* room = camera->m_zones[0];
                    Zone* now =
                        camera->m_world->m_collisionWorld->FindZoneAfterMove(room, oldPos, m_position);
                    if (now != 0 && now != room) {
                        camera->SetZones(&now, 1);
                    }
                }
            }
        }
        if (m_isPlaying && m_trackTime > m_track->m_length && !m_looping) {
            m_isPlaying = false;
            SignalFinished();
        }
        if (m_hasJumped) {
            m_hasJumped = false;
        }
    } else if (m_isPlaying) {
        m_isPlaying = false;
        SignalFinished();
    }
}

// 0x80200570
void TrackCameraMode::Reset() {
    m_trackTime = 0.0f;
    m_hasJumped = true;
    Update(0.0f);
}

// 0x802005AC
void TrackCameraMode::SignalFinished() {
    Send("CamTrack_Finished");
}

// 0x802005DC
// Script: TrackCam_Stop()
int gmfTrackCam_Stop(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    trackCamera->m_isPlaying = false;
    return GM_OK;
}

// 0x8020062C
// Script: TrackCam_Play()
int gmfTrackCam_Play(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    trackCamera->m_isPlaying = true;
    if (!trackCamera->m_looping) {
        a_thread->PushUser(trackCamera->GetUserObject());
    }
    return GM_OK;
}

// 0x802006E4
// Script: TrackCam_Reset()
int gmfTrackCam_Reset(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    trackCamera->Reset();
    return GM_OK;
}

// 0x8020074C
// Script: TrackCam_SetLooping(looping)
int gmfTrackCam_SetLooping(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(looping, 0);
    trackCamera->m_looping = looping == 1;
    return GM_OK;
}

// 0x802007D8
// Script: TrackCam_SetTargetMode(mode)
int gmfTrackCam_SetTargetMode(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(mode, 0);
    if (mode >= TRACK_TARGET_IGNORE && mode < TRACK_TARGET_COUNT) {
        trackCamera->m_targetMode = ClampTargetMode(mode);
    }
    return GM_OK;
}

// 0x8020088C
// Script: TrackCam_SetPosOffset(v)
int gmfTrackCam_SetPosOffset(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, offset, 0);
    trackCamera->m_posOffset = *offset;
    return GM_OK;
}

// 0x80200928
// Script: TrackCam_SetRotOffset(v)
int gmfTrackCam_SetRotOffset(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, offset, 0);
    trackCamera->m_rotOffset = *offset;
    return GM_OK;
}

// 0x802009C4
// Script: TrackCam_SetCameraTrack(name)
int gmfTrackCam_SetCameraTrack(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    trackCamera->ReleaseTrack();
    if (trackCamera->LoadTrack(name)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(-1);
    }
    return GM_OK;
}

// 0x80200B90
// Script: TrackCam_SetPlaySpeed(speed)
int gmfTrackCam_SetPlaySpeed(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    trackCamera->m_playSpeed = speed;
    return GM_OK;
}

// 0x80200C48
// Script: TrackCam_SetPlayPos(pos), from 0 at the start to 1 at the end
int gmfTrackCam_SetPlayPos(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(pos, 0);
    float fraction = Clamp(pos, g_minPlayPos, g_maxPlayPos);
#if FIX_BUGS
    // without a track there's no position to set
    if (trackCamera->m_track == 0) {
        return GM_OK;
    }
#endif
    //! @bug: with no track loaded m_track is NULL and this crashes; nothing in the scripts calls it.
    trackCamera->m_trackTime = Lerp(0.0f, trackCamera->m_track->m_length, fraction);
    trackCamera->m_hasJumped = true;
    return GM_OK;
}

// 0x80200D40
// Gives the script 1 if the camera has no viewport, -1 if it has one
int gmfTrackCam_IsNotOnViewPort(gmThread* a_thread)
{
    if (a_thread->GetNumParams() < 0) {
        return GM_EXCEPTION;
    }
    TrackCameraMode* trackCamera = GetTrackCamera(a_thread);
    if (trackCamera == 0) {
        return GM_EXCEPTION;
    }
    if (trackCamera->GetCamera() != 0) {
        if (trackCamera->GetCamera()->m_viewport == 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(-1);
        }
    } else {
        a_thread->PushInt(-1);
    }
    return GM_OK;
}

// 0x80200E4C
// The track mode of the camera the script function was called on (NULL if it isn't one)
static inline TrackCameraMode* GetTrackCamera(gmThread* a_thread)
{
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    // Object type 3 is a camera, and its mode 8 this one
    if (object->GetType() != GOT_CAMERA) {
        return 0;
    }
    if (static_cast<Camera*>(object)->m_modeType != 8) {
        return 0;
    }
    return static_cast<TrackCameraMode*>(object->m_think);
}

// 0x80200ED8
void BindTrackCamLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_trackCamLib, ARRAY_SIZE(s_trackCamLib));
}

// 0x80200F08
TrackCameraMode::~TrackCameraMode()
{
    m_track = 0;
}

gmFunctionEntry s_trackCamLib[] = {
    {"TrackCam_Stop", gmfTrackCam_Stop},
    {"TrackCam_Play", gmfTrackCam_Play},
    {"TrackCam_Reset", gmfTrackCam_Reset},
    {"TrackCam_SetLooping", gmfTrackCam_SetLooping},
    {"TrackCam_SetTargetMode", gmfTrackCam_SetTargetMode},
    {"TrackCam_SetPosOffset", gmfTrackCam_SetPosOffset},
    {"TrackCam_SetRotOffset", gmfTrackCam_SetRotOffset},
    {"TrackCam_SetCameraTrack", gmfTrackCam_SetCameraTrack},
    {"TrackCam_SetPlaySpeed", gmfTrackCam_SetPlaySpeed},
    {"TrackCam_SetPlayPos", gmfTrackCam_SetPlayPos},
    {"TrackCam_IsNotOnViewPort", gmfTrackCam_IsNotOnViewPort},
};
