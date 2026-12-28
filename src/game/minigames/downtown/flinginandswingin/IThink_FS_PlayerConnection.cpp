// Flingin' & Swingin': The think part of the connection of two players: its states, the swing's
// physics, the flights after letting go and from a slingshot, its sounds and its script functions.
// The file name is made up (the original's isn't known). IThink_FS_PlayerConnection (its state
// table's name), its state names and the script part of the gmf names are real; the other names
// are made up; unknown things keep their address names.
#include "engine/macros.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_PlayerConnection.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Line.h"
#include "engine/physics/Transform.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/system/GameLoop.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/util/Clock.h"
#include "engine/math/Origin.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHold.h"
#include "game/system/GameObjectType.h"
#include "engine/objects/parts/MoveHelpers.h"

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* matrix, int combine);
}

inline Vector3::Vector3() {}

// The matrix that doesn't move or turn anything
static inline const RwMatrixTag& GetIdentity() {
    return g_identityMatrix;
}

// Moves a_matrix along its own axes
static inline void TranslateLocal(RwMatrixTag& a_matrix, const Vector3& a_offset) {
    a_matrix.pos.x += a_matrix.right.x * a_offset.x + a_matrix.up.x * a_offset.y +
                      a_matrix.at.x * a_offset.z;
    a_matrix.pos.y += a_matrix.right.y * a_offset.x + a_matrix.up.y * a_offset.y +
                      a_matrix.at.y * a_offset.z;
    a_matrix.pos.z += a_matrix.right.z * a_offset.x + a_matrix.up.z * a_offset.y +
                      a_matrix.at.z * a_offset.z;
}

static inline void MoveObject(GameObject* a_object, Vector3 a_position) {
    Matrix matrix = a_object->GetMatrix();
    SetMatrixPos(matrix, a_position);
    PlaceObject(a_object, &matrix);
}

static inline IThink_FS_Player* GetPlayerThinkOf(const GameObjectHandle& a_handle) {
    return static_cast<IThink_FS_Player*>(IThink_FS_Player::GetThinkOf(a_handle));
}

// 0 in the first zone
static inline int CompareZone1(const String& a_zone) {
    return strcmp(a_zone.CStr(), "Zone1");
}

// The think part of player a_index (NULL if it's gone)
inline IThink_FS_Player* IThink_FS_PlayerConnection::GetPlayerThink(int a_index) {
    return GetPlayerThinkOf(GetPlayerHandle(a_index));
}

// Which player took hold of a hold most recently (1 if both did at once)
static inline int GetLastGrabber(IThink_FS_PlayerConnection* a_connection) {
    float first = a_connection->GetPlayerThink(0)->m_timeSinceGrab;
    float second = a_connection->GetPlayerThink(1)->m_timeSinceGrab;
    return first < second ? 0 : 1;
}

// Which player let go most recently (1 if both did at once)
static inline int GetLastLetGo(IThink_FS_PlayerConnection* a_connection) {
    float first = a_connection->GetPlayerThink(0)->m_timeSinceLetGo;
    float second = a_connection->GetPlayerThink(1)->m_timeSinceLetGo;
    return first < second ? 0 : 1;
}

// How many of the two players are holding a hold
static inline int CountHolding(IThink_FS_PlayerConnection* a_connection) {
    int holding = 0;
    if (a_connection->GetPlayerThink(0)->IsHolding()) {
        holding = 1;
    }
    if (a_connection->GetPlayerThink(1)->IsHolding()) {
        holding += 1;
    }
    return holding;
}

// 0x80143C28
// The first connection makes the table of states, which they all share
IThink_FS_PlayerConnection::IThink_FS_PlayerConnection() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_hasStarted = false;
    m_unseenSteps = 0;
    m_isFirstRespawn = true;
    m_respawnPlayer = -1;
    m_stick.x = g_zeroVector2f.x;
    m_stick.y = g_zeroVector2f.y;
    m_timeSincePush = 0.0f;
    m_pushAngle = 0.0f;
    m_lastPushAngle = 0.0f;
    m_isHeldAtTop = false;
    m_canHoldAtTop = true;
    m_topPushAngle = 0.0f;
    m_hasTargetAngle = false;
    m_targetAngle = 0.0f;
    m_velocity = g_origin;
    m_swingSpeed = 0.01f;
    m_lastSwingSpeed = 0.0f;
    m_olderSwingSpeed = 0.0f;
    m_hasTurned = false;
    m_hasWrapped = false;
    m_angle = 0.0f;
    m_lastAngle = 0.0f;
    m_turnAngle = 0.0f;
    m_isFlipped = false;
    m_isBraking = false;
    m_brakeTime = 0.0f;
    m_isBrakingReported = false;
    m_fallStart = g_origin;
    m_timeSinceNewHold = 0.0f;
    m_newHoldCount = 0;
    m_flingWait = 0.0f;
    m_flingWaitTime = 0.0f;
    unkE8 = false;
    m_hasRespawnHold = false;
    m_sound = 0;
    m_isFlingSoundOn = false;
    m_launchSpeed = 0.0f;
    m_basePitch = 0.0f;
    m_pitch = 0.0f;
    m_isRising = false;
    m_boundsTopLeft = g_origin;
    m_boundsBottomRight = g_origin;
    m_isSlingshotStarted = false;
    m_slingshotPlayer = -1;
    m_firstPlayer.m_value = 0;
    m_secondPlayer.m_value = 0;
    m_camera.m_value = 0;
    m_respawnHold.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    bool isNew = !(def = table->FindDef("IThink_FS_PlayerConnection"));
    if (isNew) {
        def = table->CreateDef("IThink_FS_PlayerConnection", 0);
        typedef IThink_FS_PlayerConnection Self;
        typedef FSMBegin Begin;
        typedef FSMStep Step;
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState("Frozen",
                      new FSMState("Frozen", (Begin)&Self::EnterFrozen,
                                   0, (Step)&Self::StepFrozen));
        def->AddState("RespawnDelay",
                      new FSMState("RespawnDelay", (Begin)&Self::EnterRespawnDelay,
                                   0, (Step)&Self::StepRespawnDelay));
        def->AddState("Respawn",
                      new FSMState("Respawn", (Begin)&Self::EnterRespawn,
                                   0, (Step)&Self::StepRespawn));
        def->AddState("WaitingToAnchorAfterRespawn",
                      new FSMState("WaitingToAnchorAfterRespawn", (Begin)&Self::EnterWaitingToAnchorAfterRespawn,
                                   0, (Step)&Self::StepWaitingToAnchorAfterRespawn));
        def->AddState("AnchorHold",
                      new FSMState("AnchorHold", (Begin)&Self::EnterAnchorHold,
                                   (Begin)&Self::LeaveAnchorHold,
                                   (Step)&Self::StepAnchorHold));
        def->AddState("AnchorHoldTwoPlayers",
                      new FSMState("AnchorHoldTwoPlayers", (Begin)&Self::EnterAnchorHoldTwoPlayers,
                                   0, (Step)&Self::StepAnchorHoldTwoPlayers));
        def->AddState("Freefall",
                      new FSMState("Freefall", (Begin)&Self::EnterFreefall,
                                   (Begin)&Self::LeaveFreefall,
                                   (Step)&Self::StepFreefall));
        def->AddState("SlingshotWait",
                      new FSMState("SlingshotWait", (Begin)&Self::EnterSlingshotWait,
                                   (Begin)&Self::LeaveSlingshotWait,
                                   (Step)&Self::StepSlingshotWait));
        def->AddState("Slingshot",
                      new FSMState("Slingshot", (Begin)&Self::EnterSlingshot,
                                   (Begin)&Self::LeaveSlingshot,
                                   (Step)&Self::StepSlingshot));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x8014485C
// The last connection removes the table of states
IThink_FS_PlayerConnection::~IThink_FS_PlayerConnection() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThink_FS_PlayerConnection");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThink_FS_PlayerConnection");
    }
}

