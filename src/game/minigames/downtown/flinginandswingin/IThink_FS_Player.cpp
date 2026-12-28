// Flingin' & Swingin': The players' think part: hanging, respawning, swinging from hold to hold,
// slingshots and freefall, the effects, how computer players pick their targets, and DisableInput.
// The file name is made up (the original's isn't known). IThink_FS_Player (its state table's name)
// and the script part of the gmf name are real; the other names are made up; unknown things keep
// their address names.
#include "game/minigames/downtown/flinginandswingin/IThink_FS_Player.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_PlayerConnection.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHold.h"
#include "game/minigames/downtown/flinginandswingin/FSClimbingHoldManager.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/math/MatrixUtil.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/Zone.h"
#include "engine/math/Origin.h"
#include "engine/world/WaypointGraph.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/physics/Transform.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <stdlib.h>
#include <new>
#include <math.h>
#include "engine/sound/SoundManager.h"
#include "engine/util/Clock.h"
#include "engine/math/MatrixHelpers.h"

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* matrix, int combine);
}

// RwMatrixTag's layout with Vector3 rows, to copy it whole
struct FSFrameMatrix {
    Vector3 GetPosition() const { return m_pos; }

    /* 0x00 */ Vector3 m_right;
    /* 0x0C */ unsigned int m_flags;
    /* 0x10 */ Vector3 m_up;
    /* 0x1C */ unsigned int m_pad1;
    /* 0x20 */ Vector3 m_at;
    /* 0x2C */ unsigned int m_pad2;
    /* 0x30 */ Vector3 m_pos;
    /* 0x3C */ unsigned int m_pad3;
};

inline Vector3::Vector3() {}

// Returns the length it had
static inline float NormalizeWithLength(Vector3* a_vector) {
    float lengthSquared = a_vector->LengthSquared();
    float length = sqrtf(lengthSquared);
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        float scale = 1.0f / length;
        a_vector->x *= scale;
        a_vector->y *= scale;
        a_vector->z *= scale;
    }
    return length;
}

// A zero vector stays zero
static inline Vector3 NormalizedOrZero(const Vector3& a_vector) {
    float lengthSquared = a_vector.LengthSquared();
    float length = sqrtf(lengthSquared);
    Vector3 result = a_vector;
    if (length == 0.0f) {
        result.x = result.y = result.z = 0.0f;
    } else {
        result *= 1.0f / length;
    }
    return result;
}

static inline void MoveMover(IMoveBiPed* a_mover, const Vector3& a_offset) {
    a_mover->MoveBy(&a_offset, false);
}

inline IThink_FS_PlayerConnection* IThink_FS_Player::GetConnection() const {
    GameObject* object = GetObject(m_connection);
    if (object != 0) {
        return static_cast<IThink_FS_PlayerConnection*>(object->m_think);
    }
    return 0;
}

inline IThink_FS_Player* IThink_FS_Player::GetPartner() {
    IThink_FS_PlayerConnection* connection = GetConnection();
    return connection->GetPlayer(connection->GetPlayerIndex(GetFSPlayer()) == 0);
}

inline Vector3 IThink_FS_Player::GetPosition() const {
    const RwMatrixTag* matrix = RwFrameGetLTM(GetFSPlayer()->m_frame);
    return Vector3(matrix->pos.x, matrix->pos.y, matrix->pos.z);
}

inline Vector3 IThink_FS_Player::GetHandPosition() const {
    float height = GetConnectionObject()->m_handHeight;
    return GetPosition() + Vector3(0.0f, height, 0.0f);
}

static inline FSFrameMatrix GetFrameMatrix(RwFrame* a_frame) {
    return *reinterpret_cast<const FSFrameMatrix*>(RwFrameGetLTM(a_frame));
}

static inline Vector3 GetFramePosition(RwFrame* a_frame) {
    return Vector3(GetFrameMatrix(a_frame).GetPosition());
}

inline Vector3 IThink_FS_Player::GetHandPositionFromMatrix() const {
    float height = GetConnectionObject()->m_handHeight;
    return GetFramePosition(GetFSPlayer()->m_frame) + Vector3(0.0f, height, 0.0f);
}

// True once the pair has taken enough new holds in a row (more for a better player)
inline bool IThink_FS_Player::ShouldContemplate() {
    FSPlayer* player = GetFSPlayer();
    IThink_FS_PlayerConnection* connection = GetConnection();
    int min = player->m_minHoldsToContemplate;
    int max = player->m_maxHoldsToContemplate;
    int needed = min + (int)(m_difficulty * ((float)max - (float)min));
    if (connection->m_newHoldCount >= Clamp(needed, min, max)) {
        connection->m_newHoldCount = 0;
        return true;
    }
    return false;
}

// A missed skill roll gives a random, wider window
inline bool IThink_FS_Player::IsLinedUp() {
    IThink_FS_PlayerConnection* connection =
        static_cast<IThink_FS_PlayerConnection*>(GetThinkOf(m_connection));
    float chance = 1.0f;
    if (!GetPartner()->IsPadControlled()) {
        chance = GetCurveValue(CURVE_GRAB_SKILL, true, m_difficulty);
    }
    float angle = connection->GetAngleTo(GameObjectHandle(m_target.m_hold));
    if (RandRange(0.0f, 1.0f) < chance) {
        if (connection->m_angle < angle + 0.1f && connection->m_angle > angle - 0.1f) {
            return true;
        }
    } else {
        float window = RandRange(0.0f, 1.5707964f);
        if (connection->m_angle < angle + window && connection->m_angle > angle - window) {
            return true;
        }
    }
    return false;
}

// 0 if it isn't playing
static inline float GetAnimPhase(const AnimControllerEntry& a_anim) {
    if (a_anim.m_blend != 0) {
        return a_anim.m_blend->GetPhase();
    }
    return 0.0f;
}

static inline ISound* GetSound(GameObject* a_object) {
    return a_object->GetOrCreateSound();
}

inline void IThink_FS_Player::StepReaching(GameObject* a_object) {
    m_animController.BeginUpdate(a_object->m_animate);
    m_anims[ANIM_GRAB].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (GetAnimPhase(m_anims[ANIM_GRAB]) > 0.95f) {
        m_grabState = GRAB_MISSED;
        GetSound(a_object)->Play(m_soundPrefix + "miss_peg", false, 0.0f);
    }
}

inline void IThink_FS_Player::StepMissed(GameObject* a_object) {
    m_animController.BeginUpdate(a_object->m_animate);
    m_anims[ANIM_MISS].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (GetAnimPhase(m_anims[ANIM_MISS]) > 0.95f) {
        m_grabState = GRAB_READY;
    }
}

// The next hold becomes the current one
inline void IThink_FS_Player::TakeNextHold() {
    FSPlayer* player = GetFSPlayer();
    m_previousHold = m_currentHold;
    m_currentHold = m_nextHold;
    m_nextHold.m_value = 0;
    m_isOnSlingshotHold = static_cast<FSClimbingHold*>(LookUpHandle(m_currentHold))->m_isSlingshot;
    GetConnection()->OnGrab(player);
    m_timeSinceGrab = 0.0f;
}

inline void IThink_FS_Player::LetGo() {
    FSPlayer* player = GetFSPlayer();
    m_previousHold = m_currentHold;
    m_currentHold.m_value = 0;
    m_nextHold.m_value = 0;
    GetConnection()->OnLetGo(player);
    m_letGoTimer.Start(1.0f);
    m_timeSinceLetGo = 0.0f;
    m_isOnSlingshotHold = false;
}

// The last state set (0 before the first)
static inline FSMState* GetStateNow(const IThink_FS_Player* a_player) {
    return a_player->m_currentState;
}

