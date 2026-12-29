// Breakin' Out: the think part of a player. It pushes a trolley about (steered by a pad or a
// computer player), winds up and dashes, snaps to the sheet ropes to collect inmates, gets them onto
// a springpad, bumps into the other players and inmates, and has its script functions and events.
// The file name and the names are made up.

#include "game/minigames/jail/breakinout/IThink_BO_Player.h"
#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "game/minigames/jail/breakinout/BOJailfish.h"
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/jail/breakinout/IThink_BO_Jailfish.h"
#include "game/minigames/jail/breakinout/IThink_BO_Watchlight.h"
#include "game/system/SBLevel.h"
#include "game/system/CallScriptFunction.h"
#include "game/system/SBZone.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/jail/breakinout/BO_PlayerScriptCalls.h"
#include "game/UnlockIds.h"
#include "engine/physics/CollisionObject.h"
#include "engine/animation/AnimClip.h"
#include "engine/system/GameLoop.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "game/rendering/Viewport.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmVector3Lib.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/FlatDistance.h"
#include "engine/math/MatrixHelpers.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <new>
#include <string.h>

inline Vector3::Vector3() {}

float g_BO_maxWindUp = 1.0f;
float g_BO_minShove = 1.0f;
float g_BO_maxShove = 4.0f;

extern gmFunctionEntry s_BO_PlayerLib[4];

// a_point, given in the space of the frame a_matrix, in the world
static inline Vector3 ToWorld(const RwMatrixTag& a_matrix, const Vector3& a_point) {
    Vector3 result;
    result.x = a_point.x * a_matrix.right.x + a_point.y * a_matrix.up.x + a_point.z * a_matrix.at.x + a_matrix.pos.x;
    result.y = a_point.x * a_matrix.right.y + a_point.y * a_matrix.up.y + a_point.z * a_matrix.at.y + a_matrix.pos.y;
    result.z = a_point.x * a_matrix.right.z + a_point.y * a_matrix.up.z + a_point.z * a_matrix.at.z + a_matrix.pos.z;
    return result;
}

static inline bool IsEitherHeld(const Gamepad* a_pad, int a_button, int a_otherButton) {
    bool isHeld = a_pad->IsHeld(a_button);
    if (!isHeld) {
        isHeld = a_pad->IsHeld(a_otherButton);
    }
    return isHeld;
}

// Sets the entry's motion speed so that the animation fits moving at a_speed
static inline void SetStride(AnimControllerEntry& a_entry, const float& a_speed) {
    float duration = a_entry.m_anim != 0 ? a_entry.m_anim->m_duration : 0.0f;
    float motionSpeed = 2.0f * a_speed / duration;
    if (a_entry.m_anim != 0) {
        a_entry.m_anim->m_motionSpeed = motionSpeed;
    }
}

// The think part of a_object (NULL if it isn't a player)
static inline IThink_BO_Player* GetPlayerThink(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_BO_PLAYER) {
        return 0;
    }
    return static_cast<IThink_BO_Player*>(a_object->m_think);
}

// The think part of the object the script function is called on (NULL if it isn't a player)
static inline IThink_BO_Player* GetScriptPlayer(gmThread* a_thread) {
    return GetPlayerThink((GameObject*)a_thread->ThisUser_NoChecks());
}

// 0x802384A8
IThink_BO_Player::IThink_BO_Player()
    : m_isNearDock(false), m_isDocked(false), m_hasContainmentPlace(false), m_isPlayingOnce(false) {
    m_trolleyBone = -1;
    m_lastPush = Vector3(0.0f, 0.0f, 0.0f);
    // Update copies m_framePush before anything may have set it
#if AVOID_UB
    m_framePush = Vector3(0.0f, 0.0f, 0.0f);
#endif
    m_areStridesSet = false;
    m_isTargeted = false;
    m_isPlayingOnce = false;
    m_isOnceStarted = false;
    m_knockBudget = 10.0f;
    m_knock = 0.0f;
    m_isLeavingContainment = false;
    m_isDashing = false;
    m_dashTime = 0.0f;
    m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    m_steering = Vector3(0.0f, 0.0f, 0.0f);
    m_trolleyOffset = Vector3(0.0f, 0.7f, 0.5f);
    SetIdentity(m_lastFrame.m_matrix);
    SetIdentity(m_frameMovement.m_matrix);
#if FIX_BUGS
    m_frameStep = Vector3(0.0f, 0.0f, 0.0f);
#endif
    m_group = 0;
    m_blockMask = 0;
    m_isRestoringCollision = false;
    m_isSolid = true;
    m_buttonCooldown = 0.0f;
    m_collideCooldown = 0.0f;
    m_runSound = 0;
    m_time = 0.0f;
    m_litSince = -100.0f;
    m_push = Vector3(0.0f, 0.0f, 0.0f);
    m_state = STATE_NORMAL;
    m_jumpDownStep = JUMP_DOWN_NONE;
    m_stateTime = 0.0f;
    m_dockingTime = 0.0f;
    m_dockExpires = false;
    unk3AC = false;
    m_autoDockTime = 0.0f;
    m_autoDockDistance = 3.4028235e38f;
    m_computer = 0;
}

// 0x80238778
IThink_BO_Player::~IThink_BO_Player() {
    if (m_computer != 0) {
        m_computer->~BO_ComputerPlayer();
        MemFree(m_computer);
        m_computer = 0;
    }
}