// 0x8014495C
IThink* CreateIThink_FS_PlayerConnection(GameObject* a_object, ObjectData* a_data) {
    IThink_FS_PlayerConnection* part = (IThink_FS_PlayerConnection*)MemAlloc(sizeof(IThink_FS_PlayerConnection), 0);
    new (part) IThink_FS_PlayerConnection;
    part->SetOwner(a_object);
    BindFSPlayerConnectionLib(g_scriptMachine);
    return part;
}

// 0x801449C8
void IThink_FS_PlayerConnection::Release() {
    this->~IThink_FS_PlayerConnection();
    MemFree(this);
}

// 0x80144A0C
// Once both players exist it respawns them; from then on it runs its state, then updates them
void IThink_FS_PlayerConnection::Update(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    if (!m_hasStarted) {
        if (GetPlayerObject(0) != 0 && GetPlayerObject(1) != 0) {
            m_hasStarted = true;
            m_camera = object->m_world->FindObject(object->m_cameraName.CStr());
            SetState("Respawn", true, 0.0f);
            StepState(a_dt);
            GetPlayer(0)->Update(a_dt);
            GetPlayer(1)->Update(a_dt);
        }
    } else {
        m_lastAngle = m_angle;
        m_flingWaitTime += a_dt;
        m_timeSinceNewHold += a_dt;
        StepState(a_dt);
        GetPlayer(0)->Update(a_dt);
        GetPlayer(1)->Update(a_dt);
    }
}

// 0x80144B9C
void IThink_FS_PlayerConnection::SetState(const String& a_name, bool a_keepIfCurrent, float a_delay) {
    FSM::SetState(a_name, a_keepIfCurrent, a_delay);
    CallScript("On" + a_name, 0, 0, true);
}

// 0x80144C14
// Reads the corners of the building behind
bool IThink_FS_PlayerConnection::Activate() {
    FSPlayerConnection* object = GetConnectionObject();
    RwFrame* topLeft = object->m_world->FindObject(object->m_boundsTopLeftName.CStr())->m_frame;
    m_boundsTopLeft.x = topLeft->modelling.pos.x;
    m_boundsTopLeft.y = topLeft->modelling.pos.y;
    m_boundsTopLeft.z = topLeft->modelling.pos.z;
    RwFrame* bottomRight = object->m_world->FindObject(object->m_boundsBottomRightName.CStr())->m_frame;
    m_boundsBottomRight.x = bottomRight->modelling.pos.x;
    m_boundsBottomRight.y = bottomRight->modelling.pos.y;
    m_boundsBottomRight.z = bottomRight->modelling.pos.z;
    return true;
}

// 0x80144C9C
void IThink_FS_PlayerConnection::Deactivate() {
}

// 0x80144CA0
void IThink_FS_PlayerConnection::CallScript(const String& a_name, GameObject* a_first,
                                            GameObject* a_second, bool a_isDelayed) {
    IScript* script = GetConnectionObject()->GetOrCreateScript();
    if (gmCallScript::BeginObject(a_name.CStr(), &script->m_table, script->GetUserObject(), a_isDelayed)) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)GetConnectionObject();
        gmCallScript::End();
    }
}

// 0x80144F84
void IThink_FS_PlayerConnection::SetPlayer(int a_index, GameObject* a_player) {
    if (a_index == 0) {
        m_firstPlayer = a_player;
    } else {
        m_secondPlayer = a_player;
    }
}

// 0x80144FC4
// Half of GetLength() from the middle, towards that player
Vector3 IThink_FS_PlayerConnection::GetEndPosition(int a_index) {
    Vector3 direction = m_isFlipped ? -GetDirection() : GetDirection();
    Normalize(direction);
    direction *= 0.5f * GetLength();
    return GetPosition() + (a_index == 0 ? -direction : direction);
}

// 0x80145238
// Anything but the first player counts as the second
int IThink_FS_PlayerConnection::GetPlayerIndex(GameObject* a_player) {
    if (m_firstPlayer == a_player) {
        return 0;
    }
    return 1;
}

// 0x80145268
GameObject* IThink_FS_PlayerConnection::GetPlayerObject(int a_index) {
    return GetObject(GetPlayerHandle(a_index));
}

// 0x801452B4
IThink_FS_Player* IThink_FS_PlayerConnection::GetPlayer(int a_index) {
    GameObject* object = GetObject(GetPlayerHandle(a_index));
    if (object == 0) {
        return 0;
    }
    return static_cast<IThink_FS_Player*>(object->m_think);
}

// 0x80145314
void IThink_FS_PlayerConnection::SetStick(const Vector2f& a_stick) {
    m_stick.x = a_stick.x;
    m_stick.y = a_stick.y;
}

