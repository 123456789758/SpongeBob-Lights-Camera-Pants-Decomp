// Breakin' Out: the inmates' think part (the scripts' "jail fish"). An inmate climbs down a sheet
// rope, waits to be collected, jumps into a player's trolley and is bounced over the wall off a
// springpad. A spooked one is thrown out, runs back and climbs up again. Its moves are a queue of
// timed steps.
// The file name and the names are made up.

#include "game/minigames/jail/breakinout/IThink_BO_Jailfish.h"
#include "game/minigames/jail/breakinout/IThink_BO_Watchlight.h"
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/system/CallScriptFunction.h"
#include "game/system/SBZone.h"
#include "game/util/Rotation.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "game/minigames/jail/breakinout/IThink_BO_Player.h"
#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "engine/camera/CameraModeUtil.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/animation/AnimBlender.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/world/World.h"
#include "engine/math/Origin.h"
#include "game/minigames/jail/breakinout/BO_InmateScriptCalls.h"
#include "game/minigames/jail/breakinout/BO_VectorUtil.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include "engine/macros.h"
#include "engine/math/VectorSet.h"
#include "engine/math/FlatDistance.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
int stricmp(const char* a, const char* b);
unsigned long strlen(const char* s);
}

Vector3 BO_GetStepGoal(const BO_StepNode* a_node, GameObject* a_object, bool a_isRelative);
Matrix BO_GetFrameMatrix(GameObject* a_object, bool a_isWorld);

inline Vector3::Vector3() {}

// Lower limits of heights and times, and the upper limit of a step's progress
static float s_minContactHeight = 0.01f;
static float s_minSettleHeight = 0.01f;
static float s_minSlotHeight = 0.01f;
static float s_minSpookHeight = 0.01f;
static float s_minRopeHeight = 0.01f;
static float s_minClimbTime = 0.1f;
static float s_minPlaceHeight = 0.05f;
#pragma explicit_zero_data on
static float s_minStepTime = 0.0f;
#pragma explicit_zero_data reset
static float s_maxLerpFraction = 1.0f;

// Scales to length 1 (zero if it has none) and returns the old length
// Its own, not Vector3Normalize.h's, which changes the code here
static inline float Normalize(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector = a_vector * (1.0f / length);
    }
    return length;
}

// The same without the length
static inline void MakeUnit(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
}

static inline Vector3 TransformPoint(const RwMatrixTag& a_matrix, const Vector3& a_point) {
    Vector3 out;
    SetTransformed(out, a_matrix, a_point);
    return out;
}

inline void IThink_BO_Jailfish::SetFrameMatrix(RwMatrixTag* a_matrix) {
    RwMatrixOptimize(a_matrix, 0);
    GameObject* object = GetGameObject();
    a_matrix->flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, a_matrix, 0);
}

// NULL if it has been freed
static inline BOPlayer* LookupPlayer(GameObjectHandle a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        return static_cast<BOPlayer*>(object);
    }
    return 0;
}

static inline void SetPhase(AnimControllerEntry* a_entry, float a_phase) {
    AnimInstance* instance = a_entry->m_blend;
    if (instance != 0) {
        instance->m_time = a_phase * instance->m_anim->m_duration;
        instance->m_lastTime = instance->m_time;
    }
}

// 0x8022A220
IThink_BO_Jailfish::IThink_BO_Jailfish()
    : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_animController.SetBlendTimes(0.25f, 0.25f);
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = SetUpAnimations;
    m_animController.m_eventCallback = BO_OnInmateAnimEvent;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
    m_stateTime = 0.0f;
    m_climbPhase = 0.0f;
    m_isPushingClear = false;
    m_fellFromSheet = false;
    m_group = 0;
    m_blockMask = 0;
    SetIdentity(&m_trolleyFrame.m_matrix);
    unk110 = false;
    unk111 = false;
    unkC4 = 3.4028235e38f;
    unkC8 = 0.0f;
    m_isInCollision = true;
    m_slotPosition.x = 0.0f;
    m_slotPosition.y = 0.0f;
    m_slotPosition.z = 0.0f;
    m_push.x = 0.0f;
    m_push.y = 0.0f;
    m_push.z = 0.0f;
    m_isJumpingOff = false;
    m_isLanding = false;
    m_isAnimStarted = false;
}

// 0x8022A478
IThink_BO_Jailfish::~IThink_BO_Jailfish() {
    BOManager* manager = GetManager();
    if (manager != 0) {
        GameObjectHandle handle = GetGameObject()->m_handle;
        manager->RegisterInmate(handle, false);
    }
}

// 0x8022A58C
IThink_BO_Jailfish* CreateIThink_BO_Jailfish(GameObject* a_owner, IThink_BO_JailfishData* a_data) {
    IThink_BO_Jailfish* inmate = (IThink_BO_Jailfish*)MemAlloc(sizeof(IThink_BO_Jailfish), 0);
    new (inmate) IThink_BO_Jailfish;
    inmate->SetOwner(a_owner);
    inmate->m_params = a_data->m_params;
    BindBOInmateLib(g_scriptMachine);
    return inmate;
}