// 0x802388D4
IThink_BO_Player* CreateIThink_BO_Player(GameObject* a_object, ObjectData* a_data) {
    IThink_BO_Player* player = (IThink_BO_Player*)MemAlloc(sizeof(IThink_BO_Player), 0);
    new (player) IThink_BO_Player;
    IThink_BO_PlayerData* data = reinterpret_cast<IThink_BO_PlayerData*>(a_data);
    player->SetOwner(a_object);
    player->SetUp(data, true);
    memset(&player->m_computerSteering, 0, sizeof(player->m_computerSteering));
    player->m_computerSteering.m_canWalk = true;
    player->m_computerSteering.m_delay = 0.0f;
    player->m_dockDistance = data->m_dockDistance;
    player->m_dockSpeed = data->m_dockSpeed;
    player->unk57C = data->unkCC;
    player->m_windUpTime = data->m_windUpTime;
    player->m_dashSpeed = data->m_dashSpeed;
    player->m_slotHeight = data->m_slotHeight;
    player->m_slotRadius = data->m_slotRadius;
    player->m_jumpRadius = data->m_jumpRadius;
    player->m_jumpHeight = data->m_jumpHeight;
    player->m_walkSpeed = data->m_walkSpeed;
    player->m_runSpeed = data->m_runSpeed;
    player->m_catchTime = data->m_catchTime;
    player->m_slotStretch = data->m_slotStretch;
    player->m_trolleyOffsetX = data->m_trolleyOffsetX;
    player->m_trolleyOffsetY = data->m_trolleyOffsetY;
    player->m_trolleyOffsetZ = data->m_trolleyOffsetZ;
    player->m_trolleyBoneName = data->m_trolleyBoneName;
    player->m_managerName = data->m_managerName;
    player->m_runSoundMinSpeed = data->m_runSoundMinSpeed;
    player->m_runSoundMaxSpeed = data->m_runSoundMaxSpeed;
    player->m_runSoundMinVolume = data->m_runSoundMinVolume;
    player->m_runSoundMaxVolume = data->m_runSoundMaxVolume;
    player->m_runSoundMinPitch = data->m_runSoundMinPitch;
    player->m_runSoundMaxPitch = data->m_runSoundMaxPitch;
    if (a_object->m_move != 0 && a_object->m_move->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    BindBOPlayerLib(g_scriptMachine);
    return player;
}

// 0x80238A78
// Releases it
void IThink_BO_Player::Release() {
    this->~IThink_BO_Player();
    MemFree(this);
}

// 0x80238ABC
// Switches it on: finds the trolley's bone, lays out the three places in the trolley, and makes a
// computer player if no pad plays it
bool IThink_BO_Player::Activate() {
    bool isActivated = IThinkPlayer::Activate();
    SetState(m_state, true);
    CollisionObject* body = GetPlayerObject()->m_collide->m_object;
    m_group = body->m_group;
    m_blockMask = body->m_blockMask;
    m_trolleyBone = GetPlayerObject()->GetOrCreateHierarchy()->FindBoneId(m_trolleyBoneName);
    if (m_trolleyBone >= 0) {
        m_trolleyOffset = GetPlayerObject()->m_animate->GetBonePosition(m_trolleyBone, true);
        m_trolleyOffset.x += m_trolleyOffsetX;
        m_trolleyOffset.y += m_trolleyOffsetY;
        m_trolleyOffset.z += m_trolleyOffsetZ;
        m_trolleyOffset.y = 0.5f;
    }
    AddTrolleySlot(2.0943952f, 0.5235988f);
    AddTrolleySlot(0.0f, 0.0f);
    AddTrolleySlot(-2.0943952f, -0.5235988f);
    if (!IsPadControlled()) {
        m_computer = static_cast<BO_ComputerPlayer*>(MemAlloc(sizeof(BO_ComputerPlayer), 0));
        new (m_computer) BO_ComputerPlayer;
        GameObjectHandle owner = GetPlayerObject()->m_handle;
        m_computer->Init(&owner);
        m_computer->FindOpponents();
    }
    if (m_soundPrefix.Length() > 0) {
        m_runSoundName = m_soundPrefix + "run";
    }
    return isActivated;
}

// 0x80238C74
void IThink_BO_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x80238C94
// Whether the watch light can be on it: not while held or in the pen, and only one light at a time
bool IThink_BO_Player::CanBeLitBy(IThink_BO_Watchlight* a_light) {
    if (IsCaptured()) {
        return false;
    }
    if (m_state == STATE_CONTAINED) {
        return false;
    }
    if (m_lights.m_size != 0 && m_lights.Find(a_light->GetGameObject()->m_handle) == -1) {
        return false;
    }
    return true;
}

// 0x80238D5C
// Names its animations
void IThink_BO_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_PULL_SHEET_LEFT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_PULL_SHEET_LEFT].m_name = "PullSheetLeft";
    m_anims[ANIM_PULL_SHEET_LEFT].m_blendInTime = 0.15f;
    m_anims[ANIM_PULL_SHEET_LEFT].m_blendOutTime = 0.15f;
    m_anims[ANIM_PULL_SHEET_RIGHT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_PULL_SHEET_RIGHT].m_name = "PullSheetRight";
    m_anims[ANIM_PULL_SHEET_RIGHT].m_blendInTime = 0.15f;
    m_anims[ANIM_PULL_SHEET_RIGHT].m_blendOutTime = 0.15f;
    m_anims[ANIM_WINDUP_DASH_LEADIN].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_WINDUP_DASH_LEADIN].m_name = "WindupDashLeadin";
    m_anims[ANIM_WINDUP_DASH_LEADIN].m_blendInTime = 0.15f;
    m_anims[ANIM_WINDUP_DASH_LEADIN].m_blendOutTime = 0.15f;
    m_anims[ANIM_WINDUP_DASH_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WINDUP_DASH_IDLE].m_name = "WindupDashIdle";
    m_anims[ANIM_WINDUP_DASH_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WINDUP_DASH_RUN].m_name = "WindupDashRun";
    m_anims[ANIM_WINDUP_DASH_BUMPED].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_WINDUP_DASH_BUMPED].m_name = "WindupDashBumped";
    m_anims[ANIM_WINDUP_DASH_BUMPED].m_blendInTime = 0.1f;
    m_anims[ANIM_WINDUP_DASH_BUMPED].m_blendOutTime = 0.15f;
    m_anims[ANIM_INMATE_RELEASE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_INMATE_RELEASE].m_name = "InmateRelease";
    m_anims[ANIM_INMATE_RELEASE].m_blendInTime = 0.15f;
    m_anims[ANIM_INMATE_RELEASE].m_blendOutTime = 0.15f;
    m_anims[ANIM_CAPTURE_INTRO].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_CAPTURE_INTRO].m_name = "CaptureIntro";
    m_anims[ANIM_CAPTURE_INTRO].m_blendInTime = 0.15f;
    m_anims[ANIM_CAPTURE_INTRO].m_blendOutTime = 0.15f;
    m_anims[ANIM_CAPTURE_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CAPTURE_IDLE].m_name = "CaptureIdle";
    m_anims[ANIM_CONFINEMENT_LAND].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_CONFINEMENT_LAND].m_name = "ConfinementLand";
    m_anims[ANIM_CONFINEMENT_LAND].m_blendInTime = 0.15f;
    m_anims[ANIM_CONFINEMENT_LAND].m_blendOutTime = 0.15f;
    m_anims[ANIM_CONFINEMENT_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CONFINEMENT_IDLE].m_name = "ConfinementIdle";
}

// 0x80238F80
void IThink_BO_Player::Update(float a_dt) {
    m_stateTime += a_dt;
    m_time += a_dt;
    PreUpdate(a_dt);
    if (m_state != STATE_NORMAL && m_state != STATE_SCRIPTED) {
        GetMover()->SetFlags(0);
    }
    switch (m_state) {
    case STATE_NORMAL: {
        // Not used (something here compiles to nothing in the original; that it's this is a guess)
        float bump = fabsf(m_knock);
    }
    case STATE_WIND_UP:
    case 5:  // no state has this number
    default:
        if (m_isDashing) {
            m_dashTime += a_dt;
            float isSlowing = Length(GetVelocity()) < Length(m_velocity) &&
                            Length(GetVelocity()) < 4.0f;
            if (m_dashTime > 0.5f || isSlowing) {
                SetDashing(false);
            }
        }
        UpdateMovement(a_dt);
        HandleContacts(a_dt);
        if (m_inmates.m_size != 0 && IsInLightTooLong()) {
            EvictInmates(EVICT_SPOTLIGHT);
        }
        break;
    case STATE_SCRIPTED:
        UpdateScripted(a_dt);
        break;
    case STATE_CAPTURED:
        if (m_inmates.m_size != 0) {
            EvictInmates(EVICT_SPOTLIGHT);
        }
        UpdateCaptured(a_dt);
        break;
    case STATE_COLLECTING:
        if (!m_isPlayingOnce) {
            SetState(STATE_NORMAL, false);
        }
        break;
    case STATE_CONTAINED:
        break;
    }
    PostUpdate(a_dt);
}

// 0x8023944C
// A police arm takes hold of it, or (a_captor NULL) lets it go into the pen, falling at a_speed
void IThink_BO_Player::SetCaptor(const GameObjectHandle* a_captor, float a_speed) {
    IMoveBiPed* mover = GetMover();
    if (a_captor != 0) {
        CallScriptFunction(GetPlayerObject(), "OnPlayerGrabbed");
        SetState(STATE_CAPTURED, false);
        m_captor = *a_captor;
    } else {
        SetState(STATE_CONTAINED, false);
        m_captor.m_value = 0;
        if (mover != 0) {
            Vector3 impulse(0.0f, -a_speed, 0.0f);
            mover->ApplyPhysicsImpulse(&impulse);
        }
    }
    if (mover != 0) {
        mover->SetGravityEnabled(m_captor.m_value == 0);
    }
}

// 0x80239548
// Where a police arm holds it
Vector3 IThink_BO_Player::GetGrabPosition() {
    Vector3 position = GetCurrentPosition();
    RwMatrixTag& frame = GetPlayerObject()->m_frame->modelling;
    position.y += 0.2f;
    Vector3 forward(frame.at);
    SetUnitLength(forward);
    position -= forward * 0.7f;
    return position;
}

// 0x802396E8
Vector3 IThink_BO_Player::GetCurrentPosition() {
    Vector3 position(GetPlayerObject()->m_frame->modelling.pos);
    return position;
}

// 0x8023970C
bool IThink_BO_Player::CanBeTargeted() {
    if (m_isTargeted || IsCaptured() || m_state == STATE_CONTAINED) {
        return false;
    }
    return true;
}

// 0x80239764
// Takes the free place in the containment pen that's nearest to it
Vector3 IThink_BO_Player::TakeContainmentPlace() {
    ReturnContainmentPlace();
    Vector3 ownPosition(GetPlayerObject()->m_frame->modelling.pos);
    const BO_IndexedPlace& place = GetManager()->GetThink()->TakeContainmentPlace(&ownPosition);
    Vector3 position(place.m_position);
    m_containmentPlace = BO_IndexedPlace(place.m_position, place.m_index);
    m_hasContainmentPlace = true;
    return position;
}

// 0x80239810
void IThink_BO_Player::ReturnContainmentPlace() {
    if (m_hasContainmentPlace) {
        GetManager()->GetThink()->ReturnContainmentPlace(m_containmentPlace);
        m_hasContainmentPlace = false;
    }
    m_isLeavingContainment = false;
}

// 0x80239864
// A watch light starts or stops being on it; the inmates run if it has been lit too long
void IThink_BO_Player::SetInLight(IThink_BO_Watchlight* a_light, bool a_isAdd) {
    bool wasLit = m_lights.m_size != 0;
    if (a_isAdd) {
        if (m_lights.m_size == 0) {
            m_litSince = m_time;
        }
        if (m_lights.Find(a_light->GetGameObject()->m_handle) == -1) {
            m_lights.Add(a_light->GetGameObject()->m_handle);
        }
    } else {
        unsigned int index = m_lights.Find(a_light->GetGameObject()->m_handle);
        if (index != -1) {
            m_lights.EraseOrdered(index);
        }
    }
    if (m_computer != 0) {
        if (!wasLit && m_lights.m_size != 0) {
            m_computer->OnLightChange(true);
        } else if (wasLit && m_lights.m_size != 0) {
            m_computer->OnLightChange(false);
        }
    }
    if (IsInLightTooLong()) {
        EvictInmates(EVICT_SPOTLIGHT);
    }
}