// 0x80145328
// Tells the hold, and counts holds taken for the first time in a row. With one player holding the
// pair swings from that hold; with two it just hangs
void IThink_FS_PlayerConnection::OnGrab(GameObject* a_player) {
    int index = GetPlayerIndex(a_player);
    IThink_FS_ClimbingHold* hold = GetPlayerThinkOf(GetPlayerHandle(index))->GetHold(IThink_FS_Player::HOLD_CURRENT);
    hold->CallScript("OnPlayerAttachment", GetObject(GetPlayerHandle(index)), 0, true);
    if (!hold->IsTaken()) {
        m_timeSinceNewHold = 0.0f;
        m_newHoldCount++;
        hold->Take();
    } else {
        m_newHoldCount = 0;
    }
    int holding = CountHolding(this);
    if (holding == 1) {
        if (IsState(GetPlayerThinkOf(GetPlayerHandle(index))->GetPreviousState(), "AnchorRespawn")) {
            m_velocity = g_origin;
        }
        SwingFromGrab(index);
        GetPlayerThinkOf(GetPlayerHandle(index != 0 ? 0 : 1))->SetState("Swinging", true, 0.0f);
        SetState("AnchorHold", true, 0.0f);
    } else if (holding == 2) {
        SetState("AnchorHoldTwoPlayers", true, 0.0f);
    }
}

// 0x80145750
// With no hold left the pair is slung (from a springy peg) or flies off; with one left it swings
// from that one
void IThink_FS_PlayerConnection::OnLetGo(GameObject* a_player) {
    int index = GetPlayerIndex(a_player);
    int holding = CountHolding(this);
    if (holding == 0) {
        if (GetPlayerThinkOf(GetPlayerHandle(index))->IsOnSlingshotHold()) {
            GetPlayerThink(0)->SetState("Slingshot", true, 0.0f);
            GetPlayerThink(1)->SetState("Slingshot", true, 0.0f);
            SetState("Slingshot", true, 0.0f);
        } else {
            Launch();
            GetPlayerThink(0)->SetState("Freefall", true, 0.0f);
            GetPlayerThink(1)->SetState("Freefall", true, 0.0f);
            SetState("Freefall", true, 0.0f);
        }
    } else if (holding == 1) {
        SwingFromLetGo(index);
        GetPlayerThinkOf(GetPlayerHandle(index))->SetState("Swinging", true, 0.0f);
        SetState("AnchorHold", true, 0.0f);
    }
}

// 0x80145C4C
void IThink_FS_PlayerConnection::SwingToTarget(GameObject* a_player) {
    int index = GetPlayerIndex(a_player);
    IThink_FS_Player* think = GetPlayerThinkOf(GetPlayerHandle(GetPlayerIndex(a_player)));
    m_hasTargetAngle = true;
    m_targetAngle = GetAngleTo(GameObjectHandle(think->GetHoldObject(IThink_FS_Player::HOLD_NEXT)));
}

// 0x80145D24
bool IThink_FS_PlayerConnection::IsAtTargetAngle() {
    if (m_angle < m_targetAngle + 0.05f && m_angle > m_targetAngle - 0.05f) {
        return true;
    }
    return false;
}

// 0x80145D58
// Negative to the left of straight down
float IThink_FS_PlayerConnection::GetAngleTo(const GameObjectHandle& a_hold) {
    int holder = GetPlayerThinkOf(m_firstPlayer)->IsHolding() ? 0 : 1;
    IThink_FS_ClimbingHold* target = static_cast<IThink_FS_ClimbingHold*>(GetObject(a_hold)->m_think);
    IThink_FS_ClimbingHold* from = GetPlayerThinkOf(GetPlayerHandle(holder))->GetHold(IThink_FS_Player::HOLD_CURRENT);
    Vector3 direction = Normalized(target->GetPosition() - from->GetPosition());
#if AVOID_UB
    // rounding can put the dot product just past 1
    float angle = acos(Clamp(Dot(direction, Vector3(0.0f, -1.0f, 0.0f)), -1.0f, 1.0f));
    if (direction.x < 0.0f) {
        return -angle;
    }
    return angle;
#else
    if (direction.x < 0.0f) {
        return -(float)acos(Dot(direction, Vector3(0.0f, -1.0f, 0.0f)));
    }
    return acos(Dot(direction, Vector3(0.0f, -1.0f, 0.0f)));
#endif
}

// 0x80146000
Vector3 IThink_FS_PlayerConnection::GetDirection() {
    Vector3 direction(g_origin);
    float sine = sinf(m_angle);
    float cosine = cosf(m_angle);
    direction.x = sine;
    direction.y = -cosine;
    Normalize(direction);
    return direction;
}

// 0x80146198
bool IThink_FS_PlayerConnection::IsStickPushed(const Vector2f& a_stick) {
    FSPlayerConnection* object = GetConnectionObject();
    return a_stick.x >= object->m_deadZoneX || a_stick.x <= -object->m_deadZoneX ||
           a_stick.y >= object->m_deadZoneY || a_stick.y <= -object->m_deadZoneY;
}

// 0x801461F0
float IThink_FS_PlayerConnection::GetLength() {
    return 3.0f;
}

// 0x801461F8
Vector3 IThink_FS_PlayerConnection::GetBoundsTopLeft() {
    return m_boundsTopLeft;
}

// 0x80146214
Vector3 IThink_FS_PlayerConnection::GetBoundsBottomRight() {
    return m_boundsBottomRight;
}

// 0x80146230
bool IThink_FS_PlayerConnection::IsSlingshotStarted() {
    return m_isSlingshotStarted;
}

// 0x80146238
// Both players stop taking input, and the pair waits while the slingshot is drawn
void IThink_FS_PlayerConnection::StartSlingshot(int a_index) {
    GetPlayerThinkOf(m_firstPlayer)->SetInputDisabled(true);
    GetPlayerThinkOf(m_secondPlayer)->SetInputDisabled(true);
    CallScript("OnSlingshotStart", 0, 0, false);
    SetState("SlingshotWait", true, 0.0f);
    m_slingshotPlayer = a_index;
    m_isSlingshotStarted = true;
}

// 0x8014638C
bool IThink_FS_PlayerConnection::IsHangingStraight() {
    return fabsf(m_angle) <= 0.1f;
}

// 0x801463B0
void IThink_FS_PlayerConnection::RestartFlingWait() {
    m_flingWaitTime = 0.0f;
    m_flingWait = 0.0f;
}