// The player's state ("None" before it's in one), asked through GetStateNow
static inline FSMState* GetStateOrNone(IThink_FS_Player* a_player) {
    FSMState* state = GetStateNow(a_player);
    if (state == 0) {
        state = a_player->m_def->FindState("None");
    }
    return state;
}

// 0x8013B844
IThink_FS_Player::IThink_FS_Player() {
    unk56C = 0;
    m_holdTime = 0.0f;
    m_timeSinceGrab = 0.0f;
    m_timeSinceLetGo = 0.0f;
    m_grabState = 0;
    m_hasGoal = false;
    m_hasSentPartner = false;
    m_aimTime = 0.0f;
    m_flingCheckTime = 0.0f;
    m_isFlinging = false;
    m_flingDirection = g_origin;
    m_swingTime = 0.0f;
    m_swingStyle = 0;
    m_isHoldingRespawn = false;
    m_isClimbingUp = false;
    m_isPumping = false;
    m_isInputDisabled = false;
    m_fallSound = 0;
    m_hasPlayedSwingSound = false;
    m_hasPlayedLeftSound = false;
    m_isOnSlingshotHold = false;
    m_holdManager.m_value = 0;
    m_connection.m_value = 0;
    m_previousHold.m_value = 0;
    m_currentHold.m_value = 0;
    m_nextHold.m_value = 0;
    m_swoosh.m_value = 0;
    m_brakeEffect.m_value = 0;
    m_swish.m_value = 0;
    m_shadow.m_value = 0;
    m_partnerHold.m_value = 0;
    m_aimedHold.m_value = 0;
    m_cursor.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    bool made = !(def = table->FindDef("IThink_FS_Player"));
    if (made) {
        def = table->CreateDef("IThink_FS_Player", 0);
        typedef IThink_FS_Player Self;
        typedef FSMBegin Begin;
        typedef FSMStep Step;
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState("Frozen",
                      new FSMState("Frozen", (Begin)&Self::EnterFrozen,
                                   0, (Step)&Self::StepFrozen));
        def->AddState("HangNoAction",
                      new FSMState("HangNoAction", (Begin)&Self::EnterHangNoAction,
                                   0, (Step)&Self::StepHangNoAction));
        def->AddState("AnchorRespawn",
                      new FSMState("AnchorRespawn", (Begin)&Self::EnterAnchorRespawn,
                                   0, (Step)&Self::StepAnchorRespawn));
        def->AddState("AnchorHoldWaiting",
                      new FSMState("AnchorHoldWaiting", (Begin)&Self::EnterAnchorHoldWaiting,
                                   0, (Step)&Self::StepAnchorHoldWaiting));
        def->AddState("AnchorHoldContemplatingNextTarget",
                      new FSMState("AnchorHoldContemplatingNextTarget",
                                   (Begin)&Self::EnterAnchorHoldContemplatingNextTarget, 0,
                                   (Step)&Self::StepAnchorHoldContemplatingNextTarget));
        def->AddState("AnchorHold",
                      new FSMState("AnchorHold", (Begin)&Self::EnterAnchorHold,
                                   (Begin)&Self::LeaveAnchorHold,
                                   (Step)&Self::StepAnchorHold));
        def->AddState("Swinging",
                      new FSMState("Swinging", (Begin)&Self::EnterSwinging,
                                   (Begin)&Self::LeaveSwinging,
                                   (Step)&Self::StepSwinging));
        def->AddState("Freefall",
                      new FSMState("Freefall", (Begin)&Self::EnterFreefall,
                                   (Begin)&Self::LeaveFreefall,
                                   (Step)&Self::StepFreefall));
        def->AddState("Slingshot",
                      new FSMState("Slingshot", (Begin)&Self::EnterSlingshot,
                                   (Begin)&Self::LeaveSlingshot,
                                   (Step)&Self::StepSlingshot));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x8013C448
IThink_FS_Player::~IThink_FS_Player() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThink_FS_Player");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThink_FS_Player");
    }
}

// 0x8013C56C
IThink* CreateIThink_FS_Player(GameObject* a_object, IThinkPlayerData* a_data) {
    IThink_FS_Player* think = (IThink_FS_Player*)MemAlloc(sizeof(IThink_FS_Player), 0);
    new (think) IThink_FS_Player;
    think->SetOwner(a_object);
    think->SetUp(a_data, true);
    think->IThink::m_updateFlags = UPDATE_BY_OWNER;
    BindFSPlayerLib(g_scriptMachine);
    return think;
}

// 0x8013C5FC
void IThink_FS_Player::Release() {
    this->~IThink_FS_Player();
    MemFree(this);
}

// 0x8013C640
void IThink_FS_Player::Update(float a_dt) {
    FSPlayer* player = GetFSPlayer();
    m_timeSinceGrab += a_dt;
    m_timeSinceLetGo += a_dt;
    m_letGoTimer.m_elapsed += a_dt;
    MoveTo(GetConnectionThink()->GetEndPosition(player->m_connectionIndex));
    UpdateSwingEffects();
    UpdateSwish();
    UpdateShadow();
    FSM::StepState(a_dt);
    UpdateEffects(a_dt);
}

// 0x8013C708
// Also turns the object round
bool IThink_FS_Player::Activate() {
    FSPlayer* player = GetFSPlayer();
    IThinkPlayer::Activate();
    m_connection = player->m_world->FindObject(player->m_connectionName.CStr());
    m_holdManager = player->m_world->FindObject(player->m_managerName.CStr());
    GetConnectionThink()->SetPlayer(player->m_connectionIndex, player);
    RwMatrixTag turn = g_identityMatrix;
    SetIdentity(&turn);
    float sine = sin(3.1415927f);
    float cosine = cos(3.1415927f);
    turn.at.x = sine;
    turn.right.x = cosine;
    turn.at.z = cosine;
    turn.right.z = -sine;
    turn.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(player->m_frame, &turn, 0);
    CreateSwingEffects();
    CreateSwish();
    CreateShadow();
    CreateCursor();
    static_cast<IMoveBiPed*>(player->m_move)->SetGravityEnabled(false);
    return true;
}

// 0x8013C8E0
void IThink_FS_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x8013C900
void IThink_FS_Player::NameAnimations() {
    m_anims[ANIM_HANG].m_flags = ANIM_CYCLE;
    m_anims[ANIM_HANG].m_name = "Hang";
    m_anims[ANIM_FALL].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FALL].m_name = "Fall";
    m_anims[ANIM_SWING_LEFT].m_flags = ANIM_CYCLE;
    m_anims[ANIM_SWING_LEFT].m_name = "SwingLeft";
    m_anims[ANIM_SWING_RIGHT].m_flags = ANIM_CYCLE;
    m_anims[ANIM_SWING_RIGHT].m_name = "SwingRight";
    m_anims[ANIM_SWING_IDLE_LEFT].m_flags = ANIM_CYCLE;
    m_anims[ANIM_SWING_IDLE_LEFT].m_name = "SwingIdleLeft";
    m_anims[ANIM_SWING_IDLE_RIGHT].m_flags = ANIM_CYCLE;
    m_anims[ANIM_SWING_IDLE_RIGHT].m_name = "SwingIdleRight";
    m_anims[ANIM_GRAB].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_GRAB].m_name = "ClimbingHoldGrab";
    m_anims[ANIM_GRAB].m_blendOutTime = 0.1f;
    m_anims[ANIM_MISS].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_MISS].m_name = "ClimbingHoldMiss";
    m_anims[ANIM_MISS].m_blendOutTime = 0.1f;
    m_anims[ANIM_HOLD_HANG].m_flags = ANIM_CYCLE;
    m_anims[ANIM_HOLD_HANG].m_name = "ClimbingHoldHang";
}