// 0x80239A50
bool IThink_BO_Player::IsInLightTooLong() {
    return m_lights.m_size != 0 ? GetTimeInLight() > m_catchTime : false;
}

// 0x80239AA0
Vector3 IThink_BO_Player::GetTrolleyOffset() {
    return m_trolleyOffset;
}

// 0x80239ABC
Vector3 IThink_BO_Player::GetTrolleyPosition() {
    Vector3 trolley = GetTrolleyOffset();
    return ToWorld(GetPlayerObject()->m_frame->modelling, trolley);
}

// 0x80239B40
bool IThink_BO_Player::HasInmatesJumpingIn() {
    return m_jumpingInmates.m_size != 0;
}

// 0x80239B54
bool IThink_BO_Player::IsDocked() {
    return m_isDocked;
}

// 0x80239B5C
// Turns its collision back on (once it's clear of the walls), or off
void IThink_BO_Player::SetWallCollision(bool a_on) {
    CollisionObject* body = GetPlayerObject()->m_collide->m_object;
    if (a_on) {
        if (!IsBoxClearOfMasks(GetPlayerObject(), m_group, m_blockMask, 0)) {
            m_isSolid = false;
            m_isRestoringCollision = true;
        } else {
            m_isSolid = true;
            m_isRestoringCollision = false;
        }
    } else {
        m_isSolid = false;
        m_isRestoringCollision = false;
        body->m_group = GROUP_LEVEL_ONLY;
        body->m_blockMask = 0;
    }
}

// 0x80239BF0
// Its difficulty as a skill: its computer player's, and how fast the watch lights charge on it
float IThink_BO_Player::GetSkill() {
    return GetCurveValue(0, true, m_difficulty);
}

// 0x80239C1C
void IThink_BO_Player::SetAnimationStrides() {
    if (m_areStridesSet) {
        return;
    }
    if (IsSetReady(m_animController)) {
        SetStride(m_anims[ANIM_WALK], m_walkSpeed);
        SetStride(m_anims[ANIM_RUN], m_runSpeed);
        SetStride(m_anims[ANIM_WINDUP_DASH_RUN], m_runSpeed);
        m_areStridesSet = true;
    }
}

// 0x80239CF8
float IThink_BO_Player::GetTimeInLight() {
    return m_time - m_litSince;
}

// 0x80239D08
// Whether a police arm can take hold of it now
bool IThink_BO_Player::CanBeGrabbed() {
    if (m_inmates.m_size != 0 || m_jumpingInmates.m_size != 0) {
        return false;
    }
    if (m_lights.m_size != 0 && m_time - m_litSince < m_catchTime) {
        return false;
    }
    if (IsDashing()) {
        return false;
    }
    return !(sqrtf(GetMover()->GetImpulse()->LengthSquared()) > 1.5f);
}

// 0x80239EBC
// The trolley bone's matrix, in the world (in the model's space if a_isLocal)
Matrix IThink_BO_Player::GetTrolleyBoneMatrix(bool a_isLocal) {
    if (m_trolleyBone >= 0) {
        RpHAnimHierarchy* hierarchy = GetPlayerObject()->m_animate->AnimBlender::m_hierarchy;
        RenderMatrix matrix(reinterpret_cast<RwMatrixTag*>(fn_8032C22C(hierarchy))[m_trolleyBone]);
        if (!a_isLocal) {
            MatrixPrepend(&matrix.m_matrix, &GetPlayerObject()->m_frame->modelling);
        }
        return matrix.m_matrix;
    }
    return GetPlayerObject()->m_frame->modelling;
}

// 0x8023A0DC
// The inmates jump out of the trolley and run; a_cause goes to the script
void IThink_BO_Player::EvictInmates(int a_cause) {
    if ((m_inmates.m_size == 0 && m_jumpingInmates.m_size == 0) || a_cause >= EVICT_CAUSE_COUNT || a_cause < 0) {
        return;
    }
    for (unsigned int i = 0; i < m_jumpingInmates.m_size; i++) {
        BO_TrolleySlot& slot = m_jumpingInmates[i];
        GameObject* inmate = Deref<GameObject>(slot.m_inmate);
        slot.m_inmate.m_value = 0;
        GetInmateThink(inmate)->ClearMoves();
        IThink_BO_Jailfish* think = GetInmateThink(inmate);
        think->Spook(GetPlayerObject(), a_cause == EVICT_SPOTLIGHT, false);
        m_freeSlots.Add(slot);
    }
    m_jumpingInmates.Resize(0);
    for (unsigned int i = 0; i < m_inmates.m_size; i++) {
        BO_TrolleySlot& slot = m_inmates[i];
        GameObject* inmate = Deref<GameObject>(slot.m_inmate);
        slot.m_inmate.m_value = 0;
        IThink_BO_Jailfish* think = GetInmateThink(inmate);
        think->Spook(GetPlayerObject(), a_cause == EVICT_SPOTLIGHT, true);
        m_freeSlots.Add(slot);
    }
    m_inmates.Resize(0);
    BO_CallScript(GetPlayerObject(), "OnInmatesEvicted", a_cause == EVICT_SPOTLIGHT);
}

// 0x8023A3C0
bool IThink_BO_Player::IsDashing() {
    return m_isDashing && m_dashTime > 0.0f;
}

// 0x8023A3EC
// Whether the police arm holds it (in the captured state it answers yes to any arm)
bool IThink_BO_Player::IsCapturedBy(const GameObjectHandle* a_captor) {
    return m_captor == *a_captor || m_state == STATE_CAPTURED;
}

// 0x8023A418
bool IThink_BO_Player::IsCaptured() {
    return m_captor.m_value != 0 || m_state == STATE_CAPTURED;
}

// 0x8023A440
// Changes its state (also to the same one, if a_isForced)
void IThink_BO_Player::SetState(int a_state, bool a_isForced) {
    if (a_state != m_state || a_isForced) {
        switch (m_state) {
        case STATE_SCRIPTED: {
            IMoveBiPed* mover = GetMover();
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(0.0f);
            mover->SetFlags(0);
            break;
        }
        case STATE_CONTAINED:
            m_isLeavingContainment = true;
            break;
        case STATE_WIND_UP:
            CallScriptFunction(GetPlayerObject(), "OnEndWindUp");
            break;
        }
        IMoveBiPed* mover = GetMover();
        switch (a_state) {
        case STATE_SCRIPTED:
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
            mover->SetFlags(0);
            break;
        case STATE_CAPTURED:
            PlayOnce(ANIM_CAPTURE_INTRO);
            break;
        case STATE_CONTAINED:
            mover->StopPhysics();
            BO_CallScript(GetPlayerObject(), "OnEnterContainment", m_containmentPlace.m_position);
            m_jumpDownStep = JUMP_DOWN_NONE;
            break;
        case STATE_WIND_UP:
            CallScriptFunction(GetPlayerObject(), "OnStartWindUp");
            PlayOnce(ANIM_WINDUP_DASH_LEADIN);
            BO_ComputerPlayer::TellAllWindUp();
            break;
        }
        if (m_isDashing && a_state != STATE_NORMAL) {
            SetDashing(false);
        }
        m_stateTime = 0.0f;
        m_state = a_state;
    }
}

// 0x8023A64C
// Steers it, unless it's knocked or busy with a one-off animation
void IThink_BO_Player::UpdateMovement(float a_dt) {
    bool isStopped = false;
    m_steering = Vector3(0.0f, 0.0f, 0.0f);
    if (m_knock > 0.0f) {
        isStopped = true;
        if (sqrtf(GetVelocity().LengthSquared()) < 0.5f) {
            m_knock = 0.0f;
        }
    }
    if (m_isPlayingOnce) {
        switch (m_onceAnim) {
        case ANIM_PULL_SHEET_LEFT:
        case ANIM_PULL_SHEET_RIGHT:
        case ANIM_INMATE_RELEASE:
            isStopped = true;
            break;
        }
    }
    IMoveBiPed* mover = GetMover();
    if (isStopped) {
        mover->SetFlags(0);
    } else if (m_padIndex >= 0) {
        SteerWithPad(a_dt);
    } else if (m_computerSteering.m_delay <= 0.0f) {
        if (m_computerSteering.m_canWalk) {
            RestoreTarget(mover);
        }
        SteerWithComputer(a_dt);
        m_computerSteering.m_canWalk = m_computer->CanWalk();
        if (m_computerSteering.m_canWalk) {
            SteerAroundWalls(mover, true, -1.0f);
            if (m_steer.m_hasSavedTarget) {
                m_computer->KeepApart();
            }
        }
    } else {
        m_computerSteering.m_delay -= a_dt;
    }
}