// 0x8022A66C
void IThink_BO_Jailfish::SetUpAnimations(void* a_part) {
    IThink_BO_Jailfish* inmate = static_cast<IThink_BO_Jailfish*>(a_part);
    inmate->m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    inmate->m_anims[ANIM_IDLE].m_name = "Idle";
    inmate->m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    inmate->m_anims[ANIM_RUN].m_name = "Run";
    inmate->m_anims[ANIM_CLIMB_DOWN_SHEET].m_flags = ANIM_BLEND_OUT_AFTER;
    inmate->m_anims[ANIM_CLIMB_DOWN_SHEET].m_blendOutTime = 0.05f;
    inmate->m_anims[ANIM_CLIMB_DOWN_SHEET].m_name = "ClimbDownSheet";
    inmate->m_anims[ANIM_SHEET_IDLE].m_flags = ANIM_CYCLE;
    inmate->m_anims[ANIM_SHEET_IDLE].m_name = "SheetIdle";
    inmate->m_anims[ANIM_SHEET_IDLE].m_blendInTime = 0.1f;
    inmate->m_anims[ANIM_SHEET_IDLE].m_fadeOutTime = 0.1f;
    inmate->m_anims[ANIM_SHEET_JUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    inmate->m_anims[ANIM_SHEET_JUMP].m_blendOutTime = 0.15f;
    inmate->m_anims[ANIM_SHEET_JUMP].m_name = "SheetJump";
    inmate->m_anims[ANIM_SHEET_FALL_GROUND].m_flags = ANIM_BLEND_OUT_AFTER;
    inmate->m_anims[ANIM_SHEET_FALL_GROUND].m_blendOutTime = 0.15f;
    inmate->m_anims[ANIM_SHEET_FALL_GROUND].m_name = "SheetFallGround";
    inmate->m_anims[ANIM_FREE_FALL].m_flags = ANIM_CYCLE;
    inmate->m_anims[ANIM_FREE_FALL].m_name = "FreeFall";
    inmate->m_anims[ANIM_CLIMB_UP_SHEET].m_flags = ANIM_CYCLE;
    inmate->m_anims[ANIM_CLIMB_UP_SHEET].m_name = "ClimbUpSheet";
    inmate->m_anims[ANIM_TROLLEY_JUMP].m_flags = ANIM_CYCLE;
    inmate->m_anims[ANIM_TROLLEY_JUMP].m_name = "TrolleyJump";
    inmate->m_anims[ANIM_SPRING_PAD_BOUNCE_FLY].m_flags = ANIM_CYCLE;
    inmate->m_anims[ANIM_SPRING_PAD_BOUNCE_FLY].m_name = "SpringPadBounceFly";
    inmate->m_anims[ANIM_LAND_ON_GROUND].m_flags = ANIM_BLEND_OUT_AFTER;
    inmate->m_anims[ANIM_LAND_ON_GROUND].m_blendOutTime = 0.15f;
    inmate->m_anims[ANIM_LAND_ON_GROUND].m_name = "LandOnGround";
}

// 0x8022A7F0
// Jumps to the three points in the player's frame: the first tells the script of the contact with
// the trolley, the last is its place in it
void IThink_BO_Jailfish::JumpIntoTrolley(GameObjectHandle a_player, Vector3 a_contact, Vector3 a_settle,
                                         Vector3 a_slot) {
    if (m_state != STATE_READY) {
        CallScriptFunction(GetGameObject(), "OnCollectedWhileClimbingDown");
    }
    ResetMoves();
    a_contact.y = a_contact.y > s_minContactHeight ? a_contact.y : s_minContactHeight;
    a_settle.y = a_settle.y > s_minSettleHeight ? a_settle.y : s_minSettleHeight;
    a_slot.y = a_slot.y > s_minSlotHeight ? a_slot.y : s_minSlotHeight;
    m_moves.m_list.Push(BO_Step(m_params.m_jumpInTime, a_player, a_contact, BO_Step::RELATIVE | BO_Step::LERP,
                                "OnWheelieContact"));
    m_moves.m_list.Push(BO_Step(0.1f, a_player, a_settle, BO_Step::PARENT | BO_Step::FALL));
    m_moves.m_list.Push(BO_Step(m_params.m_settleTime, a_player, a_slot,
                                BO_Step::PARENT | BO_Step::FIXED_VELOCITY | BO_Step::FACE_NEXT));
    m_slotPosition = a_slot;
    SetState(STATE_JUMP_IN, false);
}

// 0x8022AB9C
// Jumps out of the trolley, onto the springpad and over the wall
void IThink_BO_Jailfish::BounceOverWall(GameObjectHandle a_player, GameObjectHandle a_springpad,
                                        const Vector3& a_jumpPosition, float a_delay) {
    ResetMoves();
    m_moves.m_list.Push(BO_Step(m_params.m_jumpOutTime, a_player, a_jumpPosition,
                                BO_Step::PARENT | BO_Step::FACE_NEXT));
    m_moves.m_list.Push(
        BO_Step(m_params.m_toSpringpadTime + a_delay, a_springpad, m_params.m_landOffset,
                BO_Step::RELATIVE | BO_Step::LERP, g_BO_springpadBounceEvent, a_springpad));
    m_moves.m_list.Push(BO_Step(m_params.m_overWallTime, a_springpad, m_params.m_landOffset + m_params.m_flyOffset,
                                BO_Step::RELATIVE | BO_Step::WORLD_OFFSET));
    Deref<BOSpringpad>(a_springpad)->GetThink()->SetBusy(a_delay);
    SetState(STATE_BOUNCE_OVER, false);
}

static inline void PushStep(BO_StepList& a_list, float a_time, GameObject* a_target, const Vector3& a_position,
                            unsigned int a_flags) {
    a_list.Push(BO_Step(a_time, GameObjectHandle(*a_target), a_position, a_flags));
}

// 0x8022AF44
// Thrown off the player: out of the trolley (a_isInTrolley), or dropping while still on the way in
void IThink_BO_Jailfish::Spook(GameObject* a_player, bool a_isBySpotlight, bool a_isInTrolley) {
    ResetMoves();
    Vector3 trolleyOffset = static_cast<BOPlayer*>(a_player)->GetThink()->GetTrolleyOffset();
    Vector3 away(m_slotPosition.x - trolleyOffset.x, 0.0f, m_slotPosition.z - trolleyOffset.z);
    Normalize(away);
    Vector3 step = away * 0.8f;
    Vector3 position;
    SetSum(position, m_slotPosition, step);
    position.y = m_slotPosition.y - 0.1f;
    position.y = Greater(position.y, s_minSpookHeight);
    unsigned int flags = BO_Step::RELATIVE | BO_Step::START_RELATIVE;
    if (a_isInTrolley) {
        flags |= BO_Step::LERP;
        m_fellFromSheet = false;
    } else {
        flags |= BO_Step::FALL;
        m_fellFromSheet = true;
    }
    PushStep(m_moves.m_list, m_params.m_spookTime, a_player, position, flags);
    Detach();
    GetBiPed(GetGameObject())->SetGravityEnabled(true);
    PlaceBeside(a_player);
    SetState(STATE_SPOOKED, false);
    BO_CallScriptWithFlag(GetGameObject(), "OnSpooked", a_isBySpotlight);
}

// 0x8022B2C4
// Hops to the foot of the rope and climbs up it
void IThink_BO_Jailfish::ClimbUp(GameObjectHandle a_rope, Vector3 a_position) {
    ResetMoves();
    a_position.y = a_position.y > s_minRopeHeight ? a_position.y : s_minRopeHeight;
    m_moves.m_list.Push(BO_Step(0.3f, a_rope, a_position, 0));
    float time = 0.2f * fabsf(GetObject(a_rope)->m_frame->modelling.pos.y - a_position.y);
    time = s_minClimbTime > time ? s_minClimbTime : time;
    m_moves.m_list.Push(BO_Step(time, a_rope, g_origin,
                                BO_Step::RELATIVE | BO_Step::WORLD_OFFSET | BO_Step::FIXED_VELOCITY));
    m_moves.m_list.Push(BO_Step(0.3f, a_rope, Vector3(-2.0f, 0.0f, 0.0f),
                                BO_Step::RELATIVE | BO_Step::WORLD_OFFSET | BO_Step::FIXED_VELOCITY));
}

// 0x8022B64C
bool IThink_BO_Jailfish::IsNearlyDown() {
    return m_climbPhase >= 0.6f && m_state == STATE_CLIMB_DOWN;
}

// 0x8022B67C
bool IThink_BO_Jailfish::IsCollectable() {
    return m_state == STATE_READY || (m_climbPhase >= 0.6f && m_state == STATE_CLIMB_DOWN);
}

// 0x8022B6B4
void IThink_BO_Jailfish::ClearMoves() {
    m_moves.m_list.Clear();
}

static inline ICollide* GetCollision(GameObject* a_object) {
    return a_object->m_collide;
}

// 0x8022B70C
// Whether it's in the collision world with its own group again
bool IThink_BO_Jailfish::IsSolid() {
    ICollide* collide = GetCollision(GetGameObject());
    CollisionObject* body = collide->m_object;
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    return collide->m_isInWorld && m_group == body->m_group && !(mover->m_updateFlags & UPDATE_BY_OWNER);
}

// 0x8022B754
void IThink_BO_Jailfish::SetState(int a_state, bool a_force) {
    if (m_state != a_state || a_force) {
        BOManager* manager = GetManager();
        switch (a_state) {
        case STATE_RUN_BACK: {
            Vector3 position = GetGameObject()->m_frame->modelling.pos;
            m_escapePlace = manager->GetThink()->GetEscapePlace(&position);
            unkC4 = 3.4028235e38f;
            unkC8 = 0.0f;
            break;
        }
        case STATE_CLIMB_DOWN: {
            m_animController.BeginUpdate(GetGameObject()->m_animate);
            m_animController.FadeOutAll(0.01f);
            m_anims[ANIM_CLIMB_DOWN_SHEET].m_weight = 1.0f;
            m_animController.EndUpdate();
            SetPhase(&m_anims[ANIM_CLIMB_DOWN_SHEET], m_climbPhase);
            GetGameObject()->m_render->Enable(false);
            m_animController.SetPlaySpeed(0.0f);
            GetGameObject()->m_animate->m_rootFlags = ROOT_STILL | ROOT_HELD;
            GetBiPed(GetGameObject())->AddScriptFlags(MOVE_OPT_ROOT_MOVE);
            break;
        }
        case STATE_SPOOKED:
            Unparent(true);
            break;
        case STATE_CLIMB_UP: {
            GameObjectHandle rope = m_escapePlace.m_rope;
            Vector3 position = m_escapePlace.m_position;
            ClimbUp(rope, position);
            SetPhysics(false);
            CallScriptFunction(GetGameObject(), "OnStartClimb");
            break;
        }
        case STATE_JUMP_IN:
            m_isJumpingOff = true;
            m_isAnimStarted = false;
            CallScriptFunction(GetGameObject(), "OnJumpFromSheet");
            break;
        case STATE_READY:
            BO_CallScriptWithObject(GetGameObject(), "OnReadyForCollection", m_spawnPlace.m_rope.Get());
            break;
        case STATE_IN_TROLLEY:
            m_trolleyFrame = GetRenderMatrix(GetGameObject());
            break;
        }
        switch (m_state) {
        case STATE_CLIMB_DOWN:
            GetGameObject()->m_animate->m_rootFlags = 0;
            GetBiPed(GetGameObject())->ClearScriptFlags(MOVE_OPT_ROOT_MOVE);
            m_animController.SetPlaySpeed(1.0f);
            break;
        case STATE_SPOOKED:
            SetPhysics(true);
            break;
        }
        m_stateTime = 0.0f;
        m_state = a_state;
    }
}

// 0x8022BAAC
void IThink_BO_Jailfish::UpdateAnimations(float a_dt) {
    m_animController.BeginUpdate(GetGameObject()->m_animate);
    switch (m_state) {
    case STATE_JUMP_IN:
        if (m_isJumpingOff && StepAnimToEnd(&m_anims[ANIM_SHEET_JUMP], &m_isAnimStarted, 0)) {
            m_isJumpingOff = false;
        }
        if (!m_isJumpingOff) {
            if (m_moves.m_list.GetCount() <= 1) {
                m_anims[ANIM_IDLE].m_weight = 1.0f;
            } else {
                m_anims[ANIM_FREE_FALL].m_weight = 1.0f;
            }
        }
        break;
    case STATE_BOUNCE_OVER:
        if (m_moves.m_list.GetCount() != 0) {
            m_anims[ANIM_TROLLEY_JUMP].m_weight = 1.0f;
        } else {
            m_anims[ANIM_SPRING_PAD_BOUNCE_FLY].m_weight = 1.0f;
        }
        break;
    case STATE_SPOOKED: {
        int anim = ANIM_TROLLEY_JUMP;
        if (m_moves.m_list.GetCount() != 0 && (m_moves.m_list.m_first->m_step.m_flags & BO_Step::FALL)) {
            anim = ANIM_FREE_FALL;
        }
        m_anims[anim].m_weight = 1.0f;
        break;
    }
    case STATE_CLIMB_UP:
        if (m_moves.m_list.GetCount() <= 2) {
            m_anims[ANIM_CLIMB_UP_SHEET].m_weight = 1.0f;
        } else {
            m_anims[ANIM_TROLLEY_JUMP].m_weight = 1.0f;
        }
        break;
    case STATE_CLIMB_DOWN:
        UpdateClimbAnim(a_dt);
        break;
    case STATE_READY:
        if (m_anims[ANIM_CLIMB_DOWN_SHEET].m_blend != 0) {
            m_animController.FadeOutAll(0.01f);
        }
        m_anims[ANIM_SHEET_IDLE].m_weight = 1.0f;
        break;
    case STATE_IN_TROLLEY:
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        break;
    default:
        UpdateGroundAnim(a_dt);
        break;
    }
    m_animController.EndUpdate();
}

static inline bool IsShown(const IRender* a_model) {
    return a_model->m_enabled;
}

// 0x8022BCAC
// Climbs down the sheet rope; at 0.6 it can be collected
void IThink_BO_Jailfish::UpdateClimbAnim(float a_dt) {
    m_anims[ANIM_CLIMB_DOWN_SHEET].m_weight = 1.0f;
    float phase = m_climbPhase;
    if (m_anims[ANIM_CLIMB_DOWN_SHEET].m_blend != 0 && phase < 0.98f) {
        IRender* model = GetGameObject()->m_render;
        if (!IsShown(model)) {
            model->Enable(true);
        }
        m_climbPhase = StepAnim(&m_anims[ANIM_CLIMB_DOWN_SHEET], a_dt, 0.98f);
    }
    if (phase < 0.6f && m_climbPhase >= 0.6f) {
        BO_ComputerPlayer::TellAllInmateReady();
    }
}

// 0x8022BD64
// Falls, lands, then idles or runs
void IThink_BO_Jailfish::UpdateGroundAnim(float a_dt) {
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    if (!mover->IsOnFloor()) {
        m_anims[ANIM_FREE_FALL].m_weight = 1.0f;
        return;
    }
    if (m_isLanding) {
        int landing = m_fellFromSheet ? ANIM_SHEET_FALL_GROUND : ANIM_LAND_ON_GROUND;
        if (!StepAnimToEnd(&m_anims[landing], &m_isAnimStarted, 0)) {
            return;
        }
        m_isLanding = false;
    }
    IAnimate* animate = GetGameObject()->m_animate;
    float speed = sqrtf(m_push.LengthSquared());
    speed += Length(*mover->GetActualVelocity());
    if (mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[ANIM_IDLE].m_weight = 1.0f;
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_RUN])) {
        if (speed > 0.001f) {
            m_anims[ANIM_RUN].m_weight = 1.0f;
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            animate->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        animate->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

// 0x8022C0EC
BOManager* IThink_BO_Jailfish::GetManager() {
    if (m_manager.m_value == 0) {
        GameObject* object = g_world->FindObject(m_params.m_managerName);
        if (object != 0) {
            m_manager = object->m_handle;
        } else {
            return 0;
        }
    }
    GameObjectHandle handle = m_manager;
    GameObject* object = GetObject(handle);
    if (object != 0) {
        return static_cast<BOManager*>(object);
    }
    return 0;
}

// 0x8022C190
void IThink_BO_Jailfish::Release() {
    this->~IThink_BO_Jailfish();
    MemFree(this);
}

// 0x8022C1D4
void IThink_BO_Jailfish::Update(float a_dt) {
    if (m_animController.IsSetLoaded()) {
        m_push = Vector3(0.0f, 0.0f, 0.0f);
        m_stateTime += a_dt;
        if (m_isPushingClear) {
            Vector3 obstacle(0.0f, 0.0f, 0.0f);
            if (TryRestoreCollision(GetGameObject(), &obstacle)) {
                m_isPushingClear = false;
            } else {
                PushClear(a_dt, &obstacle);
            }
        }
        switch (m_state) {
        case STATE_CLIMB_UP:
        case STATE_JUMP_IN:
        case STATE_BOUNCE_OVER:
        case STATE_SPOOKED:
            UpdateMoves(a_dt);
            break;
        case STATE_RUN_BACK:
            UpdateRunBack(a_dt);
            break;
        case STATE_CLIMB_DOWN:
            if (m_anims[ANIM_CLIMB_DOWN_SHEET].m_blend != 0 && m_climbPhase >= 0.98f) {
                SetState(STATE_READY, false);
            }
            break;
        }
        FollowTrolley();
        UpdateAnimations(a_dt);
        if (m_state == STATE_GONE) {
            World* world = g_world;
            GameObjectHandle handle(GetGameObject());
            if (world->m_destroyQueue.Find(handle) == -1) {
                world->m_destroyQueue.Add(handle);
            }
        }
    }
}

// 0x8022C3C8
bool IThink_BO_Jailfish::Activate() {
    if (GetGameObject() != 0 && GetGameObject()->m_animate != 0) {
        GetGameObject()->m_animate->m_controller = &m_animController;
    }
    SetState(STATE_CLIMB_DOWN, true);
    SetPhysics(false);
    BOManager* manager = GetManager();
    if (manager != 0) {
        manager->RegisterInmate(GameObjectHandle(GetGameObject()->m_handle), true);
    }
    CollisionObject* body = GetGameObject()->m_collide->m_object;
    body->m_group = GROUP_LEVEL_ONLY;
    body->m_blockMask = 0;
    body->m_touchMask = 0;
    m_group = body->m_group;
    m_blockMask = body->m_blockMask;
    return true;
}

// 0x8022C4FC
// Gravity and collision
void IThink_BO_Jailfish::SetPhysics(bool a_isOn) {
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    if (a_isOn) {
        mover->SetGravityEnabled(true);
        if (!TryRestoreCollision(GetGameObject(), 0)) {
            m_isPushingClear = true;
        }
    } else {
        m_isInCollision = false;
        m_isPushingClear = false;
        mover->SetGravityEnabled(false);
        GetGameObject()->m_collide->Enable(false);
    }
}

// 0x8022C5A8
// Pushes away from what stops its collision coming back
void IThink_BO_Jailfish::PushClear(float a_dt, Vector3* a_obstacle) {
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    Vector3 position = GetFramePosition(GetGameObject());
    Vector3 away(position.x - a_obstacle->x, 0.0f, position.z - a_obstacle->z);
    if (IsZero(away)) {
        away = Vector3(1.0f, 0.0f, 0.0f);
    } else {
        MakeUnit(away);
    }
    m_push = away * 2.5f;
    mover->MoveBy(m_push * a_dt);
}

// 0x8022C7D4
// Puts its collision back if nothing is in the way; otherwise gives where the obstacle is
bool IThink_BO_Jailfish::TryRestoreCollision(GameObject* a_object, Vector3* a_obstacle) {
    ZoneCollisionWorld* world = a_object->m_world->m_collisionWorld;
    CollisionObject* body = a_object->m_collide->m_object;
    CollisionObject* hit = 0;
    if (!world->FindTouchingBox(&body->m_center, &body->m_extent, m_group, 0, &hit)) {
        body->m_group = m_group;
        body->m_blockMask = m_blockMask;
        m_isInCollision = true;
        return true;
    }
    m_isInCollision = false;
    if (a_obstacle != 0) {
        *a_obstacle = hit->m_center;
    }
    return false;
}

// 0x8022C898
// Off its parent, with gravity on
void IThink_BO_Jailfish::Unparent(bool a_isRestoring) {
    Detach();
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    if (a_isRestoring) {
        CollisionObject* body = GetGameObject()->m_collide->m_object;
        body->m_group = GROUP_LEVEL_ONLY;
        body->m_blockMask = 0;
        if (!IsBoxClear(GetGameObject(), 0)) {
            GetGameObject()->m_collide->Enable(true);
        }
    }
    mover->SetGravityEnabled(true);
}

// 0x8022C968
// Moves to where it can stand, not through a wall, before being thrown out
void IThink_BO_Jailfish::PlaceBeside(GameObject* a_player) {
    Detach();
    CollisionObject* body = GetGameObject()->m_collide->m_object;
    Vector3 start = GetFramePosition(GetGameObject());
    start.y = start.y > s_minPlaceHeight ? start.y : s_minPlaceHeight;
    Vector3 position = start;
    Vector3 from = static_cast<BOPlayer*>(a_player)->GetThink()->GetTrolleyPosition();
    from.y = start.y;
    Vector3 to = position;
    Vector3 offset(0.0f, -body->m_extent.y, 0.0f);
    from -= offset;
    to -= offset;
    World* const world = g_world;
    CollisionHit hit;
    bool isBlocked = world->m_collisionWorld->TouchesBox(&from, &body->m_extent, GROUP_LEVEL_ONLY, 0);
    bool isCrossed = false;
    if (!isBlocked) {
        Vector3 playerPosition = a_player->m_frame->modelling.pos;
        playerPosition.y = from.y;
        isCrossed = world->m_collisionWorld->CastBox(&playerPosition, &from, &body->m_extent, &hit,
                                                     GROUP_LEVEL_ONLY, 0);
    }
    if (isBlocked || isCrossed) {
        Vector3 middle = GetManager()->GetThink()->GetMiddle();
        from.x = middle.x;
        from.z = middle.z;
    }
    if (world->m_collisionWorld->CastBox(&from, &to, &body->m_extent, &hit, GROUP_LEVEL_ONLY, 0)) {
        Vector3 way = to - from;
        position = from + way * (0.95f * hit.m_fraction);
        position += offset;
    }
    if (IsDifferentVector(position, start)) {
        Matrix frame = GetGameObject()->m_frame->modelling;
        frame.pos.x = position.x;
        frame.pos.y = position.y;
        frame.pos.z = position.z;
        world->MoveObject(GetGameObject(), GetGameObject()->m_zones[0], &frame);
    }
}

static inline bool TurnTowards(Matrix* a_matrix, Vector3 a_direction, float a_angle) {
    return TurnTowardsAboutY(a_matrix, &a_direction, a_angle);
}

// 0x8022CD58
// Runs the first step of the queue; with none left, goes to the next state
void IThink_BO_Jailfish::UpdateMoves(float a_dt) {
    if (m_state == STATE_JUMP_IN && m_isJumpingOff) {
        float phase = m_anims[ANIM_SHEET_JUMP].m_blend != 0 ? m_anims[ANIM_SHEET_JUMP].m_blend->GetPhase() : 0.0f;
        if (phase < 0.4f) {
            return;
        }
    }
    BO_StepNode* node = m_moves.m_list.m_first;
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    if (node != 0) {
        GameObject* object = LookUpHandle(node->m_step.m_object);
        if (m_moves.m_isNewStep) {
            StartStep(node, object);
            m_moves.m_isNewStep = false;
        }
        if (m_moves.m_turnSpeed > 0.0f) {
            Matrix frame = GetGameObject()->m_frame->modelling;
            if (TurnTowards(&frame, m_moves.m_facing, m_moves.m_turnSpeed * a_dt)) {
                m_moves.m_turnSpeed = 0.0f;
            }
            SetFrameMatrix(&frame);
        }
        Vector3 position = GetGameObject()->m_frame->modelling.pos;
        if (!(node->m_step.m_flags & BO_Step::FIXED_VELOCITY)) {
            m_moves.m_velocity += GetGravity() * a_dt;
        }
        float elapsed = m_moves.m_elapsed;
        bool isDone = false;
        m_moves.m_elapsed += a_dt;
        if (m_moves.m_elapsed >= node->m_step.m_time && (node->m_step.m_flags & BO_Step::FIXED_VELOCITY)) {
            isDone = true;
            a_dt = Greater(s_minStepTime, node->m_step.m_time - elapsed);
        }
        Vector3 move(0.0f, 0.0f, 0.0f);
        if (node->m_step.m_flags & BO_Step::LERP) {
            Vector3 start = m_moves.m_start;
            if (node->m_step.m_flags & BO_Step::START_RELATIVE) {
                Matrix frame = BO_GetFrameMatrix(object, false);
                start = TransformPoint(frame, start);
            }
            m_moves.m_goal = BO_GetStepGoal(node, object, false);
            float fraction = Lesser(m_moves.m_elapsed / node->m_step.m_time, s_maxLerpFraction);
            Vector3 way = m_moves.m_goal - start;
            Vector3 at = start + way * fraction;
            move = at - position;
            move.y = m_moves.m_velocity.y * a_dt;
        } else {
            move = m_moves.m_velocity * a_dt;
        }
        Vector3 toGoal = m_moves.m_goal - position;
        Vector3 next = position + move;
        const Vector3& gap = m_moves.m_goal - next;
        if (Dot(gap, move) < 0.0f) {
            float moveLength = sqrtf(Dot(move, move));
            float goalLength = sqrtf(Dot(toGoal, toGoal));
            if (moveLength > goalLength && next.y < m_moves.m_goal.y) {
                isDone = true;
                MakeUnit(move);
                move *= sqrtf(Dot(toGoal, toGoal));
            }
        }
        // Not used: all that's left of it in the game is a compare with 0
        float distance = Length(toGoal);
        float distanceSq = Dot(toGoal, toGoal);
        if ((node->m_step.m_flags & BO_Step::FALL) && toGoal.y > 0.0f) {
            isDone = true;
        }
        bool isFalling = false;
        if (move.y < 0.0f || mover->GetPendingMove()->y < 0.0f) {
            isFalling = true;
        }
        if ((isFalling && toGoal.y > 0.0f) || sqrtf(distanceSq) < 0.05f || isDone) {
            if (m_moves.m_turnSpeed > 0.0f) {
                LookAlong(GetGameObject(), m_moves.m_facing, Vector3(0.0f, 1.0f, 0.0f));
            }
            if (node->m_step.m_event != 0 && strlen(node->m_step.m_event) != 0) {
                GameObject* const target = GetObject(node->m_step.m_eventTarget);
                if (target != 0) {
                    if (target->GetType() == GOT_BO_SPRINGPAD &&
                        stricmp(node->m_step.m_event, g_BO_springpadBounceEvent) == 0) {
                        static_cast<BOSpringpad*>(target)->GetThink()->PlayBounce();
                    }
                    BO_CallScriptWithObject(GetGameObject(), node->m_step.m_event, target);
                } else {
                    CallScriptFunction(GetGameObject(), node->m_step.m_event);
                }
            }
            m_moves.m_list.PopFront();
            m_moves.m_isNewStep = true;
        }
        if (m_state == STATE_SPOOKED) {
            MoveWithPlayer(object);
        }
        if (GetGameObject()->m_collide->m_isInWorld) {
            Matrix frame = GetGameObject()->GetMatrix();
            frame.pos.x += move.x;
            frame.pos.y += move.y;
            frame.pos.z += move.z;
            frame.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(GetGameObject()->m_frame, &frame, 0);
        } else {
            mover->MoveBy(move);
        }
    }
    if (m_moves.m_list.m_first == 0) {
        switch (m_state) {
        case STATE_BOUNCE_OVER:
            CallOnJailFishRescued();
            SetState(STATE_GONE, false);
            break;
        case STATE_SPOOKED:
            m_isLanding = true;
            m_isAnimStarted = false;
            SetState(STATE_RUN_BACK, false);
            break;
        case STATE_CLIMB_UP:
            SetState(STATE_GONE, false);
            break;
        default:
            SetState(STATE_IN_TROLLEY, false);
            break;
        }
    }
}

// 0x8022DB38
// Runs back to where it escapes, then climbs up
void IThink_BO_Jailfish::UpdateRunBack(float a_dt) {
    if (m_isLanding) {
        return;
    }
    GetManager();
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    Vector3 position = GetGameObject()->m_frame->modelling.pos;
    Vector3 goal = m_escapePlace.m_position;
    goal.x += 0.2f;
    float distance = FlatDistance(goal, position);
    if (mover->GetFlags() == 0 || mover->GetFlags() == MOVE_STATE_TURN_TO_TARGET) {
        if ((!unk111 && IsSameVector(*mover->GetTarget(), goal)) || distance < 1.0f) {
            SetState(STATE_CLIMB_UP, false);
        } else {
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->SetTarget(&goal);
        }
    } else if (distance < 0.5f) {
        mover->SetFlags(0);
        mover->SetSpeed(0.0f);
        SetState(STATE_CLIMB_UP, false);
    }
    if (m_state == STATE_RUN_BACK && mover->GetFlags() != 0) {
        mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
    }
}

// 0x8022DE44
// In a trolley, it turns with the trolley's bone
void IThink_BO_Jailfish::FollowTrolley() {
    if (m_state == STATE_IN_TROLLEY) {
        BOPlayer* player = LookupPlayer(m_player);
        if (player != 0) {
            Matrix boneFrame = player->GetThink()->GetTrolleyBoneMatrix(true);
            boneFrame.pos.x = g_origin.x;
            boneFrame.pos.y = g_origin.y;
            boneFrame.pos.z = g_origin.z;
            Matrix frame = m_trolleyFrame.m_matrix;
            MatrixAppend(&frame, &boneFrame);
            SetFrameMatrix(&frame);
        }
    }
}

// 0x8022E044
void IThink_BO_Jailfish::CallOnJailFishRescued() {
    GameObject* player = GetObject(m_player);
    if (player != 0 && player->GetType() == GOT_BO_PLAYER) {
        BO_CallScriptWithObject(player, "OnJailFishRescued", GetGameObject());
    }
}

// 0x8022E0E0
// Carried along with the player's movement of the last frame
void IThink_BO_Jailfish::MoveWithPlayer(GameObject* a_player) {
    IThink_BO_Player* player = static_cast<BOPlayer*>(a_player)->GetThink();
    Matrix frame = GetGameObject()->m_frame->modelling;
    Vector3 previous = frame.pos;
    MatrixAppend(&frame, &player->m_frameMovement.m_matrix);
    Vector3 position = frame.pos;
    IMoveBiPed* mover = GetBiPed(GetGameObject());
    mover->MoveBy(position - previous);
    Vector3 up = frame.up;
    MakeUnit(up);
    Vector3 at = frame.at;
    MakeUnit(at);
    LookAlong(GetGameObject(), at, up);
}

// 0x8022E4A0
Vector3 IThink_BO_Jailfish::GetGravity() {
    return *GetBiPed(GetGameObject())->GetGravityVector();
}

// 0x8022E4F8
// The velocity that reaches a_goal in a_time under gravity
Vector3 IThink_BO_Jailfish::GetLaunchVelocity(Vector3 a_goal, float a_time) {
    Vector3 position = GetGameObject()->m_frame->modelling.pos;
    Vector3 way(a_goal.x - position.x, a_goal.y - position.y, a_goal.z - position.z);
    Vector3 down = *GetBiPed(GetGameObject())->GetGravityVector();
    float gravity = Normalize(down);
    Vector3 side;
    SetCross(side, down, way);
    Normalize(side);
    Vector3 ahead;
    SetCross(ahead, side, down);
    float speed = Dot(ahead, way) / a_time;
    float height = -Dot(down, way);
    float lift = (height - a_time * (0.5f * -gravity * a_time)) / a_time;
    Vector3 up = -down;
    Vector3 velocity = up * lift + ahead * speed;
    return velocity;
}

// 0x8022E880
// Where the step goes: in a_object's frame if a_isRelative or the step says so
Vector3 BO_GetStepGoal(const BO_StepNode* a_node, GameObject* a_object, bool a_isRelative) {
    if (a_object == 0) {
        return a_node->m_step.m_position;
    }
    if (a_isRelative || (a_node->m_step.m_flags & BO_Step::RELATIVE)) {
        Matrix frame = BO_GetFrameMatrix(a_object, true);
        if (a_node->m_step.m_flags & BO_Step::WORLD_OFFSET) {
            return a_node->m_step.m_position + Vector3(frame.pos);
        }
        Vector3 goal;
        SetTransformed(goal, frame, a_node->m_step.m_position);
        return goal;
    }
    return a_node->m_step.m_position;
}

// 0x8022EA58
// The object's frame, in the world (a_isWorld) or in its parent
Matrix BO_GetFrameMatrix(GameObject* a_object, bool a_isWorld) {
    if (a_isWorld) {
        const RwMatrixTag* matrix = RwFrameGetLTM(a_object->m_frame);
        return *matrix;
    }
    return a_object->m_frame->modelling;
}

static inline unsigned int CountFrom(const BO_StepNode* a_node) {
    unsigned int count = 0;
    for (const BO_StepNode* node = a_node; node != 0; node = node->m_next) {
        count++;
    }
    return count;
}

// 0x8022EB98
void IThink_BO_Jailfish::StartStep(BO_StepNode* a_node, GameObject* a_object) {
    BO_AlignedMatrix inverse;
    SetIdentity(&inverse.m_matrix);
    if (a_object != 0) {
        inverse = reinterpret_cast<const BO_AlignedMatrix&>(a_object->GetMatrix());
        MatrixInvert(&inverse.m_matrix);
    }
    m_moves.m_elapsed = 0.0f;
    if (a_node->m_step.m_flags & BO_Step::PARENT) {
        if (GetGameObject()->GetOrCreateHierarchy()->GetParent() != a_object->GetOrCreateHierarchy()) {
            Matrix frame = *RwFrameGetLTM(GetGameObject()->m_frame);
            MatrixAppend(&frame, &inverse.m_matrix);
            SetFrameMatrix(&frame);
            a_object->GetOrCreateHierarchy()->AddChild(GetGameObject()->GetOrCreateHierarchy(), 0);
        }
        SetPhysics(false);
    } else {
        Unparent(m_state == STATE_SPOOKED);
    }
    const RwV3d& position = RwFrameGetLTM(GetGameObject()->m_frame)->pos;
    m_moves.m_start.x = position.x;
    m_moves.m_start.y = position.y;
    m_moves.m_start.z = position.z;
    if (a_node->m_step.m_flags & BO_Step::START_RELATIVE) {
        m_moves.m_start = TransformPoint(inverse.m_matrix, m_moves.m_start);
    }
    m_moves.m_goal = BO_GetStepGoal(a_node, a_object, false);
    if (a_node->m_step.m_flags & BO_Step::FIXED_VELOCITY) {
        m_moves.m_velocity = m_moves.m_goal - Vector3(GetGameObject()->m_frame->modelling.pos);
        m_moves.m_velocity *= 1.0f / a_node->m_step.m_time;
    } else if (a_node->m_step.m_flags & BO_Step::FALL) {
        m_moves.m_velocity.x = m_moves.m_velocity.z = 0.0f;
    } else {
        m_moves.m_velocity = GetLaunchVelocity(m_moves.m_goal, a_node->m_step.m_time);
    }
    if (a_node->m_step.m_flags & BO_Step::LOOK_AT_GOAL) {
        RwFrame* frame = GetGameObject()->m_frame;
        Vector3 facing(m_moves.m_goal.x - frame->modelling.pos.x, 0.0f,
                       m_moves.m_goal.z - frame->modelling.pos.z);
        MakeUnit(facing);
        LookAlong(GetGameObject(), facing, Vector3(0.0f, 1.0f, 0.0f));
    }
    if (a_node->m_step.m_flags & BO_Step::FACE_NEXT) {
        Vector3 next;
        BO_StepNode* node = m_moves.m_list.m_first;
        if (CountFrom(node) > 1) {
            if (node != 0) {
                node = node->m_next;
            }
            next = BO_GetStepGoal(node, GetObject(node->m_step.m_object), true);
        } else {
            next = BO_GetStepGoal(a_node, a_object, true);
        }
        m_moves.m_facing = next - GetFramePosition(GetGameObject());
        m_moves.m_facing.y = 0.0f;
        MakeUnit(m_moves.m_facing);
        if (a_node->m_step.m_flags & BO_Step::PARENT) {
            RotateVector(&inverse.m_matrix, &m_moves.m_facing);
        }
        RwFrame* frame = GetGameObject()->m_frame;
        m_moves.m_turnSpeed = fabsf(GetTurnAngle2D(frame->modelling.at.x, frame->modelling.at.z,
                                                   m_moves.m_facing.x, m_moves.m_facing.z));
        m_moves.m_turnSpeed /= a_node->m_step.m_time;
        m_moves.m_turnSpeed *= 1.2f;
    } else {
        m_moves.m_facing = Vector3(0.0f, 0.0f, 0.0f);
        m_moves.m_turnSpeed = 0.0f;
    }
}

// 0x8022F828
void IThink_BO_Jailfish::ResetMoves() {
    m_moves.m_isNewStep = true;
    SetZeroVector(m_moves.m_start);
    SetZeroVector(m_moves.m_goal);
    SetZeroVector(m_moves.m_velocity);
    SetZeroVector(m_moves.m_facing);
    m_moves.m_turnSpeed = m_moves.m_elapsed = 0.0f;
    m_moves.m_list.Clear();
}

// 0x8022F8C4
// Empty: the inmates have no script functions
void BindBOInmateLib(gmMachine* a_machine) {
}

// 0x8022F8C8
// Animation events are ignored
void BO_OnInmateAnimEvent(void* a_part, AnimControllerEntry* a_entry, const char* a_event) {
}