// 0x8013CA34
void IThink_FS_Player::SetState(const String& a_name, bool a_keepIfCurrent, float a_delay) {
    FSM::SetState(a_name, a_keepIfCurrent, a_delay);
    CallScript("On" + a_name, 0, 0, true);
}

// 0x8013CAAC
void IThink_FS_Player::CallScript(const String& a_name, GameObject* a_first,
                                  GameObject* a_second, bool a_isDelayed) {
    IScript* script = GetFSPlayer()->m_script;
    if (gmCallScript::BeginObject(a_name.CStr(), &script->m_table,
                                  script->GetUserObject(), a_isDelayed)) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)GetFSPlayer();
        gmCallScript::End();
    }
}

// 0x8013CD90
IThink_FS_PlayerConnection* IThink_FS_Player::GetConnectionThink() {
    GameObject* object = LookUpHandle(m_connection);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThink_FS_PlayerConnection*>(object->m_think);
}

// 0x8013CDDC
GameObject* IThink_FS_Player::GetHoldObject(int a_which) {
    if (a_which == HOLD_PREVIOUS) {
        return LookUpHandle(m_previousHold);
    } else if (a_which == HOLD_CURRENT) {
        return LookUpHandle(m_currentHold);
    } else if (a_which == HOLD_NEXT) {
        return LookUpHandle(m_nextHold);
    }
    return 0;
}

// 0x8013CEA4
IThink_FS_ClimbingHold* IThink_FS_Player::GetHold(int a_which) {
#if AVOID_UB
    GameObject* object = 0;  // for a value that's none of the three
#else
    GameObject* object;
#endif
    if (a_which == HOLD_PREVIOUS) {
        object = LookUpHandle(m_previousHold);
    } else if (a_which == HOLD_CURRENT) {
        object = LookUpHandle(m_currentHold);
    } else if (a_which == HOLD_NEXT) {
        object = LookUpHandle(m_nextHold);
    }
    if (object != 0) {
        return static_cast<IThink_FS_ClimbingHold*>(object->m_think);
    }
    return 0;
}

// 0x8013CF78
bool IThink_FS_Player::IsHolding() {
    return m_currentHold.m_value != 0;
}

// 0x8013CF8C
// Moves the player to its end of the connection
void IThink_FS_Player::MoveTo(const Vector3& a_position) {
    FSPlayer* player = GetFSPlayer();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(player->m_move);
    MoveMover(mover, a_position - Vector3(player->m_frame->modelling.pos));
}

// 0x8013CFFC
void IThink_FS_Player::Respawn() {
    const GameObjectHandle& current = m_currentHold;
    if (current.m_value != 0) {
        m_previousHold = current;
    }
    m_currentHold.m_value = 0;
    m_nextHold.m_value = 0;
    m_target.m_hold.m_value = 0;
    m_goal.m_hold.m_value = 0;
    m_hasGoal = false;
    IThink_FS_Player* partner = GetPartner();
    partner->m_target.m_hold.m_value = 0;
    partner->m_goal.m_hold.m_value = 0;
    partner->m_hasGoal = false;
}

// 0x8013D0B0
void IThink_FS_Player::SetInputDisabled(bool a_disabled) {
    m_isInputDisabled = a_disabled;
}

// 0x8013D0B8
bool IThink_FS_Player::IsOnSlingshotHold() {
    return m_isOnSlingshotHold;
}

// 0x8013D0C0
// The swoosh and the brake effect
void IThink_FS_Player::CreateSwingEffects() {
    FSPlayer* player = GetFSPlayer();
    m_swoosh = player->m_world->CreateObject(player->m_swooshName, 0, player->m_zones[0]->m_data->m_name, true);
    m_brakeEffect =
        player->m_world->CreateObject(player->m_brakeEffectName, 0, player->m_zones[0]->m_data->m_name, true);
}

static inline IThink_FS_ClimbingHold* GetHoldOf(const GameObjectHandle& a_handle) {
    return static_cast<IThink_FS_ClimbingHold*>(IThink_FS_Player::GetThinkOf(a_handle));
}

// Like GetHoldOf, with GetObject
static inline IThink_FS_ClimbingHold* GetHoldAt(const GameObjectHandle& a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        return static_cast<IThink_FS_ClimbingHold*>(object->m_think);
    }
    return 0;
}

static inline float GetAngle(const IThink_FS_PlayerConnection* a_connection) {
    return a_connection->m_angle;
}

static inline Vector3 GetVelocity(IThink_FS_PlayerConnection* a_connection) {
    return a_connection->m_velocity;
}

static float GetSpeed(IThink_FS_PlayerConnection* a_connection) {
    return sqrtf(GetVelocity(a_connection).LengthSquared());
}

// 0x8013D164
// While swinging: shows the swoosh, tinted by speed, or the brake effect once braking has lasted
void IThink_FS_Player::UpdateSwingEffects() {
    FSPlayer* player = GetFSPlayer();
    GameObject* swoosh = LookUpHandle(m_swoosh);
    GameObject* brake = LookUpHandle(m_brakeEffect);
    if (IsState(GetStateOrNone(this), "Swinging")) {
        IThink_FS_PlayerConnection* connection = GetConnection();
        RwMatrixTag matrix;
        SetIdentity(&matrix);
        if (connection->m_swingSpeed > 0.0f) {
            TurnAboutY(matrix, 3.1415927f);
            TurnAboutZ(matrix, -GetAngle(connection));
        } else {
            TurnAboutZ(matrix, GetAngle(connection));
        }
        Vector3 position = connection->GetEndPosition(connection->GetPlayerIndex(player));
        matrix.pos.x = position.x;
        matrix.pos.y = position.y;
        matrix.pos.z = position.z;
        if (!connection->m_isBraking || (connection->m_isBraking && connection->m_brakeTime < 0.5f)) {
            static_cast<IPfx*>(brake->m_render)->SetEmitting(false);
            unsigned char rgba[4];
            rgba[0] = player->m_trailRed;
            rgba[1] = player->m_trailGreen;
            rgba[2] = player->m_trailBlue;
            rgba[3] = (unsigned char)(255.0f * Clamp(fabsf(connection->m_swingSpeed) / 6.0f, 0.0f, 1.0f));
            swoosh->m_render->Enable(true);
            swoosh->m_render->SetTint(true, rgba);
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(swoosh->m_frame, &matrix, 0);
            return;
        }
        swoosh->m_render->Enable(false);
        static_cast<IPfx*>(brake->m_render)->SetEmitting(true);
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(brake->m_frame, &matrix, 0);
        return;
    }
    swoosh->m_render->Enable(false);
    static_cast<IPfx*>(brake->m_render)->SetEmitting(false);
}

// 0x8013D620
void IThink_FS_Player::CreateSwish() {
    FSPlayer* player = GetFSPlayer();
    m_swish = player->m_world->CreateObject(player->m_swishName.CStr(), 0, player->m_zones[0]->m_data->m_name, true);
}

// The angle from straight down
static inline float GetAngleFromDown(const Vector3& a_direction) {
    return atan2(a_direction.x, -a_direction.y);
}