// 0x8023A8CC
// Steers it with its pad, the way its camera looks
void IThink_BO_Player::SteerWithPad(float a_dt) {
    IMoveBiPed* mover = GetMover();
    Viewport* view = ViewportAt(m_viewIndex);
    Camera* camera = view != 0 ? view->GetCamera() : 0;
    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    if (pad != 0) {
        if (camera != 0) {
            float playSpeed;
            float stickX = pad->GetAxis(0) / 127.0f;
            float stickY = pad->GetAxis(1) / 127.0f;
            RwMatrixTag* cameraMatrix = RwFrameGetLTM(camera->m_frame);
            Vector3 forward(cameraMatrix->at);
            Vector3 right(cameraMatrix->right);
            Vector3 direction(0.0f, 0.0f, 0.0f);
            Vector3 flat;
            flat = forward;
            flat.y = 0.0f;
            SetUnitLength(flat);
            flat *= -stickY;
            direction += flat;
            flat = right;
            flat.y = 0.0f;
            SetUnitLength(flat);
            flat *= -stickX;
            direction += flat;
            direction *= GetMaxSpeed();
            m_steering = direction;
            playSpeed = m_animController.m_playSpeed;
            float speed = playSpeed * Length(direction);
            if (speed > playSpeed * GetMaxSpeed()) {
                speed = playSpeed * GetMaxSpeed();
            }
            if (speed < GetMaxSpeed() / 10.0f) {
                speed = 0.0f;
            }
            SetUnitLength(direction);
            mover->SetTopSpeed(speed);
            if (speed > 1.0e-6f) {
                mover->SetTarget(&direction);
                if (m_state == STATE_WIND_UP) {
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                } else {
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                }
            } else {
                mover->SetFlags(0);
            }
            if (pad->JustPressed(BO_ACTION_PRIMARY)) {
                OnPrimaryButton();
            } else if (IsAutoDocking() && m_isDocked) {
                OnPrimaryButton();
            }
            UpdateWindUp(a_dt, IsEitherHeld(pad, BO_ACTION_WIND_UP, BO_ACTION_WIND_UP_ALT));
        }
    } else {
        mover->SetFlags(0);
    }
}

// 0x8023B12C
// Looks for the nearest rope, and snaps to it if it's slow enough or was asked to
void IThink_BO_Player::UpdateDocking(float a_dt) {
    if (m_state != STATE_NORMAL && m_state != STATE_COLLECTING) {
        m_isNearDock = false;
        return;
    }
    BOManager* manager = GetManager();
    Vector3 position = GetCurrentPosition();
    BO_RopePlace dock = manager->GetThink()->GetCollectionPlace(&position);
    float distance = FlatDistance(position, dock.m_position);
    if (distance < m_dockDistance) {
        m_nearDock = dock;
        m_isNearDock = true;
    } else if (m_isNearDock && distance > 0.08f + m_dockDistance) {
        m_isNearDock = false;
    }
    if (!IsZero(m_push)) {
        StopAgainstPush(a_dt);
        return;
    }
    if (m_freeSlots.m_size == 0 || m_state == STATE_WIND_UP || IsDashing()) {
        return;
    }
    bool isDocking = false;
    if (m_isNearDock) {
        bool isSlow = Length(m_steering) <= m_dockSpeed;
        bool isForced = IsAutoDocking();
        if (isSlow || isForced) {
            isDocking = true;
            DockAt(a_dt, isForced, &position, &dock);
        }
    }
    if (m_autoDockTime > 0.0f) {
        if (m_isNearDock) {
            if (!m_isDocked) {
                m_autoDockTime -= a_dt;
                if (m_autoDockTime <= 0.0f) {
                    float left =
                        FlatDistance(m_nearDock.m_position, Vector3(GetPlayerObject()->m_frame->modelling.pos));
                    if (left < 0.05f + m_autoDockDistance) {
                        m_autoDockTime = 0.3f;
                        m_autoDockDistance = left;
                    } else {
                        m_autoDockTime = 0.0f;
                    }
                }
            }
        } else {
            m_autoDockTime = 0.0f;
        }
    }
    if (!isDocking) {
        m_dockingTime = 0.0f;
    }
}

// 0x8023B6B0
// Moves it to the rope and turns it to face along it; only the player nearest to the rope snaps
void IThink_BO_Player::DockAt(float a_dt, bool a_isForced, const Vector3* a_position,
                              const BO_RopePlace* a_dock) {
    GameObjectHandle nearest = FindNearest<GameObjectHandle, void*>(
        static_cast<SBLevel*>(g_world)->m_playerObjects, &a_dock->m_position, 0, 0);
    GameObject* object = GetPlayerObject();
    if (!(nearest == object->m_handle)) {
        return;
    }
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    CollisionObject* body = object->m_collide->m_object;
    if (m_dockingTime >= 0.1f || a_isForced) {
        m_dockingTime = 0.1f;
        RwMatrixTag& frame = GetPlayerObject()->m_frame->modelling;
        Vector3 spot = a_dock->m_position;
        spot.x += 0.05f + body->m_extent.x;
        Vector3 offset = spot - frame.pos;
        offset.y = 0.0f;
        if (Length(offset) > 0.05f) {
            mover->MoveBy(&offset, false);
        } else {
            Vector3 forward(GetPlayerObject()->m_frame->modelling.at);
            SetUnitLength(forward);
            float side = forward.z < 0.0f ? -1.0f : 1.0f;
            LookAlong(GetPlayerObject(), Vector3(0.0f, 0.0f, side),
                      Vector3(0.0f, 1.0f, 0.0f));
            m_dock = *a_dock;
            m_isDocked = true;
            m_dockExpires = false;
        }
        mover->SetSpeed(0.0f);
        mover->StopPhysics();
        mover->SetFlags(0);
    } else {
        m_dockingTime += a_dt;
    }
}

// 0x8023BAB8
// Stops it walking against another player's push (it only turns)
void IThink_BO_Player::StopAgainstPush(float a_dt) {
    IMoveBiPed* mover = GetMover();
    if (mover->GetFlags() == MOVE_STATE_TO_TARGET) {
        Vector3* target = mover->GetTarget();
        if (Dot(Vector3(*target), m_push) < 0.0f) {
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        }
    }
    m_push = Vector3(0.0f, 0.0f, 0.0f);
}

// 0x8023BB78
void IThink_BO_Player::UpdateScripted(float a_dt) {
}

// 0x8023BB7C
void IThink_BO_Player::UpdateCaptured(float a_dt) {
    if (m_inmates.m_size != 0) {
        EvictInmates(EVICT_SPOTLIGHT);
    }
    GetMover()->SetFlags(0);
}

// 0x8023BBD4
// Turns its wall collision back on after the pen, pushing it out of the wall first
void IThink_BO_Player::UpdateWallCollision(float a_dt) {
    IMoveBiPed* mover = GetMover();
    if ((m_state == STATE_NORMAL || m_state == STATE_WIND_UP) && !m_isSolid && !m_isRestoringCollision &&
        mover->IsOnFloor() && !IsInvincible()) {
        SetWallCollision(true);
    }
    if (!m_isSolid && (IsInvincible() || m_isRestoringCollision)) {
        BOManager* manager = GetManager();
        GameObject* wall = GetObject(manager->GetThink()->GetCollisionWall());
        CollisionObject* wallBody = wall->m_collide->m_object;
        CollisionObject* body = GetPlayerObject()->m_collide->m_object;
        float depth = (wallBody->m_center.z + wallBody->m_extent.z) - (body->m_center.z - body->m_extent.z);
        if (depth > 0.0f) {
            mover->MoveBy(&(Vector3(0.0f, 0.0f, 1.0f) * fabsf(depth)), true);
        }
    }
    if (m_isRestoringCollision) {
        Vector3 hit(0.0f, 0.0f, 0.0f);
        if (IsBoxClearOfMasks(GetPlayerObject(), m_group, m_blockMask, &hit)) {
            m_isSolid = true;
            m_isRestoringCollision = false;
        } else {
            MoveOutOfWall(a_dt, &hit);
        }
    }
}

// 0x8023BE34
void IThink_BO_Player::PreUpdate(float a_dt) {
    if (m_buttonCooldown > 0.0f) {
        m_buttonCooldown -= a_dt;
    }
    if (m_collideCooldown > 0.0f) {
        m_collideCooldown -= a_dt;
    }
    TakeInArrivedInmates();
    MoveTowards(&m_knockBudget, 10.0f, 10.0f * a_dt);
    UpdateWallCollision(a_dt);
    if (m_isLeavingContainment) {
        if (m_hasContainmentPlace) {
            if (m_isSolid) {
                float distance = sqrtf((AsVector3(GetPlayerObject()->m_frame->modelling.pos) -
                                        m_containmentPlace.m_position)
                                           .LengthSquared());
                if (distance > 0.3f) {
                    ReturnContainmentPlace();
                }
            }
        } else {
            m_isLeavingContainment = false;
        }
    }
}