// 0x801463C0
// The first call after RestartFlingWait picks how long the wait is
float IThink_FS_PlayerConnection::IsFlingWaitOver() {
    FSPlayerConnection* object = GetConnectionObject();
    if (m_flingWait == 0.0f) {
        m_flingWait = RandRange(object->m_minFlingWait, object->m_maxFlingWait);
    }
    if (m_flingWaitTime > m_flingWait) {
        return 1.0f;
    }
    return 0.0f;
}

static inline Vector3 GetMatrixPosition(const RwMatrixTag* a_matrix) {
    Vector3 position;
    position.x = a_matrix->pos.x;
    position.y = a_matrix->pos.y;
    position.z = a_matrix->pos.z;
    return position;
}

// 0x80146474
Vector3 IThink_FS_PlayerConnection::GetPosition() {
    Vector3 position = GetMatrixPosition(RwFrameGetLTM(GetConnectionObject()->m_frame));
    return position;
}

// 0x801464C0
// m_hangOffset plus half the length
float IThink_FS_PlayerConnection::GetHangDistance() {
    FSPlayerConnection* object = GetConnectionObject();
    RwMatrixTag* ltm = RwFrameGetLTM(object->m_frame);
    Vector3 position(ltm->pos);
    return object->m_hangOffset + sqrtf((GetEndPosition(0) - position).LengthSquared());
}

// 0x80146660
// Turns the angle round if the pivot changes ends, and makes the velocity it came in with into
// swing speed (limited)
void IThink_FS_PlayerConnection::SwingFromGrab(int a_grabber) {
    FSPlayerConnection* object = GetConnectionObject();
    if ((a_grabber == 0 && m_isFlipped) || (a_grabber == 1 && !m_isFlipped)) {
        m_isFlipped = !m_isFlipped;
        if (m_angle > 0.0f) {
            m_angle -= 3.1415927f;
        } else if (m_angle < 0.0f) {
            m_angle += 3.1415927f;
        }
    }
    Vector3 direction = GetDirection();
    Vector3 swing = -Cross(direction, Vector3(0.0f, 0.0f, 1.0f)) * m_swingSpeed;
    Vector3 velocity = swing + m_velocity;
    ResetSwing();
    m_swingSpeed = Dot(velocity, -Cross(direction, Vector3(0.0f, 0.0f, 1.0f)));
    m_swingSpeed = Clamp(m_swingSpeed, -object->m_maxSwingSpeed, object->m_maxSwingSpeed);
}

// 0x80146968
// Turns the angle round if the pivot changes ends. If the player letting go is using a pad, has the
// stick's x at m_boostStickX or less and the angle is in the boost range, the swing gets a new speed
// towards the middle (the higher the angle, the more)
void IThink_FS_PlayerConnection::SwingFromLetGo(int a_leaver) {
    FSPlayerConnection* object = GetConnectionObject();
    if ((a_leaver == 0 && !m_isFlipped) || (a_leaver == 1 && m_isFlipped)) {
        m_isFlipped = !m_isFlipped;
        if (m_angle > 0.0f) {
            m_angle -= 3.1415927f;
        } else if (m_angle < 0.0f) {
            m_angle += 3.1415927f;
        }
    }
    ResetSwing();
    if (GetPlayerThinkOf(GetPlayerHandle(a_leaver))->IsPadControlled()) {
        Input* input = g_input;
        Gamepad* pad = input->GetPad(GetPlayerThinkOf(GetPlayerHandle(a_leaver))->m_padIndex, INPUT_GAME);
        if (pad != 0 && pad->GetAxis(0) / 127.0f <= object->m_boostStickX && fabsf(m_angle) > object->m_minBoostAngle &&
            fabsf(m_angle) < object->m_maxBoostAngle) {
            float fraction = (fabsf(m_angle) - object->m_minBoostAngle) /
                             (object->m_maxBoostAngle - object->m_minBoostAngle);
            if (m_angle < 0.0f) {
                m_swingSpeed = fraction * (object->m_maxBoostSpeed - object->m_minBoostSpeed) + object->m_minBoostSpeed;
            } else {
                m_swingSpeed = -(fraction * (object->m_maxBoostSpeed - object->m_minBoostSpeed) +
                                 object->m_minBoostSpeed);
            }
        }
    }
}

// IsStickPushed, with the object given
static inline bool IsPushed(const FSPlayerConnection* a_object, const Vector2f& a_stick) {
    return a_stick.x >= a_object->m_deadZoneX || a_stick.x <= -a_object->m_deadZoneX ||
           a_stick.y >= a_object->m_deadZoneY || a_stick.y <= -a_object->m_deadZoneY;
}