// 0x8013D684
// While falling or slung: turns, stretches and tints the swish by the velocity
void IThink_FS_Player::UpdateSwish() {
    FSPlayer* player = GetFSPlayer();
    GameObject* swish = LookUpHandle(m_swish);
    if (IsState(GetStateOrNone(this), "Freefall") ||
        IsState(GetStateOrNone(this), "Slingshot")) {
        IThink_FS_PlayerConnection* connection = GetConnection();
        RwMatrixTag matrix;
        SetIdentity(&matrix);
        float angle = 1.5707964f - GetAngleFromDown(GetVelocity(connection));
        TurnAboutY(matrix, 3.1415927f);
        TurnAboutZ(matrix, angle);
        const RwMatrixTag* ltm = RwFrameGetLTM(GetFSPlayer()->m_frame);
        Vector3 position(ltm->pos);
        matrix.pos.x = position.x;
        matrix.pos.y = position.y;
        matrix.pos.z = position.z;
        float ratio = Clamp(GetSpeed(connection) / 30.0f, 0.0f, 1.0f);
        float stretch = Clamp(2.5f * ratio + 0.1f, 0.1f, 2.5f);
        ScaleAxes(matrix, stretch, 1.0f, 1.0f);
        unsigned char rgba[4];
        rgba[0] = player->m_trailRed;
        rgba[1] = player->m_trailGreen;
        rgba[2] = player->m_trailBlue;
        rgba[3] = (unsigned char)(255.0f * Clamp(GetSpeed(connection) / 16.0f, 0.0f, 1.0f));
        swish->m_render->Enable(true);
        swish->m_render->SetTint(true, rgba);
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(swish->m_frame, &matrix, 0);
    } else {
        swish->m_render->Enable(false);
    }
}

// 0x8013DD5C
void IThink_FS_Player::CreateShadow() {
    FSPlayer* player = GetFSPlayer();
    m_shadow = player->m_world->CreateObject(player->m_shadowName.CStr(), 0, player->m_zones[0]->m_data->m_name, true);
}

// 0x8013DDC0
// The shadow shows while the player is in front of the building
void IThink_FS_Player::UpdateShadow() {
    FSPlayer* const player = GetFSPlayer();
    GameObject* self = player;  // a second copy of the pointer, as in the original
    GameObject* const shadow = LookUpHandle(m_shadow);
    IThink_FS_PlayerConnection* connection =
        static_cast<IThink_FS_PlayerConnection*>(GetThinkOf(m_connection));
    const RwMatrixTag* ltm = RwFrameGetLTM(player->m_frame);
    Vector3 position(ltm->pos);
    Vector3 topLeft = connection->GetBoundsTopLeft();
    Vector3 bottomRight = connection->GetBoundsBottomRight();
    if (position.x > topLeft.x && position.x < bottomRight.x &&
        position.y > bottomRight.y && position.y < topLeft.y) {
        shadow->m_render->Enable(true);
        RwMatrixTag matrix;
        SetIdentity(&matrix);
        Vector3 endPosition = connection->GetEndPosition(connection->GetPlayerIndex(self));
        matrix.pos.x = endPosition.x;
        matrix.pos.y = endPosition.y;
        matrix.pos.z = endPosition.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(shadow->m_frame, &matrix, 0);
        return;
    }
    shadow->m_render->Enable(false);
}

// 0x8013DFC8
// A computer pair goes one hold at a time along the shortest way to a goal. With a pad's player as
// partner, a computer player keeps going the way it has been.
GameObjectHandle IThink_FS_Player::PickNextTarget() {
    FSPlayer* player = GetFSPlayer();
    IThink_FS_Player* partner = GetPartner();
    IThink_FS_ClimbingHold* partnerHold = GetHoldAt(partner->m_currentHold);
    FSClimbingHoldManager* holds = GetHoldManager();
    if (!GetPartner()->IsPadControlled()) {
        WaypointPath path;
        path.m_from = partnerHold->GetWaypoint();
        if (HasGoal() || partner->HasGoal()) {
            if (HasGoal()) {
                path.m_to = static_cast<IThink_FS_ClimbingHold*>(GetThinkOf(m_goal.m_hold))->GetWaypoint();
            } else if (partner->HasGoal()) {
                path.m_to = static_cast<IThink_FS_ClimbingHold*>(GetThinkOf(partner->m_goal.m_hold))->GetWaypoint();
            }
            player->m_world->m_waypoints->QueuePath(&path, true);
            if (path.m_path->m_size >= 2) {
                GameObjectHandle next = holds->FindByWaypoint(path.m_path->m_data[1]);
                player->m_world->m_waypoints->FreePath(&path);
                return next;
            }
            partner->m_hasGoal = false;
        }
        GameObjectHandle goal = PickGoal();
        if (goal.m_value == 0) {
            return GameObjectHandle();
        }
        m_goal.m_hold = GameObjectHandle(goal);
        m_hasGoal = true;
        path.m_to = static_cast<IThink_FS_ClimbingHold*>(LookUpHandle(goal)->m_think)
                         ->GetWaypoint();
        player->m_world->m_waypoints->QueuePath(&path, true);
        if (path.m_path->m_size < 2) {
            player->m_world->m_waypoints->FreePath(&path);
            return GameObjectHandle();
        }
        GameObjectHandle next = holds->FindByWaypoint(path.m_path->m_data[1]);
        player->m_world->m_waypoints->FreePath(&path);
        return next;
    }
    Vector3 heldPosition = partnerHold->GetPosition();
    Vector3 direction;
    IThink_FS_ClimbingHold* previous = GetHoldOf(m_previousHold);
    if (previous != 0 && previous != partnerHold) {
        direction = heldPosition - previous->GetPosition();
        NormalizeWithLength(&direction);
    } else {
        direction = Vector3(0.0f, 1.0f, 0.0f);
    }
    return holds->PickByDirection(partnerHold->GetHold(), heldPosition, direction, true, false,
                                  GetConnection()->GetLength());
}

// 0x8013E61C
// A hold beside or above the partner, else one of the free holds nearest to it
GameObjectHandle IThink_FS_Player::PickGoal() {
    IThink_FS_ClimbingHold* partnerHold = GetHoldOf(GetPartner()->m_currentHold);
    FSClimbingHoldManager* holds = GetHoldManager();
    GameObjectHandle around[AROUND_COUNT];
    holds->FindHoldsAround(partnerHold->GetHold(), around,
                           static_cast<IThink_FS_PlayerConnection*>(GetThinkOf(m_connection))->GetLength());
    if (around[AROUND_LEFT].m_value != 0) {
        return around[AROUND_LEFT];
    }
    if (around[AROUND_RIGHT].m_value != 0) {
        return around[AROUND_RIGHT];
    }
    if (around[AROUND_UP_LEFT].m_value != 0) {
        return around[AROUND_UP_LEFT];
    }
    if (around[AROUND_UP_RIGHT].m_value != 0) {
        return around[AROUND_UP_RIGHT];
    }
    float fraction = RandRange(0.0f, 0.05f);
    GameObjectHandle found = holds->PickByDistance(partnerHold->GetHold(), partnerHold->GetPosition(), true,
                                                   false, fraction, 0.0f);
    return found;
}

// 0x8013E88C
bool IThink_FS_Player::HasGoal() {
    return m_hasGoal;
}

// 0x8013E894
void IThink_FS_Player::CreateCursor() {
    FSPlayer* player = GetFSPlayer();
    m_cursor = player->m_world->CreateObject(player->m_cursorName.CStr(), 0, player->m_zones[0]->m_data->m_name, true);
}

static inline void MoveToPosition(GameObject* a_object, const Vector3& a_position) {
    RwMatrixTag matrix = a_object->GetMatrix();
    matrix.pos.x = a_position.x;
    matrix.pos.y = a_position.y;
    matrix.pos.z = a_position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, &matrix, 0);
}

static inline void ShowCursorAt(GameObject* a_cursor, GameObject* a_hold) {
    MoveToPosition(a_cursor, Vector3(a_hold->m_frame->modelling.pos));
    a_cursor->m_render->Enable(true);
}

static inline bool IsOther(const GameObjectHandle& a_first, const GameObjectHandle& a_second) {
    return a_first.m_value != a_second.m_value;
}