// 0x8023C054
void IThink_BO_Player::PostUpdate(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    UpdateAnimations();
    m_animController.EndUpdate();
    m_velocity = GetVelocity();
    GetManager()->GetThink()->OnPlayerUpdated(GetPlayerObject());
    UpdateEffects(a_dt);
    UpdateBlink(false, a_dt);
    TrackFrameMovement();
    bool wasNearDock = m_isNearDock;
    bool wasDocked = m_isDocked;
    UpdateDocking(a_dt);
    if (wasNearDock != m_isNearDock) {
        if (m_isNearDock) {
            BO_CallScript(GetPlayerObject(), "OnDockingAreaEntered", m_nearDock.m_position, m_nearDock.m_index);
        } else {
            CallScriptFunction(GetPlayerObject(), "OnDockingAreaExited");
        }
    }
    // Docking is lost unless DockAt kept it this frame
    if (m_dockExpires) {
        m_isDocked = false;
    }
    m_dockExpires = true;
    if (wasDocked != m_isDocked) {
        if (m_isDocked) {
            BO_CallScript(GetPlayerObject(), "OnDockingSnapped", m_dock.m_position, m_dock.m_index);
        } else {
            CallScriptFunction(GetPlayerObject(), "OnDockingUnsnapped");
        }
    }
    UpdateRunSound(a_dt);
    m_lastPush = m_framePush;
    m_framePush = Vector3(0.0f, 0.0f, 0.0f);
}

// 0x8023C21C
// Moves the inmates that have landed in the trolley to its load
void IThink_BO_Player::TakeInArrivedInmates() {
    for (unsigned int i = 0; i < m_jumpingInmates.m_size;) {
        BO_TrolleySlot& slot = m_jumpingInmates[i];
        IThink_BO_Jailfish* inmate = GetInmateThink(Deref<GameObject>(slot.m_inmate));
        if (inmate->m_state == IThink_BO_Jailfish::STATE_JUMP_IN) {
            i++;
        } else {
            m_inmates.Add(slot);
            m_jumpingInmates.RemoveAt(i);
        }
    }
}

// 0x8023C3A4
// The primary button: snaps to the rope, collects an inmate, or sends the load to a springpad
void IThink_BO_Player::OnPrimaryButton() {
    if (!m_isDocked && m_isNearDock && m_freeSlots.m_size != 0) {
        m_autoDockTime = 0.3f;
        m_autoDockDistance = FlatDistance(m_nearDock.m_position, AsVector3(GetPlayerObject()->m_frame->modelling.pos));
    } else if (!(m_buttonCooldown > 0.0f)) {
        m_buttonCooldown = 0.2f;
        if (m_isDocked) {
            CollectInmate();
            if (IsAutoDocking()) {
                m_autoDockTime = 0.0f;
            }
        } else if (m_isNearDock && m_freeSlots.m_size == 0) {
            CallOnPrimaryButtonPressedCannotCollectInmate(&m_nearDock, CANNOT_COLLECT_FULL);
        } else if (m_inmates.m_size != 0) {
            unsigned int released = ReleaseInmates();
            if (released != 0) {
                BO_CallScript(GetPlayerObject(), "OnPrimaryButtonPressedInmateReleased", (int)released);
            } else {
                CallScriptFunction(GetPlayerObject(), "OnPrimaryButtonPressedNoResponse");
            }
        } else {
            CallScriptFunction(GetPlayerObject(), "OnPrimaryButtonPressedNoResponse");
        }
    }
}

// 0x8023C5DC
// Winds up while the button's held, and dashes when it's let go
void IThink_BO_Player::UpdateWindUp(float a_dt, bool a_isHeld) {
    if (!m_isDashing) {
        if (m_state == STATE_WIND_UP) {
            if (a_isHeld) {
                return;
            }
        } else if (!a_isHeld) {
            return;
        }
        if (a_isHeld) {
            SetDashing(false);
            SetState(STATE_WIND_UP, false);
        } else {
            Vector3 forward(GetPlayerObject()->m_frame->modelling.at);
            SetUnitLength(forward);
            float speed = Lerp(0.0f, m_dashSpeed, GetWindUpAmount());
            IMoveBiPed* mover = GetMover();
            Vector3 impulse = forward * speed;
            mover->ApplyPhysicsImpulse(&impulse);
            SetDashing(true);
            SetState(STATE_NORMAL, false);
        }
    }
}

// 0x8023C818
void IThink_BO_Player::SetDashing(bool a_isDashing) {
    if (m_isDashing != a_isDashing) {
        if (a_isDashing) {
            CallScriptFunction(GetPlayerObject(), "OnDashStart");
        } else {
            CallScriptFunction(GetPlayerObject(), "OnDashEnd");
        }
        m_dashTime = 0.0f;
        m_isDashing = a_isDashing;
    }
}

// 0x8023C89C
// How far the wind up has got (0 to 1)
float IThink_BO_Player::GetWindUpAmount() {
    if (m_state != STATE_WIND_UP) {
        return 0.0f;
    }
    float amount = m_stateTime / m_windUpTime;
    return g_BO_maxWindUp < amount ? g_BO_maxWindUp : amount;
}

// 0x8023C8D0
bool IThink_BO_Player::IsAutoDocking() {
    return m_autoDockTime > 0.0f;
}

// 0x8023C8E8
// Tells the script no inmate could be collected, with the rope's object
void IThink_BO_Player::CallOnPrimaryButtonPressedCannotCollectInmate(const BO_RopePlace* a_dock, int a_reason) {
    GetManager();
    BO_CallScript(GetPlayerObject(), "OnPrimaryButtonPressedCannotCollectInmate", a_reason,
                  *a_dock->m_rope.Get());
}

// 0x8023C970
// Has an inmate jump from the rope into the trolley, and pulls the sheet (a pad player pulls it
// even when there's none)
bool IThink_BO_Player::CollectInmate() {
    BOManager* manager = GetManager();
    if (m_freeSlots.m_size == 0) {
        if (IsPadControlled()) {
            CallOnPrimaryButtonPressedCannotCollectInmate(&m_dock, CANNOT_COLLECT_FULL);
        }
        return false;
    }
    GameObjectHandle handle = manager->GetThink()->FindInmate(
        reinterpret_cast<const RwV3d*>(&m_dock.m_position), false, true);
    if (handle.m_value == 0) {
        if (IsPadControlled()) {
            CallOnPrimaryButtonPressedCannotCollectInmate(&m_dock, CANNOT_COLLECT_NO_INMATE);
        } else {
            return false;
        }
    } else {
        GameObject* inmate = Deref<GameObject>(handle);
        float height, x, z;
        x = m_trolleyOffset.x;
        z = m_trolleyOffset.z;
        height = 2.0f * GetPlayerObject()->m_collide->m_object->m_extent.y;
        BO_TrolleySlot& slot = m_freeSlots.m_data[m_freeSlots.m_size - 1];
        slot.m_inmate = handle;
        m_jumpingInmates.Add(slot);
        m_freeSlots.m_size--;
        GetInmateThink(inmate)->JumpIntoTrolley(GetPlayerObject()->m_handle, Vector3(x, height, z),
                                                Vector3(x, 0.15f, z), slot.m_position);
        GetInmateThink(inmate)->m_player = GameObjectHandle(GetPlayerObject()->m_handle);
        BO_RopePlace spawn = GetInmateThink(inmate)->m_spawnPlace;
        BO_CallScript(GetPlayerObject(), "OnPrimaryButtonPressedInmateCollected", *spawn.m_rope.Get());
        if (m_computer != 0) {
            m_computer->OnCollected();
        }
    }
    RwMatrixTag& frame = GetPlayerObject()->m_frame->modelling;
    Vector3 position(frame.pos);
    Vector3 forward(frame.at);
    SetUnitLength(forward);
    if (GetTurnAngle2D(forward.x, forward.z, m_dock.m_position.x - position.x,
                       m_dock.m_position.z - position.z) < 0.0f) {
        PlayOnce(ANIM_PULL_SHEET_LEFT);
    } else {
        PlayOnce(ANIM_PULL_SHEET_RIGHT);
    }
    SetState(STATE_COLLECTING, false);
    return true;
}

// Where the player's trolley is in the world (GetTrolleyPosition, without the copy)
static inline Vector3 GetTrolleyInWorld(IThink_BO_Player* a_player) {
    const Vector3& trolley = a_player->GetTrolleyOffset();
    return ToWorld(a_player->GetPlayerObject()->m_frame->modelling, trolley);
}

// 0x8023CDF4
// Whether the springpad is near enough (or touched) to take the inmates
bool IThink_BO_Player::IsSpringpadInReach(GameObject* a_springpad) {
    if (m_touchedSpringpads.Find(a_springpad->m_handle) != -1) {
        return true;
    }
    Vector3 position = GetTrolleyInWorld(this);
    return static_cast<BOSpringpad*>(a_springpad)->GetThink()->IsInReach(&position);
}

// Whether it's a handle to nothing
static inline bool IsNullHandle(GameObjectHandle a_handle) {
    return a_handle.m_value == 0;
}