// 0x80146BE8
// Gravity pulls; the stick pushes the swing along or brakes it; it's damped past m_highAngle and when
// not pushed. At the top it can be held still for a moment
void IThink_FS_PlayerConnection::UpdateSwing(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    m_isBraking = false;
    m_timeSincePush += a_dt;
    m_lastPushAngle = m_pushAngle;
    bool pushed = IsPushed(object, m_stick);
    if (pushed) {
        m_timeSincePush = 0.0f;
    }
    m_pushAngle = pushed ? (float)atan2(m_stick.x, m_stick.y) : 0.0f;
    Vector3 direction = GetDirection();
    float pull = object->m_gravity * Dot(direction, Vector3(1.0f, 0.0f, 0.0f));
    m_olderSwingSpeed = m_lastSwingSpeed;
    m_lastSwingSpeed = m_swingSpeed;
    if (m_olderSwingSpeed == m_lastSwingSpeed ||
        (m_olderSwingSpeed < 0.0f && m_lastSwingSpeed < 0.0f) ||
        (m_olderSwingSpeed > 0.0f && m_lastSwingSpeed > 0.0f)) {
        m_hasTurned = false;
    } else {
        m_canHoldAtTop = true;
        m_hasTurned = true;
        m_hasWrapped = false;
        m_turnAngle = m_angle;
    }
    if (m_isHeldAtTop) {
        m_topTimer.m_elapsed += a_dt;
        if (!pushed || m_topTimer.IsDone() || fabsf(m_pushAngle) < fabsf(m_topPushAngle) - object->m_holdAngle ||
            fabsf(m_pushAngle) > object->m_holdAngle + fabsf(m_topPushAngle)) {
            m_isHeldAtTop = false;
        }
    } else {
        m_swingSpeed += pull * a_dt;
        if (pushed) {
            if (m_swingSpeed < 0.0f) {
                if (m_pushAngle < 0.0f) {
                    m_swingSpeed -= object->m_pushPower * a_dt;
                } else if (m_pushAngle > 0.0f) {
                    m_swingSpeed += object->m_brakePower * a_dt;
                    m_isBraking = true;
                }
            } else if (m_swingSpeed > 0.0f) {
                if (m_pushAngle > 0.0f) {
                    m_swingSpeed += object->m_pushPower * a_dt;
                } else if (m_pushAngle < 0.0f) {
                    m_swingSpeed -= object->m_brakePower * a_dt;
                    m_isBraking = true;
                }
            }
        }
        if (m_angle < -object->m_highAngle || m_angle > object->m_highAngle) {
            float speed = m_swingSpeed;
            if (speed > 0.01f) {
                m_swingSpeed -= a_dt * (speed * object->m_highAngleDamping);
                if (m_swingSpeed < 0.01f) {
                    m_swingSpeed = 0.01f;
                }
            } else if (speed < -0.01f) {
                m_swingSpeed += a_dt * (object->m_highAngleDamping * fabsf(speed));
                if (m_swingSpeed > -0.01f) {
                    m_swingSpeed = -0.01f;
                }
            }
        }
        if (m_timeSincePush > object->m_dragDelay || m_pushAngle == 0.0f) {
            float speed = m_swingSpeed;
            if (speed > 0.01f) {
                m_swingSpeed -= object->m_drag * a_dt;
                m_swingSpeed -= a_dt * (m_swingSpeed * object->m_damping);
                if (m_swingSpeed < 0.01f) {
                    m_swingSpeed = 0.01f;
                }
                m_isBraking = true;
            } else if (speed < -0.01f) {
                m_swingSpeed += object->m_drag * a_dt;
                m_swingSpeed += a_dt * (object->m_damping * fabsf(m_swingSpeed));
                if (m_swingSpeed > -0.01f) {
                    m_swingSpeed = -0.01f;
                }
                m_isBraking = true;
            }
        }
        if (pushed && m_canHoldAtTop &&
            ((m_angle < -object->m_holdAngle && m_pushAngle < 0.0f) ||
             (m_angle > object->m_holdAngle && m_pushAngle > 0.0f)) &&
            fabsf(m_swingSpeed) < 0.1f) {
            m_isHeldAtTop = true;
            m_canHoldAtTop = false;
            m_topTimer.Start(0.2f);
            m_topPushAngle = m_pushAngle;
        }
    }
    m_stick.x = g_zeroVector2f.x;
    m_stick.y = g_zeroVector2f.y;
    if (m_hasTargetAngle) {
        if (m_swingSpeed < 0.0f && m_swingSpeed * a_dt + m_angle < m_targetAngle) {
            m_angle = m_targetAngle;
        } else if (m_swingSpeed > 0.0f && m_swingSpeed * a_dt + m_angle > m_targetAngle) {
            m_angle = m_targetAngle;
        } else {
            m_angle = m_swingSpeed * a_dt + m_angle;
        }
    } else {
        m_angle = m_swingSpeed * a_dt + m_angle;
    }
    if (m_angle > 3.1415927f) {
        m_angle = -3.1415927f;
        m_hasWrapped = true;
    } else if (m_angle < -3.1415927f) {
        m_angle = 3.1415927f;
        m_hasWrapped = true;
    }
}

// 0x80147260
// The pair flies off with 1.5 times the swing's speed, plus as much again outwards. The speed is
// limited if the last player to grab had hung for less than half a second; upward speed is
// multiplied by 1.5
void IThink_FS_PlayerConnection::Launch() {
    Vector3 direction = GetDirection();
    m_velocity = -Cross(direction, Vector3(0.0f, 0.0f, 1.0f)) * m_swingSpeed * 1.5f;
    m_velocity += direction * sqrtf(m_velocity.LengthSquared());
    IThink_FS_Player* grabber = GetPlayerThink(GetLastGrabber(this));
    if (grabber->m_holdTime < 0.5f) {
        float speed = sqrtf(m_velocity.LengthSquared());
        if (speed > 10.0f) {
            m_swingSpeed = 10.0f * (m_swingSpeed / speed);
            Normalize(m_velocity);
            m_velocity *= 10.0f;
        }
    }
    if (m_velocity.y > 0.0f) {
        m_velocity.y *= 1.5f;
    }
}

// 0x80147914
// Flies under gravity, still turning while the swing's speed dies down
void IThink_FS_PlayerConnection::UpdateFall(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    if (m_swingSpeed > 0.01f) {
        m_swingSpeed = m_swingSpeed - object->m_drag * a_dt;
        m_swingSpeed = m_swingSpeed * object->m_damping;
        if (m_swingSpeed < 0.01f) {
            m_swingSpeed = 0.01f;
        }
    } else if (m_swingSpeed < -0.01f) {
        m_swingSpeed = m_swingSpeed + object->m_drag * a_dt;
        m_swingSpeed = m_swingSpeed * object->m_damping;
        if (m_swingSpeed > -0.01f) {
            m_swingSpeed = -0.01f;
        }
    }
    m_angle = m_swingSpeed * a_dt + m_angle;
    if (m_angle > 3.1415927f) {
        m_angle = -3.1415927f;
    } else if (m_angle < -3.1415927f) {
        m_angle = 3.1415927f;
    }
    m_velocity.y -= 9.8f * a_dt;
    Vector3 position = GetPosition();
    Vector3 step = m_velocity * a_dt;
    position += step;
    MoveObject(GetConnectionObject(), position);
}

// 0x80147B10
// The swing while a slingshot is drawn: gravity and drag only
void IThink_FS_PlayerConnection::UpdateSlingshotSwing(float a_dt) {
    FSPlayerConnection* const object = GetConnectionObject();
    m_isBraking = false;
    m_olderSwingSpeed = m_lastSwingSpeed;
    m_lastSwingSpeed = m_swingSpeed;
    if (m_olderSwingSpeed == m_lastSwingSpeed ||
        (m_olderSwingSpeed < 0.0f && m_lastSwingSpeed < 0.0f) ||
        (m_olderSwingSpeed > 0.0f && m_lastSwingSpeed > 0.0f)) {
        m_hasTurned = false;
    } else {
        m_canHoldAtTop = true;
        m_hasTurned = true;
        m_hasWrapped = false;
        m_turnAngle = m_angle;
    }
    Vector3 direction = GetDirection();
    float pull = object->m_gravity * Dot(direction, Vector3(1.0f, 0.0f, 0.0f));
    m_swingSpeed += pull * a_dt;
    if (m_swingSpeed > 0.01f) {
        m_swingSpeed = -((object->m_drag * a_dt) - m_swingSpeed);
        m_swingSpeed *= object->m_damping;
        if (m_swingSpeed < 0.01f) {
            m_swingSpeed = 0.01f;
        }
        m_isBraking = true;
    } else if (m_swingSpeed < -0.01f) {
        m_swingSpeed = (object->m_drag * a_dt) + m_swingSpeed;
        m_swingSpeed *= object->m_damping;
        if (m_swingSpeed > -0.01f) {
            m_swingSpeed = -0.01f;
        }
        m_isBraking = true;
    }
    m_angle += m_swingSpeed * a_dt;
    if (m_angle > 3.1415927f) {
        m_angle = -3.1415927f;
    } else if (m_angle < -3.1415927f) {
        m_angle = 3.1415927f;
    }
}