// 0x8013E8F8
// The hold the stick points at gets the partner's cursor; held long enough, the partner goes for it
void IThink_FS_Player::AimPartner(const Vector2f& a_aim, float a_dt) {
    IThink_FS_PlayerConnection* connection = GetConnection();
    IThink_FS_Player* partner = GetPartner();
    if (connection->IsStickPushed(a_aim)) {
        Vector3 direction(a_aim.x, a_aim.y, 0.0f);
        NormalizeWithLength(&direction);
        FSClimbingHoldManager* holds = GetHoldManager();
        GameObject* currentHold = GetObject(m_currentHold);
        IThink_FS_ClimbingHold* current = GetHoldOf(m_currentHold);
        const GameObjectHandle picked = holds->PickByDirection(currentHold, current->GetPosition(), direction,
                                                               false, false, connection->GetLength());
        if (picked.m_value != 0) {
            m_aimTime += a_dt;
            if (partner->m_currentHold.m_value != 0) {
                m_hasSentPartner = false;
                if (IsOther(picked, LookUpHandle(partner->m_currentHold)) &&
                    picked.m_value != m_aimedHold.m_value) {
                    m_aimTime = 0.0f;
                    m_aimedHold = picked;
                    ShowCursorAt(LookUpHandle(partner->m_cursor), LookUpHandle(picked));
                }
                if (m_aimedHold.m_value != 0 && m_aimTime > 0.5f) {
                    if (IsOther(m_aimedHold, LookUpHandle(partner->m_currentHold))) {
                        partner->SetTarget(GameObjectHandle(m_aimedHold));
                        partner->LetGo();
                        m_aimTime = 0.0f;
                        m_aimedHold.m_value = 0;
                        m_hasSentPartner = true;
                    }
                }
            } else if (IsState(GetStateOrNone(partner), "Swinging") && m_hasSentPartner &&
                       partner->m_target.m_hold.m_value != picked.m_value && m_aimTime > 0.2f) {
                ShowCursorAt(LookUpHandle(partner->m_cursor), LookUpHandle(picked));
                partner->SetTarget(GameObjectHandle(picked));
            }
        }
    } else {
        m_aimTime = 0.0f;
        m_aimedHold.m_value = 0;
        if (partner->m_currentHold.m_value != 0) {
            GameObject* cursor = LookUpHandle(partner->m_cursor);
            cursor->m_render->Enable(false);
        }
    }
}

static inline float GetSwingSpeed(const IThink_FS_PlayerConnection* a_connection) {
    return a_connection->m_swingSpeed;
}

// Between two unit vectors
static inline float GetAngleBetween(const Vector3& a_from, const Vector3& a_to) {
#if AVOID_UB
    return acos(Clamp(Dot(a_from, a_to), -1.0f, 1.0f));  // rounding can put it just past 1
#else
    return acos(Dot(a_from, a_to));
#endif
}

// z first, as the original works it out
static inline void SubtractZFirst(Vector3& a_result, const Vector3& a_left, const Vector3& a_right) {
    a_result.z = a_left.z - a_right.z;
    a_result.y = a_left.y - a_right.y;
    a_result.x = a_left.x - a_right.x;
}

// 0x8013F0C8
// A computer player aims for a while, then swings until direction and speed fit its goal
bool IThink_FS_Player::ShouldFling(float a_dt) {
    if (IsState(this->GetPreviousState(), "AnchorRespawn") ||
        IsState(this->GetPreviousState(), "HangNoAction")) {
        return false;
    }
    IThink_FS_PlayerConnection* connection = GetConnection();
    IThink_FS_Player* partner = GetPartner();
    float swingSpeed = GetSwingSpeed(connection);
    const GameObjectHandle* goal = 0;
    if (m_hasGoal) {
        goal = &m_goal.m_hold;
    } else if (partner->m_hasGoal) {
        goal = &partner->m_goal.m_hold;
    }
    if (goal != 0 && IsObjectAlive(*goal)) {
        Vector3 toGoal;
        SubtractZFirst(toGoal, static_cast<IThink_FS_ClimbingHold*>(GetThinkOf(*goal))->GetPosition(),
                       GetHandPositionFromMatrix());
        if (!m_isFlinging) {
            if (sqrtf(toGoal.LengthSquared()) > 6.0f && toGoal.y > -1.0f && connection->IsFlingWaitOver()) {
                m_flingCheckTime += a_dt;
                if (m_flingCheckTime > 0.2f) {
                    float chance = GetCurveValue(CURVE_FLING, true, m_difficulty);
                    if (RandRange(0.0f, 1.0f) < chance) {
                        m_flingDirection = toGoal;
                        m_isFlinging = true;
                    }
                    m_flingCheckTime = 0.0f;
                }
            }
        } else {
            Vector3 direction(m_flingDirection);
            float length = NormalizeWithLength(&direction);
            float angle = GetAngleBetween(direction, connection->GetDirection());
            float minSpeed = Clamp(0.25f * length, 0.0f, 5.0f);
            if (angle > 0.3f && angle < 0.5f &&
                ((direction.x > 0.0f && swingSpeed > minSpeed) || (direction.x < 0.0f && swingSpeed < -minSpeed))) {
                m_isFlinging = false;
                connection->RestartFlingWait();
                return true;
            }
        }
    }
    return false;
}

// 0x8013F820
void IThink_FS_Player::EnterFrozen() {
}

// 0x8013F824
void IThink_FS_Player::StepFrozen(float a_dt) {
}

// 0x8013F828
void IThink_FS_Player::EnterHangNoAction() {
}