// 0x8023CF0C
// Sends the whole load to the nearest ready springpad, one after another; gives how many
unsigned int IThink_BO_Player::ReleaseInmates() {
    BOManager* manager = GetManager();
    if (m_inmates.m_size == 0) {
        return 0;
    }
    Vector3 position = GetCurrentPosition();
    GameObjectHandle springpad = manager->GetThink()->FindReadySpringpad(&position);
    if (IsNullHandle(springpad)) {
        return 0;
    }
    GameObject* target = Deref<GameObject>(springpad);
    if (!IsSpringpadInReach(target)) {
        return 0;
    }
    float interval = static_cast<BOSpringpad*>(target)->GetThink()->m_inmateInterval;
    int count = 0;
    for (unsigned int i = 0; i < m_inmates.m_size; i++) {
        BO_TrolleySlot& slot = m_inmates[i];
        GameObject* inmate = Deref<GameObject>(slot.m_inmate);
        slot.m_inmate.m_value = 0;
        m_freeSlots.Add(slot);
        GetInmateThink(inmate)->BounceOverWall(GetPlayerObject()->m_handle, springpad, slot.m_jumpPosition,
                                               i * interval);
        count++;
    }
    m_inmates.Resize(0);
    PlayOnce(ANIM_INMATE_RELEASE);
    return count;
}

// The unit vector along a_vector (or zero), taking its own copy
static inline Vector3 GetUnit(Vector3 a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
    return a_vector;
}

// 0x8023D27C
// Gets pushed along a_direction, or towards the middle of the area if the last push didn't move it
void IThink_BO_Player::PushAway(float a_dt, const Vector3* a_direction) {
    IMoveBiPed* mover = GetMover();
    Vector3 push(a_direction->x, a_direction->y, a_direction->z);
    m_framePush = push;
    //! @bug: m_frameMovement's position is how far it moved only if it hasn't turned; a turn adds a
    //! swing about the world's origin, so a turning player can be sent to the middle wrongly (or not
    //! be sent there when something holds it).
#if FIX_BUGS
    if (!IsZero(m_lastPush) &&
        m_lastPush.x * m_frameStep.x + m_lastPush.y * m_frameStep.y + m_lastPush.z * m_frameStep.z <= 0.0f)
#else
    if (!IsZero(m_lastPush) &&
        m_lastPush.x * m_frameMovement.m_matrix.pos.x + m_lastPush.y * m_frameMovement.m_matrix.pos.y +
        m_lastPush.z * m_frameMovement.m_matrix.pos.z <= 0.0f)
#endif
    {
        RwMatrixTag& frame = GetPlayerObject()->m_frame->modelling;
        const RwV3d& middle = GetManager()->GetThink()->GetMiddle();
        push = GetUnit(Vector3(middle.x - frame.pos.x, middle.y - frame.pos.y, middle.z - frame.pos.z));
        m_framePush = Vector3(0.0f, 0.0f, 0.0f);
    }
    m_push = push;
    SetUnitLength(m_push);
    m_push *= 2.5f;
    Vector3 step = m_push * a_dt;
    mover->MoveBy(&step, false);
}

// 0x8023D660
// Bumps into the players, inmates and springpads it touches
void IThink_BO_Player::HandleContacts(float a_dt) {
    m_touchedSpringpads.Resize(0);
    for (CollisionContact* contact = GetPlayerObject()->m_collide->m_object->GetContacts(); contact != 0;
         contact = contact->m_next) {
        GameObjectHandle handle = GetOtherContactObject(contact, &GetPlayerObject()->m_handle);
        if (m_touched.Find(handle) == -1) {
            GameObject* other = GetObject(handle);
            if (other != 0) {
                if (other->GetType() == GOT_BO_PLAYER) {
                    BumpPlayer(a_dt, other);
                } else if (other->GetType() == GOT_BO_JAILFISH) {
                    BumpInmates(a_dt, other);
                } else if (other->GetType() == GOT_BO_SPRINGPAD) {
                    TouchSpringpad(a_dt, other);
                }
            }
            m_touched.Add(handle);
        }
    }
}

// 0x8023D860
// Its velocity: the mover's physics and walking together
Vector3 IThink_BO_Player::GetVelocity() {
    IMoveBiPed* const mover = GetMover();
    Vector3* impulse = mover->GetImpulse();
    Vector3* actual = mover->GetActualVelocity();
    return Vector3(actual->x + impulse->x, actual->y + impulse->y, actual->z + impulse->z);
}

// 0x8023D8FC
// The speed it runs at (the higher its skill, the slower)
float IThink_BO_Player::GetMaxSpeed() {
    float skill = GetCurveValue(0, true, m_difficulty);
    float scale = Lerp(1.2f, 0.8f, skill);
    return scale * m_topSpeed;
}

// The other player's side of a knock, with its own speed and facing
static inline void HitBack(IThink_BO_Player* a_player, float a_speed, Vector3 a_direction, const Vector3* a_forward,
                           bool a_isDashing, IThink_BO_Player* a_other, bool a_isOtherDashing) {
    a_player->ExchangeKnock(a_speed, &a_direction, a_forward, a_isDashing, a_other, a_isOtherDashing);
}

// 0x8023D948
// Bumps into another player: knocks them if either dashes, else at a rope the nearer one pushes
void IThink_BO_Player::BumpPlayer(float a_dt, GameObject* a_player) {
    bool isDashing = IsDashing();
    bool isOtherDashing = static_cast<BOPlayer*>(a_player)->GetThink()->IsDashing();
    if (!isDashing && !isOtherDashing) {
        if (m_isNearDock) {
            bool shouldPush = false;
            if (IsZero(m_push)) {
                IThink_BO_Player* other = static_cast<BOPlayer*>(a_player)->GetThink();
                if (!IsZero(other->m_push)) {
                    shouldPush = true;
                } else {
                    Vector3 otherPosition(a_player->m_frame->modelling.pos);
                    Vector3 position(GetPlayerObject()->m_frame->modelling.pos);
                    float otherZ = m_nearDock.m_position.z - otherPosition.z;
                    float z = m_nearDock.m_position.z - position.z;
                    float otherX = m_nearDock.m_position.x - otherPosition.x;
                    float x = m_nearDock.m_position.x - position.x;
                    shouldPush = x * x + z * z <= otherX * otherX + otherZ * otherZ;
                }
            }
            bool isMoving = GetMover()->GetFlags() == MOVE_STATE_TO_TARGET || m_isNearDock;
            if (shouldPush && isMoving) {
                Vector3 offset = AsVector3(a_player->m_frame->modelling.pos) -
                                    AsVector3(GetPlayerObject()->m_frame->modelling.pos);
                offset.y = 0.0f;
                if (!IsZero(offset)) {
                    static_cast<BOPlayer*>(a_player)->GetThink()->PushAway(a_dt, &offset);
                }
            }
        }
    } else {
        float speed = sqrtf(GetVelocity().LengthSquared());
        float otherSpeed = sqrtf(
            static_cast<BOPlayer*>(a_player)->GetThink()->GetVelocity().LengthSquared());
        Vector3 position(GetPlayerObject()->m_frame->modelling.pos);
        RwMatrixTag& otherFrame = static_cast<BOPlayer*>(a_player)->GetThink()->GetPlayerObject()->m_frame->modelling;
        Vector3 direction = AsVector3(otherFrame.pos) - position;
        direction.y = 0.0f;
        SetUnitLength(direction);
        Vector3 forward(GetPlayerObject()->m_frame->modelling.at);
        forward.y = 0.0f;
        SetUnitLength(forward);
        Vector3 otherForward(a_player->m_frame->modelling.at);
        otherForward.y = 0.0f;
        SetUnitLength(otherForward);
        if (!IsZero(direction)) {
            IThink_BO_Player* other = static_cast<BOPlayer*>(a_player)->GetThink();
            ExchangeKnock(speed, &direction, &forward, isDashing,
                          static_cast<BOPlayer*>(a_player)->GetThink(), isOtherDashing);
            HitBack(other, otherSpeed, -direction, &otherForward, isOtherDashing, this, isDashing);
            other->m_touched.Add(GameObjectHandle(GetPlayerObject()->m_handle));
        }
    }
}

// The inmate the handle is to (NULL if it's freed or something else)
static inline GameObject* LookupInmate(GameObjectHandle a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0 && object->GetType() == GOT_BO_JAILFISH) {
        return object;
    }
    return 0;
}

// 0x8023E3A4
// Shoves an inmate out of the way, and the inmates touching it, and so on
void IThink_BO_Player::BumpInmates(float a_dt, GameObject* a_inmate) {
    if (!GetInmateThink(a_inmate)->IsSolid()) {
        return;
    }
    Vector3 position = GetCurrentPosition();
    Vector3 forward(GetPlayerObject()->m_frame->modelling.at);
    forward.y = 0.0f;
    SetUnitLength(forward);
    float speed = sqrtf(GetVelocity().LengthSquared());
    ShoveInmate(a_dt, speed, a_inmate, &position, &forward);
    Array<GameObjectHandle> seen;
    Array<GameObjectHandle> queue;
    seen.Add(a_inmate->m_handle);
    GameObject* current = a_inmate;
    while (current != 0) {
        for (CollisionContact* contact = current->m_collide->m_object->GetContacts(); contact != 0;
             contact = contact->m_next) {
            GameObjectHandle handle = GetOtherContactObject(contact, &current->m_handle);
            GameObject* next = LookupInmate(handle);
            if (next != 0 && seen.Find(handle) == -1) {
                ShoveInmate(a_dt, speed, next, &position, &forward);
                if (queue.Find(handle) == -1) {
                    queue.Add(handle);
                }
                seen.Add(handle);
            }
        }
        if (queue.m_size == 0) {
            break;
        }
        current = Deref<GameObject>(queue[queue.m_size - 1]);
        queue.m_size--;
    }
}