// 0x80147E14
// Flies under gravity
void IThink_FS_PlayerConnection::Fall(float a_dt) {
    m_velocity.y -= 9.8f * a_dt;
    Vector3 position = GetPosition();
    Vector3 step = m_velocity * a_dt;
    position += step;
    MoveObject(GetConnectionObject(), position);
}

// 0x80147F58
// Half a second of braking from a wide swing starts the braking loop and calls OnBrakingStart on the
// player who let go last; OnBrakingStop follows. No script has these two functions
void IThink_FS_PlayerConnection::UpdateBraking(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    m_brakeTime += a_dt;
    if (m_isBraking && fabsf(m_turnAngle) > 0.62831855f) {
        if (m_brakeTime > 0.5f) {
            if (!m_isBrakingReported) {
                IThink_FS_Player* player = GetPlayerThink(GetLastLetGo(this));
                player->CallScript("OnBrakingStart", player->GetFSPlayer(), 0, false);
                m_isBrakingReported = true;
            }
            if (m_sound == 0) {
                m_sound = object->GetOrCreateSound()->Play("linkage_brake_loop", false, 0.0f);
                SoundInstance* sound = m_sound;
                if (sound != 0) {
                    sound->SetCallback(ClearSoundCallback, &m_sound);
                }
            }
        }
    } else {
        if (m_isBrakingReported) {
            IThink_FS_Player* player = GetPlayerThink(GetLastLetGo(this));
            player->CallScript("OnBrakingStop", player->GetFSPlayer(), 0, false);
            m_isBrakingReported = false;
        }
        m_brakeTime = 0.0f;
        SoundInstance* sound = m_sound;
        if (sound != 0) {
            sound->SetCallback(0, 0);
            m_sound->Stop(0.25f, false);
            m_sound = 0;
        }
    }
}

// Stops the loop, if one is playing
static inline void StopSound(IThink_FS_PlayerConnection* a_connection, float a_fade) {
    SoundInstance* sound = a_connection->m_sound;
    if (sound != 0) {
        sound->SetCallback(0, 0);
        a_connection->m_sound->Stop(a_fade, false);
        a_connection->m_sound = 0;
    }
}

// 0x801482D8
// Frozen: nothing happens
void IThink_FS_PlayerConnection::EnterFrozen() {
}

// 0x801482DC
void IThink_FS_PlayerConnection::StepFrozen(float a_dt) {
}

// 0x801482E0
// The delay ends when the script calls FS_PlayerConnection_FinishRespawnDelay
void IThink_FS_PlayerConnection::EnterRespawnDelay() {
    GetPlayerThink(0)->SetState("HangNoAction", true, 0.0f);
    GetPlayerThink(1)->SetState("HangNoAction", true, 0.0f);
}

// 0x80148410
void IThink_FS_PlayerConnection::StepRespawnDelay(float a_dt) {
}

// 0x80148414
// Picks the hold to respawn at: the start hold the first time; after that the script's, else the one
// the last player to grab held before, else the other player's. The connection starts m_respawnDrop
// below where it hangs from it, and is moved up
void IThink_FS_PlayerConnection::EnterRespawn() {
    FSPlayerConnection* object = GetConnectionObject();
    IMoveFly* mover = static_cast<IMoveFly*>(object->m_move);
    GameObject* holdObject;
    Vector3 position;
    ResetSwing();
    m_angle = 0.0f;
    if (m_isFirstRespawn) {
        // GetObject written out: with the call the code differs
        const GameObjectSlot& slot = g_objectSlots.m_data[object->m_startHold.m_parts.m_slot];
        holdObject = slot.m_generation == object->m_startHold.m_parts.m_generation ? slot.m_object : 0;
        position = static_cast<IThink_FS_ClimbingHold*>(holdObject->m_think)->GetPosition();
        m_respawnPlayer = 0;
        m_isFirstRespawn = false;
    } else {
        int grabber = GetLastGrabber(this);
        if (m_hasRespawnHold) {
            holdObject = GetObject(m_respawnHold);
            m_hasRespawnHold = false;
            m_respawnHold.m_value = 0;
        } else {
            holdObject = GetPlayerThink(grabber)->GetHoldObject(IThink_FS_Player::HOLD_PREVIOUS);
            if (holdObject == 0) {
                holdObject = GetPlayerThink(grabber != 0 ? 0 : 1)->GetHoldObject(IThink_FS_Player::HOLD_PREVIOUS);
            }
        }
        position = static_cast<IThink_FS_ClimbingHold*>(holdObject->m_think)->GetPosition();
        m_respawnPlayer = grabber == 0;
        if ((m_respawnPlayer == 0 && m_isFlipped) || (m_respawnPlayer == 1 && !m_isFlipped)) {
            m_isFlipped = !m_isFlipped;
        }
        Matrix turned = GetIdentity();
        TurnAboutZ(turned, 1.5707964f);
        turned.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &turned, 0);
    }
    position.y -= GetHangDistance();
    FSPlayerConnection* connectionObject = GetConnectionObject();
    float height = position.y - object->m_respawnDrop;
    Matrix matrix = connectionObject->GetMatrix();
    matrix.pos.x = position.x;
    matrix.pos.y = height;
    matrix.pos.z = position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(connectionObject->m_frame, &matrix, 0);
    mover->SetTarget(&position);
    mover->SetScriptFlags(MOVE_OPT_STOP_AT_TARGET | MOVE_OPT_NO_FACING);
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    GetPlayerThink(0)->SetState("HangNoAction", true, 0.0f);
    GetPlayerThink(1)->SetState("HangNoAction", true, 0.0f);
    GetCamera()->CameraStopTracking();
    GetCamera()->TrackOnly(holdObject, 1.0f);
}