// 0x8013F82C
void IThink_FS_Player::StepHangNoAction(float a_dt) {
    m_animController.BeginUpdate(GetFSPlayer()->m_animate);
    m_anims[ANIM_HANG].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x8013F874
void IThink_FS_Player::EnterAnchorRespawn() {
    m_isClimbingUp = false;
    m_isHoldingRespawn = false;
}

// 0x8013F884
// Once the button has been held long enough, grabs the nearest hold
void IThink_FS_Player::StepAnchorRespawn(float a_dt) {
    FSPlayer* player = GetFSPlayer();
    if (!m_isClimbingUp) {
        m_respawnTimer.m_elapsed += a_dt;
        if (!m_isHoldingRespawn) {
            if (IsPadControlled()) {
                Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
                if (pad != 0 && !m_isInputDisabled) {
                    if (pad->IsHeld(ACTION_GRAB)) {
                        m_respawnTimer.Start(GetConnectionObject()->m_respawnHoldTime);
                        m_isHoldingRespawn = true;
                    }
                }
            } else if (!m_isInputDisabled) {
                m_respawnTimer.Start(GetConnectionObject()->m_respawnHoldTime);
                m_isHoldingRespawn = true;
            }
        } else if (m_isHoldingRespawn) {
            if (IsPadControlled()) {
                Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
                if (pad != 0 && !m_isInputDisabled) {
                    if (!pad->IsHeld(ACTION_GRAB)) {
                        m_isHoldingRespawn = false;
                    }
                }
            }
            if (m_respawnTimer.IsDone()) {
                m_isClimbingUp = true;
            }
        }
        m_animController.BeginUpdate(player->m_animate);
        m_anims[ANIM_HANG].m_weight = 1.0f;
        m_animController.EndUpdate();
        return;
    }
    m_animController.BeginUpdate(player->m_animate);
    m_anims[ANIM_GRAB].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (GetAnimPhase(m_anims[ANIM_GRAB]) > 0.95f) {
        m_nextHold = LookUpHandle(GetHoldManager()->PickByDistance(GameObjectHandle(), GetHandPositionFromMatrix(),
                                                                   false, false, 0.0f, 0.0f));
        SetState("AnchorHold", true, 0.0f);
    }
}

// 0x8013FD2C
void IThink_FS_Player::EnterAnchorHoldWaiting() {
    FSPlayer* player = GetFSPlayer();
    GetConnection()->SwingToTarget(player);
}

// 0x8013FD94
void IThink_FS_Player::StepAnchorHoldWaiting(float a_dt) {
    FSPlayer* player = GetFSPlayer();
    IThink_FS_PlayerConnection* connection = GetConnection();
    if (connection->IsAtTargetAngle()) {
        if (!IsPadControlled() && !GetPartner()->IsPadControlled() && ShouldContemplate()) {
            SetState("AnchorHoldContemplatingNextTarget", true, 0.0f);
            return;
        }
        SetState("AnchorHold", true, 0.0f);
        return;
    }
    m_animController.BeginUpdate(player->m_animate);
    m_anims[ANIM_HOLD_HANG].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x8014003C
void IThink_FS_Player::EnterAnchorHoldContemplatingNextTarget() {
    FSPlayer* player = GetFSPlayer();
    if (m_nextHold.m_value != 0) {
        TakeNextHold();
    }
    m_contemplateTimer.Start(RandRange(player->m_minContemplateTime, player->m_maxContemplateTime));
}

// 0x8014017C
// After thinking, it takes the hold and makes the partner let go
void IThink_FS_Player::StepAnchorHoldContemplatingNextTarget(float a_dt) {
    FSPlayer* player = GetFSPlayer();
    m_contemplateTimer.m_elapsed += a_dt;
    if (m_contemplateTimer.IsDone()) {
        SetState("AnchorHold", true, 0.0f);
        GetPartner()->LetGo();
    }
    m_animController.BeginUpdate(player->m_animate);
    m_anims[ANIM_HOLD_HANG].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80140318
void IThink_FS_Player::EnterAnchorHold() {
    if (m_nextHold.m_value != 0) {
        TakeNextHold();
    }
    if (!GetPartner()->IsPadControlled()) {
        if (!IsPadControlled()) {
            m_flingCheckTime = 0.0f;
            m_isFlinging = false;
            m_flingDirection = g_origin;
        } else {
            m_hasSentPartner = false;
            m_aimTime = 0.0f;
            m_aimedHold.m_value = 0;
        }
    }
    if (GetPartner()->m_currentHold.m_value != 0) {
        m_partnerHold = LookUpHandle(GetPartner()->m_currentHold);
    }
    if (m_isOnSlingshotHold) {
        if (GetPartner()->m_currentHold.m_value != 0 || GetPartner()->m_nextHold.m_value != 0) {
            GetPartner()->LetGo();
        }
    }
    m_holdTime = 0.0f;
}

// 0x801407AC
void IThink_FS_Player::LeaveAnchorHold() {
    FSPlayer* player = GetFSPlayer();
    m_partnerHold.m_value = 0;
    player->GetOrCreateSound()->Play(m_soundPrefix + "let_go", false, 0.0f);
    if (IsPadControlled()) {
        if (!GetPartner()->IsPadControlled()) {
            GameObject* cursor = LookUpHandle(GetPartner()->m_cursor);
            cursor->m_render->Enable(false);
        }
    }
}

// 0x80140968
// The pad's player lets go with the button and aims a computer partner with the stick; a computer player
// player lets go when its partner has moved on, or to fling the pair. Also runs the slingshot.
void IThink_FS_Player::StepAnchorHold(float a_dt) {
    FSPlayer* player = GetFSPlayer();
    Gamepad* pad = IsPadControlled() ? g_input->GetPad(m_padIndex, INPUT_GAME) : 0;
    m_holdTime += a_dt;
    if (m_isOnSlingshotHold && GetPartner()->m_currentHold.m_value == 0) {
        if (!GetConnection()->IsSlingshotStarted()) {
            GetConnection()->StartSlingshot(GetConnection()->GetPlayerIndex(player));
            static_cast<IThink_FS_ClimbingHold*>(GetThinkOf(m_currentHold))->StartSlingshotLoad();
        } else if (static_cast<IThink_FS_ClimbingHold*>(GetThinkOf(m_currentHold))->IsSlingshotLoaded() &&
                   GetConnection()->IsHangingStraight()) {
            static_cast<IThink_FS_ClimbingHold*>(GetThinkOf(m_currentHold))->StartSlingshotRelease();
            LetGo();
        }
    }
    if (IsPadControlled()) {
        if (pad != 0 && !m_isInputDisabled) {
            if (!pad->IsHeld(ACTION_GRAB)) {
                LetGo();
                return;
            }
            if (!GetPartner()->IsPadControlled()) {
                Vector2f aim;
                aim.x = pad->GetAxis(0) / 127.0f;
                aim.y = -(float)pad->GetAxis(1) / 127.0f;
                AimPartner(aim, a_dt);
            }
        }
    } else if (!m_isInputDisabled) {
        IThink_FS_Player* partner = GetPartner();
        if (partner->m_currentHold.m_value == 0) {
            m_partnerHold.m_value = 0;
        }
        if (!GetPartner()->IsPadControlled() && ShouldFling(a_dt)) {
            LetGo();
            return;
        }
        if (IsNotState(GetStateOrNone(partner), "AnchorHoldContemplatingNextTarget") &&
            partner->m_currentHold.m_value != 0) {
            GameObjectHandle current(LookUpHandle(partner->m_currentHold));
            if (m_partnerHold.m_value != current.m_value) {
                LetGo();
                return;
            }
        }
    }
    m_animController.BeginUpdate(player->m_animate);
    m_anims[ANIM_HOLD_HANG].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x801411C4
void IThink_FS_Player::EnterSwinging() {
    m_grabState = GRAB_READY;
    if (!IsPadControlled()) {
        if (!IsObjectAlive(m_target.m_hold)) {
            m_target.m_hold = PickNextTarget();
        }
    }
    m_swingTime = 0.0f;
}

// 0x80141284
void IThink_FS_Player::LeaveSwinging() {
    m_target.m_hold.m_value = 0;
}

static inline bool IsPartnerPadControlled(IThink_FS_Player* a_player) {
    return a_player->GetPartner()->IsPadControlled();
}

// 0x80141290
// Swings by the stick (or a computer player's), plays the swing sounds and animations, and reaches for
// the next hold
void IThink_FS_Player::StepSwinging(float a_dt) {
    FSPlayer* const player = GetFSPlayer();
    IThink_FS_PlayerConnection* connection =
        static_cast<IThink_FS_PlayerConnection*>(GetThinkOf(m_connection));
    IThink_FS_Player* partner = GetPartner();
    Gamepad* pad = IsPadControlled() ? g_input->GetPad(m_padIndex, INPUT_GAME) : 0;
    Vector2f stick = g_zeroVector2f;
    if (!m_isInputDisabled) {
        if (IsPadControlled()) {
            if (pad != 0) {
                stick.x = pad->GetAxis(0) / 127.0f;
                stick.y = pad->GetAxis(1) / 127.0f;
                if (0.0f != stick.x || 0.0f != stick.y) {
                    connection->SetStick(stick);
                }
                // B or X makes a computer partner let go
                if (!IsPartnerPadControlled(this) && IsState(GetStateOrNone(partner), "AnchorHold") &&
                    (pad->JustPressed(ACTION_DROP_PARTNER_B) || pad->JustPressed(ACTION_DROP_PARTNER_X))) {
                    GetPartner()->LetGo();
                    return;
                }
            }
        } else if (IsObjectAlive(m_target.m_hold)) {
            float angle = connection->m_angle;
            m_swingTime += a_dt;
            int style = SWING_PUMP;
            if (!IsPartnerPadControlled(this) && m_swingTime < 4.0f && !m_isFlinging) {
                if (connection->m_hasTurned) {
                    // The (float) is needed to match
                    if ((float)(RandRange(0.0f, 1.0f) < GetCurveValue(CURVE_SWING_SKILL, true, m_difficulty))) {
                        m_swingStyle = SWING_PUMP;
                    } else {
                        switch (rand() % 2) {
                        case 0:
                            m_swingStyle = SWING_RANDOM;
                            break;
                        case 1:
                            m_swingStyle = SWING_LEFT;
                            break;
                        }
                    }
                }
                style = m_swingStyle;
            }
            if (style == SWING_PUMP) {
                // Over the top, it stops pushing away from where a flinging partner aims
                bool rest = false;
                if (partner->m_isFlinging && connection->m_hasWrapped &&
                    ((partner->m_flingDirection.x > 0.0f && connection->m_swingSpeed < 0.0f) ||
                     (partner->m_flingDirection.x < 0.0f && connection->m_swingSpeed > 0.0f))) {
                    rest = true;
                }
                if (angle > -0.3f && angle < 0.3f) {
                    if (connection->m_swingSpeed < 0.0f) {
                        stick.x = rest ? 0.0f : -1.0f;
                    } else if (connection->m_swingSpeed > 0.0f) {
                        stick.x = rest ? 0.0f : 1.0f;
                    }
                } else {
                    if (connection->m_swingSpeed < -0.1f) {
                        stick.x = rest ? 0.0f : -1.0f;
                    } else if (connection->m_swingSpeed > 0.1f) {
                        stick.x = rest ? 0.0f : 1.0f;
                    }
                }
            } else if (style == SWING_RANDOM) {
                if (connection->m_swingSpeed < 0.0f) {
                    stick.x = RandRange(0.0f, 1.0f);
                } else if (connection->m_swingSpeed > 0.0f) {
                    stick.x = RandRange(0.0f, 0.5f);
                }
            } else if (style == SWING_LEFT) {
                if (connection->m_swingSpeed < 0.0f) {
                    stick.x = -1.0f;
                } else if (connection->m_swingSpeed > 0.0f) {
                    stick.x = -1.0f;
                }
            }
            if (0.0f != stick.x || 0.0f != stick.y) {
                connection->SetStick(stick);
            }
        }
    }
    // Each swing sound plays once per half swing
    if (connection->m_hasTurned || connection->m_hasWrapped) {
        m_hasPlayedSwingSound = false;
        m_hasPlayedLeftSound = false;
    }
    if ((stick.x < 0.0f && connection->m_swingSpeed < 0.0f) || (stick.x > 0.0f && connection->m_swingSpeed > 0.0f)) {
        if (!m_hasPlayedSwingSound) {
            if (connection->m_angle < -1.5707964f && connection->m_lastAngle > 1.5707964f) {
                GetSound(player)->Play(m_soundPrefix + "swing", false, 0.0f);
                m_hasPlayedSwingSound = true;
            }
            if (connection->m_angle > 1.5707964f && connection->m_lastAngle < -1.5707964f) {
                GetSound(player)->Play(m_soundPrefix + "swing", false, 0.0f);
                m_hasPlayedSwingSound = true;
            }
        }
        if (!m_hasPlayedLeftSound) {
            if (connection->m_angle < 0.0f && connection->m_angle > -1.5707964f && connection->m_lastAngle >= 0.0f &&
                connection->m_lastAngle < 1.5707964f) {
                GetSound(player)->Play(m_soundPrefix + "left", false, 0.0f);
                m_hasPlayedLeftSound = true;
            }
            if (connection->m_angle >= 0.0f && connection->m_angle < 1.5707964f && connection->m_lastAngle < 0.0f &&
                connection->m_lastAngle > -1.5707964f) {
                GetSound(player)->Play(m_soundPrefix + "left", false, 0.0f);
                m_hasPlayedLeftSound = true;
            }
        }
    }
    if (m_grabState == GRAB_READY) {
        if (IsPadControlled()) {
            if (pad != 0 && pad->JustPressed(ACTION_GRAB) &&
                (m_letGoTimer.IsDone() ||
                 (!m_letGoTimer.IsDone() &&
                  !GetHoldManager()->IsWithinReach(m_previousHold, GetHandPosition(),
                                                   GetConnectionObject()->m_grabRange)))) {
                m_grabState = GRAB_REACHING;
            }
        } else if (IsPartnerPadControlled(this) || (!IsPartnerPadControlled(this) && !partner->m_isFlinging)) {
            if (IsObjectAlive(m_target.m_hold) && IsLinedUp() &&
                (m_letGoTimer.IsDone() ||
                 (!m_letGoTimer.IsDone() &&
                  !GetHoldManager()->IsWithinReach(m_previousHold, GetHandPosition(),
                                                   GetConnectionObject()->m_grabRange)))) {
                m_grabState = GRAB_REACHING;
            }
        }
        // The animations: pulling while pushed, leaning high up, hanging when still
        float speed = connection->m_swingSpeed;
        float angle = connection->m_angle;
        float turnAngle = connection->m_turnAngle;
        m_animController.BeginUpdate(player->m_animate);
        if (m_isPumping && connection->m_hasTurned) {
            m_isPumping = false;
        }
        // Above this angle the player only leans
        float high = 2.042035f;
        bool pullLeft = stick.x < -0.001f && speed < -0.05f && (angle > -high && angle < high);
        bool leanLeft = speed < -0.05f && (angle < -high || angle > high);
        bool pullRight = stick.x > 0.001f && speed > 0.05f && (angle > -high && angle < high);
        bool leanRight = speed > 0.05f && (angle < -high || angle > high);
        if (pullLeft) {
            m_anims[ANIM_SWING_LEFT].m_weight = 1.0f;
            m_isPumping = true;
        }
        if (leanLeft && m_isPumping) {
            float weight = Clamp(fabsf(speed) / 2.0f, 0.0f, 1.0f);
            m_anims[ANIM_SWING_IDLE_LEFT].m_weight = weight;
            m_anims[ANIM_HANG].m_weight = 1.0f - weight;
        }
        if (pullRight) {
            m_anims[ANIM_SWING_RIGHT].m_weight = 1.0f;
            m_isPumping = true;
        }
        if (leanRight && m_isPumping) {
            float weight = Clamp(fabsf(speed) / 2.0f, 0.0f, 1.0f);
            m_anims[ANIM_SWING_IDLE_RIGHT].m_weight = weight;
            m_anims[ANIM_HANG].m_weight = 1.0f - weight;
        }
        if (m_isPumping && !pullLeft && !leanLeft && !pullRight && !leanRight) {
            if (speed < 0.0f) {
                m_anims[ANIM_SWING_LEFT].m_weight = 1.0f;
            } else {
                m_anims[ANIM_SWING_RIGHT].m_weight = 1.0f;
            }
        }
        if (!m_isPumping) {
            float still = 0.15f * 3.1415927f;
            if (turnAngle > -still && turnAngle < still && angle > -still && angle < still) {
                m_anims[ANIM_HANG].m_weight = 1.0f;
            } else {
                float weight = Clamp(fabsf(speed) / 5.0f, 0.0f, 1.0f);
                if (speed > 0.0f) {
                    m_anims[ANIM_SWING_IDLE_LEFT].m_weight = weight;
                    m_anims[ANIM_HANG].m_weight = 1.0f - weight;
                } else {
                    m_anims[ANIM_SWING_IDLE_RIGHT].m_weight = weight;
                    m_anims[ANIM_HANG].m_weight = 1.0f - weight;
                }
            }
        }
        m_animController.EndUpdate();
    } else if (m_grabState == GRAB_REACHING) {
        GameObject* const hold = LookUpHandle(GetHoldManager()->PickByDistance(
            GameObjectHandle(), GetHandPositionFromMatrix(), false, true, 0.0f,
            GetConnectionObject()->m_grabRange));
        if (hold != 0) {
            if (!IsPadControlled() && !IsPartnerPadControlled(this)) {
                // A computer player only takes its target
                if (IsObjectAlive(m_target.m_hold) && LookUpHandle(m_target.m_hold) == hold) {
                    m_nextHold = hold;
                    SetState("AnchorHoldWaiting", true, 0.0f);
                    return;
                }
            } else {
                m_nextHold = hold;
                SetState("AnchorHoldWaiting", true, 0.0f);
                return;
            }
        }
        m_animController.BeginUpdate(player->m_animate);
        m_anims[ANIM_GRAB].m_weight = 1.0f;
        m_animController.EndUpdate();
        if (GetAnimPhase(m_anims[ANIM_GRAB]) > 0.95f) {
            m_grabState = GRAB_MISSED;
            GetSound(player)->Play(m_soundPrefix + "miss_peg", false, 0.0f);
        }
    } else if (m_grabState == GRAB_MISSED) {
        StepMissed(player);
    }
}

// 0x80142A9C
void IThink_FS_Player::EnterFreefall() {
    FSPlayer* player = GetFSPlayer();
    m_grabState = GRAB_READY;
    m_fallSound = GetSound(player)->Play(m_soundPrefix + "fall_loop", false, 0.0f);
    SoundInstance* sound = m_fallSound;
    if (sound != 0) {
        sound->SetCallback(ClearSoundCallback, &m_fallSound);
    }
}

// 0x80142B38
// Also resets the count of new holds
void IThink_FS_Player::LeaveFreefall() {
    IThink_FS_PlayerConnection* connection = GetConnection();
    connection->m_newHoldCount = 0;
    SoundInstance* sound = m_fallSound;
    if (sound != 0) {
        sound->SetCallback(0, 0);
        m_fallSound->Stop(0.25f, false);
        m_fallSound = 0;
    }
}

static inline Vector3 GetHandOf(const IThink_FS_Player* a_player) {
    return a_player->GetHandPosition();
}

// 0x80142BD8
// Reaches for any hold that comes into range
void IThink_FS_Player::StepFreefall(float a_dt) {
    FSPlayer* player = GetFSPlayer();
    Gamepad* pad = IsPadControlled() ? g_input->GetPad(m_padIndex, INPUT_GAME) : 0;
    if (m_grabState == GRAB_READY) {
        if (IsPadControlled()) {
            if (pad != 0 && pad->IsHeld(ACTION_GRAB)) {
                if (m_letGoTimer.IsDone() ||
                    (!m_letGoTimer.IsDone() &&
                     !GetHoldManager()->IsWithinReach(m_previousHold, GetHandPosition(),
                                                      GetConnectionObject()->m_grabRange))) {
                    if (GetHoldManager()
                            ->PickByDistance(GameObjectHandle(), GetHandOf(this), false, true, 0.0f,
                                             GetConnectionObject()->m_grabRange)
                            .m_value != 0) {
                        m_grabState = GRAB_REACHING;
                    }
                }
            }
        } else {
            // A computer player reaches when falling, or near the pair's goal
            IThink_FS_Player* partner = GetPartner();
            const GameObjectHandle* goal = 0;
            bool isNear = false;
            if (m_hasGoal) {
                goal = &m_goal.m_hold;
            } else if (partner->m_hasGoal) {
                goal = &partner->m_goal.m_hold;
            }
            if (goal != 0) {
                isNear = GetHoldManager()->IsWithinReach(GameObjectHandle(*goal), GetHandPosition(),
                                                         GetConnectionObject()->m_grabRange);
            }
            if (GetConnection()->m_velocity.y < 1.0f || isNear) {
                if (m_letGoTimer.IsDone() ||
                    (!m_letGoTimer.IsDone() &&
                     !GetHoldManager()->IsWithinReach(m_previousHold, GetHandPosition(),
                                                      GetConnectionObject()->m_grabRange))) {
                    if (GetHoldManager()
                            ->PickByDistance(GameObjectHandle(), GetHandOf(this), false, true, 0.0f,
                                             GetConnectionObject()->m_grabRange)
                            .m_value != 0) {
                        m_grabState = GRAB_REACHING;
                    }
                }
            }
        }
        // The animation follows the velocity
        IThink_FS_PlayerConnection* connection = GetConnection();
        Vector3 direction = NormalizedOrZero(GetVelocity(connection));
        m_animController.BeginUpdate(player->m_animate);
        m_anims[ANIM_HANG].m_weight = 1.0f;
        if (direction.x < 0.0f) {
            m_anims[ANIM_SWING_IDLE_RIGHT].m_weight = fabsf(direction.x);
            m_anims[ANIM_HANG].m_weight = 1.0f - fabsf(direction.x);
        } else if (direction.x > 0.0f) {
            m_anims[ANIM_SWING_IDLE_LEFT].m_weight = direction.x;
            m_anims[ANIM_HANG].m_weight = 1.0f - direction.x;
        }
        if (direction.y < 0.0f) {
            m_anims[ANIM_FALL].m_weight = fabsf(direction.y);
            m_anims[ANIM_HANG].m_weight = 1.0f - fabsf(direction.y);
        }
        m_animController.EndUpdate();
    } else if (m_grabState == GRAB_REACHING) {
        GameObject* hold = LookUpHandle(GetHoldManager()->PickByDistance(
            GameObjectHandle(), GetHandPositionFromMatrix(), false, true, 0.0f,
            GetConnectionObject()->m_grabRange));
        if (hold != 0) {
            m_nextHold = hold;
            if (!IsPadControlled() && !GetPartner()->IsPadControlled() && ShouldContemplate()) {
                SetState("AnchorHoldContemplatingNextTarget", true, 0.0f);
                return;
            }
            SetState("AnchorHold", true, 0.0f);
            return;
        }
        StepReaching(player);
    } else if (m_grabState == GRAB_MISSED) {
        StepMissed(player);
    }
}

// 0x801439B4
void IThink_FS_Player::EnterSlingshot() {
    FSPlayer* player = GetFSPlayer();
    m_fallSound = GetSound(player)->Play(m_soundPrefix + "fall_loop", false, 0.0f);
    SoundInstance* sound = m_fallSound;
    if (sound != 0) {
        sound->SetCallback(ClearSoundCallback, &m_fallSound);
    }
}

// 0x80143A48
// Also resets the count of new holds
void IThink_FS_Player::LeaveSlingshot() {
    IThink_FS_PlayerConnection* connection = GetConnection();
    connection->m_newHoldCount = 0;
    SoundInstance* sound = m_fallSound;
    if (sound != 0) {
        sound->SetCallback(0, 0);
        m_fallSound->Stop(0.25f, false);
        m_fallSound = 0;
    }
}

// 0x80143AE8
void IThink_FS_Player::StepSlingshot(float a_dt) {
    m_animController.BeginUpdate(GetFSPlayer()->m_animate);
    m_anims[ANIM_HANG].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80143B30
int gmfFS_Player_DisableInput(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(disable, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_FS_Player* think = static_cast<IThink_FS_Player*>(object->m_think);
    if (think == 0) {
        return GM_EXCEPTION;
    }
    think->m_isInputDisabled = disable > 0;
    return GM_OK;
}

gmFunctionEntry s_FS_PlayerLib[] = {
    {"FS_Player_DisableInput", gmfFS_Player_DisableInput},
};

// 0x80143BBC
void BindFSPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FS_PlayerLib, ARRAY_SIZE(s_FS_PlayerLib));
}