// 0x8023E9BC
// Notes a springpad it touches
void IThink_BO_Player::TouchSpringpad(float a_dt, GameObject* a_springpad) {
    if (m_touchedSpringpads.Find(a_springpad->m_handle) == -1) {
        m_touchedSpringpads.Add(a_springpad->m_handle);
    }
}

static inline float Linear(float a_value, float a_scale, float a_offset) {
    return a_value * a_scale + a_offset;
}

// a_vector scaled by a_speed, over a_dt
static inline Vector3 Scaled(const Vector3& a_vector, float a_speed, float a_dt) {
    float x = a_vector.x * a_speed;
    float y = a_vector.y * a_speed;
    float z = a_vector.z * a_speed;
    return Vector3(x * a_dt, y * a_dt, z * a_dt);
}

// a_out = a_vector scaled to length 1 (zero if it has no length)
static inline void SetNormalized(Vector3* a_out, const Vector3& a_vector) {
    float length = Length(a_vector);
    if (length == 0.0f) {
        a_out->x = a_out->y = a_out->z = 0.0f;
    } else {
        *a_out = a_vector * (1.0f / length);
    }
}

// How hard the player shoves: the faster it goes, the harder
static inline float GetShoveStrength(IThink_BO_Player* a_player) {
    return Clamp(0.5f + sqrtf(a_player->GetVelocity().LengthSquared()), g_BO_minShove, g_BO_maxShove);
}

// 0x8023EA80
// Moves an inmate in front of it out of the way and gives it an impulse away from a_position
void IThink_BO_Player::ShoveInmate(float a_dt, float a_speed, GameObject* a_inmate,
                                   const Vector3* a_position, const Vector3* a_forward) {
    Vector3 away(a_inmate->m_frame->modelling.pos.x - a_position->x, 0.0f,
                 a_inmate->m_frame->modelling.pos.z - a_position->z);
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_inmate->m_move);
    SetUnitLength(away);
    float ahead = Dot(*a_forward, away);
    if (ahead < 0.0f) {
        return;
    }
    float share = Linear(ahead, 1.25f, 0.25f);
    float strength = share;
    if (share >= 1.0f) {
        strength = 1.0f;
    }
    away *= strength;
    float moveSpeed = 1.1f * a_speed + 0.5f;
    mover->MoveBy(&Scaled(*a_forward, moveSpeed, a_dt), true);
    const Vector3* impulse = mover->GetImpulse();
    const Vector3* actual = mover->GetActualVelocity();
    Vector3 velocity(actual->x + impulse->x, actual->y + impulse->y, actual->z + impulse->z);
    float limit = GetShoveStrength(this);
    Vector3 add = away * limit;
    Vector3 sum;
    SetSum(sum, velocity, add);
    limit = Greater(sqrtf(velocity.LengthSquared()), limit);
    if (Length(sum) > limit) {
        SetNormalized(&sum, sum);
        sum *= limit;
        add = sum - velocity;
    }
    mover->ApplyPhysicsImpulse(&add);
}

// Knocks the player along a_push; a_velocity is the knocker's
static inline void Knock(IThink_BO_Player* a_player, Vector3 a_velocity, bool a_isDashing,
                         const Vector3& a_push) {
    a_player->ReceiveKnock(&a_velocity, a_isDashing, &a_push);
}

// 0x8023F1FC
// The knocks two players give each other from this one's motion: the other is knocked if this one
// dashes, and this one back if the other does
void IThink_BO_Player::ExchangeKnock(float a_speed, const Vector3* a_direction,
                                     const Vector3* a_forward, bool a_isDashing,
                                     IThink_BO_Player* a_other, bool a_isOtherDashing) {
    float ahead = Dot(*a_direction, *a_forward);
    if (ahead < 0.0f) {
        return;
    }
    float share = Linear(ahead, 1.5f, 0.0f);
    float strength = share;
    if (share >= 1.0f) {
        strength = 1.0f;
    }
    Vector3 push = *a_direction * strength * a_speed * 0.6f;
    float knock = LimitKnock(Length(push), 1.0f, 0.0f);
    SetUnitLength(push);
    push *= knock;
    if (Length(push) > 1.8f) {
        Knock(a_other, GetVelocity(), a_isDashing, push);
        Knock(this, a_other->GetVelocity(), a_isOtherDashing, -push);
    }
}

// a_out = a_first + a_second
static inline void AddVectors(Vector3& a_out, Vector3& a_first, Vector3& a_second) {
    a_out.x = a_first.x + a_second.x;
    a_out.y = a_first.y + a_second.y;
    a_out.z = a_first.z + a_second.z;
}

// 0x8023F738
// Gets knocked by a dashing player: no faster than it, nor than 8
void IThink_BO_Player::ReceiveKnock(const Vector3* a_velocity, bool a_isOtherDashing,
                                    const Vector3* a_push) {
    if (!IsCaptured() && a_isOtherDashing) {
        PlayOnce(ANIM_WINDUP_DASH_BUMPED);
        if (m_computer != 0) {
            m_computer->OnKnocked();
        }
        m_autoDockTime = 0.0f;
    } else {
        return;
    }
    if (m_collideCooldown <= 0.0f) {
        CallScriptFunction(GetPlayerObject(), "OnWindupDashCollide");
    }
    m_collideCooldown = 0.2f;
    if (m_isDashing) {
        m_dashTime = 0.0f;
    }
    IMoveBiPed* knockedMover = GetMover();
    const Vector3* impulse = knockedMover->GetImpulse();
    const Vector3* actual = knockedMover->GetActualVelocity();
    Vector3 own(actual->x + impulse->x, actual->y + impulse->y, actual->z + impulse->z);
    Vector3 sum;
    // The push is read as non-const here, so it's read again for the copy in change
    AddVectors(sum, own, const_cast<Vector3&>(*a_push));
    Vector3 change = *a_push;
    if (Length(sum) > Length(*a_velocity)) {
        SetUnitLength(sum);
        sum *= Length(*a_velocity);
        change = sum - own;
        if (Dot(change, *a_push) < 0.0f) {
            return;
        }
    }
    if (Length(sum) > 8.0f) {
        SetUnitLength(sum);
        sum *= 8.0f;
        change = sum - own;
        if (Dot(change, *a_push) < 0.0f) {
            return;
        }
    }
    float unused = sqrtf((own - sum).LengthSquared());  // worked out but never used
    IMoveBiPed* mover = GetMover();
    m_knock += Length(change);
    mover->ApplyPhysicsImpulse(&change);
}

// 0x8024005C
// a_speed * a_scale + a_add, gaining at most what's left of the budget. The one call gives 1 and
// 0, so nothing is gained and the budget is never used
float IThink_BO_Player::LimitKnock(float a_speed, float a_scale, float a_add) {
    float scaled = a_speed * a_scale + a_add;
    float gain = scaled - a_speed;
    if (gain > 0.0f) {
        if (gain > m_knockBudget) {
            gain = m_knockBudget;
        }
        scaled = a_speed + gain;
        m_knockBudget -= gain;
    }
    return scaled;
}

// 0x80240098
// Keeps the transform from its frame last update to its frame now (its inmates move with it)
void IThink_BO_Player::TrackFrameMovement() {
    m_frameMovement = m_lastFrame;
    MatrixInvert(&m_frameMovement.m_matrix);
    MatrixAppend(&m_frameMovement.m_matrix, &GetPlayerObject()->m_frame->modelling);
#if FIX_BUGS
    const RwV3d& now = GetPlayerObject()->m_frame->modelling.pos;
    const RwV3d& last = m_lastFrame.m_matrix.pos;
    m_frameStep = Vector3(now.x - last.x, now.y - last.y, now.z - last.z);
#endif
    m_lastFrame = GetRenderMatrix(GetPlayerObject());
}

// 0x802401E4
// Adds a place in the trolley, a_angle round it, with the spot an inmate jumps out to from there
void IThink_BO_Player::AddTrolleySlot(float a_angle, float a_jumpAngle) {
    Vector3 trolley = m_trolleyOffset;
    Vector3 slotWay(m_slotStretch * sinf(a_angle), 0.0f, cosf(a_angle));
    Vector3 jumpWay(m_slotStretch * sinf(a_jumpAngle), 0.0f, cosf(a_jumpAngle));
    Vector3 offset = slotWay * m_slotRadius;
    jumpWay *= m_jumpRadius;
    Vector3 position = trolley + offset;
    position.y = m_slotHeight;
    Vector3 rise(0.0f, m_jumpHeight, 0.0f);
    m_freeSlots.Add(BO_TrolleySlot(position, trolley + jumpWay + rise));
}