// 0x80148ADC
// Goes on once it has stopped moving
void IThink_FS_PlayerConnection::StepRespawn(float a_dt) {
    if (GetConnectionObject()->m_move->GetFlags() == 0) {
        SetState("WaitingToAnchorAfterRespawn", true, 0.0f);
    }
}

// 0x80148B64
void IThink_FS_PlayerConnection::EnterWaitingToAnchorAfterRespawn() {
    GetPlayerThink(m_respawnPlayer)->SetState("AnchorRespawn", true, 0.0f);
}

// 0x80148C28
void IThink_FS_PlayerConnection::StepWaitingToAnchorAfterRespawn(float a_dt) {
}

// 0x80148C2C
// The camera follows both players
void IThink_FS_PlayerConnection::EnterAnchorHold() {
    GetCamera()->CameraStopTracking();
    GetCamera()->Track(GetObject(m_firstPlayer), 0.5f);
    GetCamera()->Track(GetObject(m_secondPlayer), 0.5f);
    m_brakeTime = 0.0f;
    m_isBrakingReported = false;
    m_sound = 0;
}

// 0x80148D5C
void IThink_FS_PlayerConnection::LeaveAnchorHold() {
    StopSound(this, 0.0f);
}

// 0x80148DB4
// Swings from the hold held, the other player hanging
void IThink_FS_PlayerConnection::StepAnchorHold(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    UpdateSwing(a_dt);
    int holder = GetPlayerThinkOf(m_firstPlayer)->IsHolding() ? 0 : 1;
    Vector3 end = GetEndPosition(holder);
    Vector3 middle = GetPosition();
    Vector3 offset = middle - end;
    Matrix local = GetIdentity();
    TranslateLocal(local, offset - Vector3(0.0f, object->m_hangOffset, 0.0f));
    TurnAboutZ(local, 1.5707964f + m_angle);
    Matrix matrix = GetIdentity();
    Vector3 holdPosition = GetPlayerThinkOf(GetPlayerHandle(holder))
        ->GetHold(IThink_FS_Player::HOLD_CURRENT)->GetPosition();
    SetMatrixPos(matrix, holdPosition);
    MatrixPrepend(&matrix, &local);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    UpdateBraking(a_dt);
}

// 0x801491A4
void IThink_FS_PlayerConnection::EnterAnchorHoldTwoPlayers() {
}

// 0x801491A8
void IThink_FS_PlayerConnection::StepAnchorHoldTwoPlayers(float a_dt) {
}

// 0x801491AC
// Remembers where and how fast it started, for the camera and the fling sound
void IThink_FS_PlayerConnection::EnterFreefall() {
    RwMatrixTag* ltm = RwFrameGetLTM(GetConnectionObject()->m_frame);
    m_fallStart = Vector3(ltm->pos);
    m_launchSpeed = m_velocity.y;
    m_pitch = 8.0f;
    m_basePitch = 8.0f;
    m_isRising = false;
}

// 0x80149214
void IThink_FS_PlayerConnection::LeaveFreefall() {
    StopSound(this, 0.0f);
}

// 0x8014926C
// Flies and turns, the fling sound's pitch following the speed. The camera stops following outside
// its limits; once the connection is out of sight the players have crashed
void IThink_FS_PlayerConnection::StepFreefall(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    UpdateFall(a_dt);
    RwMatrixTag* ltm = RwFrameGetLTM(GetConnectionObject()->m_frame);
    float x = ltm->pos.x;
    float y = ltm->pos.y;
    float z = ltm->pos.z;
    Matrix matrix = GetIdentity();
    TurnAboutZ(matrix, 1.5707964f + m_angle);
    matrix.pos.x = x;
    matrix.pos.y = y;
    matrix.pos.z = z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    if (m_velocity.y >= 1.5f) {
        float fraction = Clamp(m_velocity.y / m_launchSpeed, 0.0f, 1.0f);
        m_pitch = Lerp(m_basePitch, 24.0f, 1.0f - fraction);
        m_isRising = true;
        m_isFlingSoundOn = true;
    } else if (m_velocity.y <= -1.5f || !m_isRising) {
        if (m_isRising) {
            m_basePitch = m_pitch;
            m_isRising = false;
        }
        float fraction = Clamp(fabsf(m_velocity.y) / 30.0f, 0.0f, 1.0f);
        m_pitch = Lerp(m_basePitch, 0.0f, fraction);
        m_isFlingSoundOn = true;
    } else {
        m_isFlingSoundOn = false;
        StopSound(this, 0.25f);
    }
    if (m_isFlingSoundOn && m_pitch != 0.0f) {
        if (m_sound == 0) {
            m_sound = object->GetOrCreateSound()->Play("linkage_fling_loop", false, 0.0f);
            SoundInstance* sound = m_sound;
            if (sound != 0) {
                sound->SetCallback(ClearSoundCallback, &m_sound);
            }
        }
        if (m_sound != 0) {
            m_sound->SetPitch(m_pitch);
        }
    } else {
        StopSound(this, 0.0f);
    }
    float drop = sqrtf((Vector3(0.0f, m_fallStart.y, 0.0f) - Vector3(0.0f, y, 0.0f)).LengthSquared());
    if (x < object->m_cameraMinX || x > object->m_cameraMaxX || y < object->m_cameraMinY ||
        (y < m_fallStart.y && drop > object->m_cameraMaxFall)) {
        GetCamera()->CameraStopTracking();
    }
    if (!IsSeen()) {
        CallScript("OnPlayersCrashed", 0, 0, false);
        SetState("RespawnDelay", true, 0.0f);
    }
}

// 0x801498B8
// Plays the stretching sound of the zone's peg
void IThink_FS_PlayerConnection::EnterSlingshotWait() {
    FSPlayerConnection* object = GetConnectionObject();
    String zone(object->m_zones[0]->m_data->m_name);
    String soundName(CompareZone1(zone) == 0 ? "peg_stretch1" : "peg_stretch2");
    object->m_world->m_sounds->PlaySound(soundName, false, 0.0f);
}

// 0x80149958
void IThink_FS_PlayerConnection::LeaveSlingshotWait() {
}