// 0x802403B4
// The minigame's manager
BOManager* IThink_BO_Player::GetManager() {
    if (m_manager.m_value == 0) {
        GameObject* object = g_world->FindObject(m_managerName);
        if (object != 0) {
            m_manager = object->m_handle;
        } else {
            return 0;
        }
    }
    return static_cast<BOManager*>(Deref<GameObject>(m_manager));
}

// 0x80240458
// Moves it away from a_from, the point where it overlaps
void IThink_BO_Player::MoveOutOfWall(float a_dt, const Vector3* a_from) {
    IMoveBiPed* mover = GetMover();
    Vector3 position = GetFramePosition(GetPlayerObject());
    Vector3 away(position.x - a_from->x, 0.0f, position.z - a_from->z);
    if (IsZero(away)) {
        away = Vector3(1.0f, 0.0f, 0.0f);
    } else {
        SetUnitLength(away);
    }
    const Vector3& step = away * a_dt * 0.5f;
    mover->MoveBy(&step, true);
}

// 0x8024066C
// Steers it with its computer player
void IThink_BO_Player::SteerWithComputer(float a_dt) {
    IMoveBiPed* mover = GetMover();
    m_computer->Update(a_dt);
    float speed = m_computer->GetSpeed() * GetMaxSpeed();
    m_steering = *m_computer->GetMoveDirection();
    SetUnitLength(m_steering);
    m_steering *= speed;
    if (speed > 0.0f) {
        mover->SetTopSpeed(speed);
        mover->SetTarget(m_computer->GetMoveDirection());
        mover->SetFlags(MOVE_STATE_TO_TARGET);
    } else {
        mover->SetFlags(0);
    }
    unsigned int buttons = m_computer->m_buttons;
    if ((buttons & BO_ComputerPlayer::BUTTON_COLLECT) != 0 ||
        (buttons & BO_ComputerPlayer::BUTTON_RELEASE) != 0) {
        OnPrimaryButton();
    }
    UpdateWindUp(a_dt, (m_computer->m_buttons & BO_ComputerPlayer::BUTTON_DASH) != 0);
}

// 0x8024093C
void IThink_BO_Player::UpdateRunSound(float a_dt) {
    if (m_runSoundName.Length() > 0) {
        float speed = sqrtf(GetVelocity().LengthSquared());
        if (m_state == STATE_NORMAL && speed > m_runSoundMinSpeed) {
            if (m_runSound == 0) {
                m_runSound = GetPlayerObject()->GetOrCreateSound()->Play(m_runSoundName, false, 0.0f);
                if (m_runSound != 0) {
                    m_runSound->SetCallback(ClearSoundCallback, &m_runSound);
                }
            }
            if (m_runSound != 0) {
                float volume = RemapClamped(speed, m_runSoundMinSpeed, m_runSoundMaxSpeed,
                                            m_runSoundMinVolume, m_runSoundMaxVolume);
                float pitch = RemapClamped(speed, m_runSoundMinSpeed, m_runSoundMaxSpeed,
                                           m_runSoundMinPitch, m_runSoundMaxPitch);
                m_runSound->SetVolume(volume);
                m_runSound->SetPitch(pitch);
            }
        } else if (m_runSound != 0) {
            m_runSound->SetCallback(0, 0);
            m_runSound->Stop(0.0f, false);
            m_runSound = 0;
        }
    }
}

// 0x80240BDC
void IThink_BO_Player::UpdateAnimations() {
    if (m_isPlayingOnce) {
        if (!StepAnimToEnd(&m_anims[m_onceAnim], &m_isOnceStarted, 0)) {
            return;
        }
        m_isPlayingOnce = false;
    }
    switch (m_state) {
    case STATE_WIND_UP:
        m_anims[ANIM_WINDUP_DASH_IDLE].m_weight = 1.0f;
        break;
    case STATE_CAPTURED:
        m_anims[ANIM_CAPTURE_IDLE].m_weight = 1.0f;
        break;
    case STATE_CONTAINED:
        if (m_jumpDownStep != JUMP_DOWN_NONE) {
            if (m_jumpDownStep == JUMP_DOWN_LANDING &&
                StepAnimToEnd(&m_anims[ANIM_CONFINEMENT_LAND], &m_isOnceStarted, 0)) {
                m_signal.Send("OnJumpToGroundComplete");
                m_jumpDownStep = JUMP_DOWN_LANDED;
            }
            if (m_anims[ANIM_CONFINEMENT_LAND].m_weight <= 0.0f) {
                m_anims[ANIM_IDLE].m_weight = 1.0f;
            }
        } else {
            m_anims[ANIM_CONFINEMENT_IDLE].m_weight = 1.0f;
        }
        break;
    case STATE_NORMAL:
        UpdateWalkAnimations();
        break;
    default:
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        break;
    }
}

// The animations of standing and moving: the dash's while it dashes, else by how fast it goes
static inline void BlendAnimations(IThink_BO_Player* a_player, IMoveBiPed* a_mover, IAnimate* a_animate) {
    if (a_player->IsDashing()) {
        a_player->m_anims[IThink_BO_Player::ANIM_WINDUP_DASH_RUN].m_weight = 1.0f;
        return;
    }
    float speed = sqrtf(a_mover->GetActualVelocity()->LengthSquared());
    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        a_player->m_anims[IThink_BO_Player::ANIM_TURN].m_weight = 1.0f;
        return;
    }
    if (a_player->m_animController.BlendBySpeed(speed, &a_player->m_anims[IThink_BO_Player::ANIM_IDLE],
                                                &a_player->m_anims[IThink_BO_Player::ANIM_WALK])) {
        if (speed > 0.001f) {
            a_player->m_anims[IThink_BO_Player::ANIM_WALK].m_weight = 1.0f;
            a_player->m_anims[IThink_BO_Player::ANIM_IDLE].m_weight = -1.0f;
            a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (!a_player->m_animController.BlendBySpeed(speed, &a_player->m_anims[IThink_BO_Player::ANIM_WALK],
                                                        &a_player->m_anims[IThink_BO_Player::ANIM_RUN])) {
        if (a_player->m_animController.BlendBySpeed(speed, &a_player->m_anims[IThink_BO_Player::ANIM_RUN], 0)) {
            a_animate->SetMotionSpeed(speed, BONE_SET_RUN);
        }
    }
}

// 0x80240D08
void IThink_BO_Player::UpdateWalkAnimations() {
    IMoveBiPed* mover = GetMover();
    BlendAnimations(this, mover, GetPlayerObject()->m_animate);
}

// 0x80240F74
void IThink_BO_Player::PlayOnce(int a_anim) {
    m_onceAnim = a_anim;
    m_isPlayingOnce = true;
    m_isOnceStarted = false;
}

// 0x80240F8C
// Script: takes control away from the player for the script, or gives it back
int gmfBOSetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(isScripted, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_BO_Player* player = GetPlayerThink(object);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    if (isScripted != 0) {
        player->SetState(IThink_BO_Player::STATE_SCRIPTED, false);
    } else {
        player->SetState(IThink_BO_Player::STATE_NORMAL, false);
    }
    return GM_OK;
}

// 0x80241078
// Script: how many inmates are in the player's trolley (no script calls it)
int gmfBOGetInmateCount(gmThread* a_thread) {
    IThink_BO_Player* player = GetScriptPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_inmates.m_size);
    return GM_OK;
}

// 0x80241144
// Script: lets the player out of the containment pen, invincible for a time (1 s unless given)
int gmfBOPlayerReleaseFromContainment(gmThread* a_thread) {
    IThink_BO_Player* player = GetScriptPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->SetState(IThink_BO_Player::STATE_NORMAL, false);
    float time = 1.0f;
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_FLOAT_PARAM(givenTime, 0);
        time = givenTime;
    }
    player->m_invincibleElapsed = 0.0f;
    player->m_invincibleTime = time;
    return GM_OK;
}

// 0x8024126C
// Script: jumps the player down in the pen, giving what to wait on
int gmfBOJumpToGround(gmThread* a_thread) {
    IThink_BO_Player* player = GetScriptPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->m_jumpDownStep = IThink_BO_Player::JUMP_DOWN_LANDING;
    player->m_isOnceStarted = false;
    a_thread->PushUser(player->m_signal.GetUserObject());
    return GM_OK;
}

// 0x8024135C
void BindBOPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_BO_PlayerLib, ARRAY_SIZE(s_BO_PlayerLib));
}

gmFunctionEntry s_BO_PlayerLib[] = {
    {"BOSetScriptedState", gmfBOSetScriptedState},
    {"BOGetInmateCount", gmfBOGetInmateCount},
    {"BOJumpToGround", gmfBOJumpToGround},
    {"BOPlayerReleaseFromContainment", gmfBOPlayerReleaseFromContainment},
};