// 0x8014995C
// Swings from the peg as it is drawn
void IThink_FS_PlayerConnection::StepSlingshotWait(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    UpdateSlingshotSwing(a_dt);
    Vector3 end = GetEndPosition(m_slingshotPlayer);
    Vector3 middle = GetPosition();
    Vector3 offset = middle - end;
    Matrix local = GetIdentity();
    TranslateLocal(local, offset - Vector3(0.0f, object->m_hangOffset, 0.0f));
    TurnAboutZ(local, 1.5707964f + m_angle);
    Matrix matrix = GetIdentity();
    Vector3 pegPosition = GetPlayerThinkOf(GetPlayerHandle(m_slingshotPlayer))
        ->GetHold(IThink_FS_Player::HOLD_CURRENT)->GetPegPosition();
    SetMatrixPos(matrix, pegPosition);
    MatrixPrepend(&matrix, &local);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    UpdateBraking(a_dt);
}

// 0x80149CF8
// Straight up, with the peg's retracting sound
void IThink_FS_PlayerConnection::EnterSlingshot() {
    FSPlayerConnection* object = GetConnectionObject();
    m_velocity = Vector3(0.0f, 30.585f, 0.0f);
    m_swingSpeed = 0.0f;
    m_angle = -0.01f;
    m_launchSpeed = m_velocity.y;
    m_pitch = 8.0f;
    m_basePitch = 8.0f;
    String zone(object->m_zones[0]->m_data->m_name);
    String soundName(CompareZone1(zone) == 0 ? "peg_retract1" : "peg_retract2");
    object->m_world->m_sounds->PlaySound(soundName, false, 0.0f);
}

// 0x80149DCC
void IThink_FS_PlayerConnection::LeaveSlingshot() {
    StopSound(this, 0.0f);
}

// 0x80149E24
// Once the pair stops rising both players respawn, the slingshot's hold goes back to idle and the
// player who started it goes back to a hold
void IThink_FS_PlayerConnection::StepSlingshot(float a_dt) {
    FSPlayerConnection* object = GetConnectionObject();
    Fall(a_dt);
    RwMatrixTag* ltm = RwFrameGetLTM(GetConnectionObject()->m_frame);
    float x = ltm->pos.x;
    float y = ltm->pos.y;
    float z = ltm->pos.z;
    Matrix matrix = GetIdentity();
    TurnAboutZ(matrix, 1.5707964f + m_angle);
    matrix.pos.x = x;
    matrix.pos.y = y;
    matrix.pos.z = z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    if (m_velocity.y >= 1.5f) {
        float fraction = Clamp(m_velocity.y / m_launchSpeed, 0.0f, 1.0f);
        m_pitch = Lerp(m_basePitch, 24.0f, 1.0f - fraction);
        m_isFlingSoundOn = true;
    } else {
        m_isFlingSoundOn = false;
        StopSound(this, 0.25f);
    }
    if (m_isFlingSoundOn && m_pitch != 0.0f) {
        if (m_sound == 0) {
            m_sound = object->GetOrCreateSound()->Play("linkage_fling_loop", false, 0.0f);
            SoundInstance* sound = m_sound;
            if (sound != 0) {
                sound->SetCallback(ClearSoundCallback, &m_sound);
            }
        }
        if (m_sound != 0) {
            m_sound->SetPitch(m_pitch);
        }
    } else {
        StopSound(this, 0.0f);
    }
    if (m_velocity.y <= 0.0f) {
        CallScript("OnSlingshotFinish", 0, 0, false);
        GetPlayerThink(0)->SetInputDisabled(false);
        GetPlayerThink(1)->SetInputDisabled(false);
        GetPlayerThink(0)->Respawn();
        GetPlayerThink(1)->Respawn();
        m_respawnPlayer = m_slingshotPlayer;
        GetPlayerThink(m_slingshotPlayer)->GetHold(IThink_FS_Player::HOLD_PREVIOUS)->StartIdle();
        m_isSlingshotStarted = false;
        m_slingshotPlayer = -1;
        SetState("WaitingToAnchorAfterRespawn", true, 0.0f);
    }
}

// 0x8014A3B4
// Script: freezes the connection and both players
int gmfFS_PlayerConnection_Freeze(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_FS_PlayerConnection* connection = static_cast<IThink_FS_PlayerConnection*>(object->m_think);
    if (connection == 0) {
        return GM_EXCEPTION;
    }
    connection->SetState("Frozen", true, 0.0f);
    connection->GetPlayerThink(0)->SetState("Frozen", true, 0.0f);
    connection->GetPlayerThink(1)->SetState("Frozen", true, 0.0f);
    return GM_OK;
}

// 0x8014A564
// Script: respawns the pair at the given climbing hold. Nothing calls it
int gmfFS_PlayerConnection_Respawn(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, hold, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_FS_PlayerConnection* connection = static_cast<IThink_FS_PlayerConnection*>(object->m_think);
    if (connection == 0) {
        return GM_EXCEPTION;
    }
    if (hold->GetType() != GOT_FS_CLIMBING_HOLD) {
        return GM_EXCEPTION;
    }
    connection->GetPlayerThink(0)->Respawn();
    connection->GetPlayerThink(1)->Respawn();
    connection->m_hasRespawnHold = true;
    connection->m_respawnHold = hold;
    connection->SetState("Respawn", true, 0.0f);
    return GM_OK;
}

// 0x8014A720
// Script: ends the respawn delay (an error in any other state)
int gmfFS_PlayerConnection_FinishRespawnDelay(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_FS_PlayerConnection* connection = static_cast<IThink_FS_PlayerConnection*>(object->m_think);
    if (connection == 0) {
        return GM_EXCEPTION;
    }
    if (IsNotState(connection->GetCurrentState(), "RespawnDelay")) {
        return GM_EXCEPTION;
    }
    connection->SetState("Respawn", true, 0.0f);
    return GM_OK;
}

gmFunctionEntry s_FS_PlayerConnectionLib[] = {
    {"FS_PlayerConnection_Freeze", gmfFS_PlayerConnection_Freeze},
    {"FS_PlayerConnection_Respawn", gmfFS_PlayerConnection_Respawn},
    {"FS_PlayerConnection_FinishRespawnDelay", gmfFS_PlayerConnection_FinishRespawnDelay},
};

// 0x8014A830
void BindFSPlayerConnectionLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FS_PlayerConnectionLib, ARRAY_SIZE(s_FS_PlayerConnectionLib));
}
