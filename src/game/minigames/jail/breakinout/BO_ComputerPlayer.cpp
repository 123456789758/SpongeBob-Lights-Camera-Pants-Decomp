// Breakin' Out: the computer player. It collects inmates at the ropes and takes them to the springpads,
// gets out of the watch lights' way, keeps clear of players winding up a dash and dashes at others. Its
// skill decides how often it gets things right.
// The file name and the names are made up.

#include "game/system/SBLevel.h"
#include "game/minigames/jail/breakinout/BO_ComputerPlayer.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.h"
#include "game/minigames/jail/breakinout/BOWatchlight.h"
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/jail/breakinout/IThink_BO_Watchlight.h"
#include "game/minigames/jail/breakinout/IThink_BO_Player.h"
#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "game/minigames/jail/breakinout/BO_VectorUtil.h"
#include "game/players/IThinkPlayer.h"

#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/World.h"
#include "engine/math/Origin.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "engine/physics/SphereTests.h"
#include "engine/math/FlatDistance.h"

// 0x802253C8, 0x802254D0, 0x802255D8
// Like FindBest, with a filter argument; the best score goes to a_best
template <class K>
GameObjectHandle BO_FindBest(const Array<GameObjectHandle>& a_list, K a_key,
                             float (*a_score)(const GameObjectHandle*, K),
                             bool (*a_better)(const float*, const float*),
                             bool (*a_filter)(const GameObjectHandle*, void*), void* a_filterArg,
                             float* a_best) {
    GameObjectHandle found;
    float foundScore;
    for (unsigned int i = 0; i < a_list.m_size; i++) {
        GameObjectHandle handle = a_list[i];
        if (a_filter == 0 || a_filter(&handle, a_filterArg)) {
            float value = a_score(&handle, a_key);
            if (found.m_value == 0 || a_better(&value, &foundScore)) {
                found = handle;
                foundScore = value;
            }
        }
    }
    if (found.m_value != 0 && a_best != 0) {
        *a_best = foundScore;
    }
    return found;
}

float BO_ScoreEscapeTarget(const GameObjectHandle* a_handle, BO_ComputerPlayer* a_computer);
float BO_ScoreSpringpad(const GameObjectHandle* a_handle, BO_ComputerPlayer* a_computer);
float BO_ScoreRope(const GameObjectHandle* a_handle, BO_ComputerPlayer* a_computer);
bool BO_IsWindingUp(const GameObjectHandle* a_handle, void* a_computer);
bool BO_IsCarrying(const GameObjectHandle* a_handle, void* a_computer);
GameObjectHandle BO_FindNearest(const Array<GameObjectHandle>& a_list, const Vector3* a_position,
                                bool (*a_filter)(const GameObjectHandle*, void*), void* a_filterArg);
GameObjectHandle BO_FindNearestAt(const Array<GameObjectHandle>& a_list, Vector3* a_position,
                                  bool (*a_filter)(const GameObjectHandle*, void*), void* a_filterArg);

// Looked up through a copy of the handle (NULL if the object has been freed)
static inline GameObject* DerefObject(const GameObjectHandle& a_handle) {
    GameObjectHandle handle(a_handle);
    GameObject* object = GetObject(handle);
    if (object != 0) {
        return object;
    }
    return 0;
}

static inline BOPlayer* LookupPlayer(const GameObjectHandle& a_handle) {
    GameObjectHandle handle(a_handle);
    GameObject* object = GetObject(handle);
    if (object != 0) {
        return static_cast<BOPlayer*>(object);
    }
    return 0;
}

// Looked up through the handle itself
static inline GameObject* LookupObject(const GameObjectHandle& a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        return object;
    }
    return 0;
}

static inline IThink_BO_Manager* GetManagerThink(const BO_ComputerPlayer* a_computer) {
    return a_computer->GetPlayer()->GetManager()->GetThink();
}

// Whether its player is by a rope's collection place
static inline bool IsNearDock(const BO_ComputerPlayer* a_computer) {
    return a_computer->GetPlayer()->m_isNearDock;
}

static inline void RotateY(Vector3& a_vector, float a_angle) {
    Vector3 turned;
    RotateVectorAboutY(&turned, &a_vector, a_angle);
    a_vector = turned;
}

static inline BOManager* GetManagerObject(const BO_ComputerPlayer* a_computer) {
    return GetManagerThink(a_computer)->GetManagerObject();
}

static inline Vector3& GetPositionRef(GameObject* a_object) {
    return reinterpret_cast<Vector3&>(a_object->m_frame->modelling.pos);
}

// Inmates in the trolley and on their way in
static inline unsigned int GetCarriedCount(const IThink_BO_Player* a_player) {
    return a_player->m_inmates.m_size + a_player->m_jumpingInmates.m_size;
}

// In front of the plane (1), behind it (2) or on it (0)
static inline int GetPlaneSide(const Plane& a_plane, const Vector3& a_point) {
    float distance = a_plane.DistanceTo(a_point);
    if (distance > 1e-6f) {
        return 1;
    }
    if (distance < -1e-6f) {
        return 2;
    }
    return 0;
}

// From the object to a point
static inline void SetWayFrom(Vector3& a_out, GameObject* a_object, const Vector3& a_point) {
    SetDifference(a_out, a_point, GetPositionRef(a_object));
}

static inline void SetMoved(Vector3& a_out, const Vector3& a_from, const Vector3& a_offset) {
    SetSum(a_out, a_from, a_offset);
}

float g_BO_maxDodgeRadius = 3.0f;
#pragma explicit_zero_data on
float g_BO_minSkill = 0.0f;
#pragma explicit_zero_data reset
float g_BO_maxSkill = 1.0f;

// 0x8021F854
BO_ComputerChoice::BO_ComputerChoice() {
    m_lastActTime = -100.0f;
    m_half = -1;
    m_isOn = true;
}

inline Vector3::Vector3() {}

// 0x8021F870
BO_ComputerPlayer::BO_ComputerPlayer() {
    m_thinkTime = -100.0f;
    m_maxCarry = 0;
    m_wasDashing = false;
    m_toLight = Vector3(0.0f, 0.0f, 0.0f);
    m_time = 0.0f;
    m_giveWayTime = -100.0f;
    m_lastDash = -100.0f;
    m_dodgeClock = -100.0f;
    m_dashHeld = 0.0f;
    m_state = STATE_NONE;
    m_dodge = DODGE_NONE;
    m_stateTime = 0.0f;
    m_nextLightCheck = -100.0f;
    m_nextPick = -100.0f;
    m_lightDistance = 3.4028235e38f;
    m_springpad.m_value = 0;
    m_dodgeMove = Vector3(0.0f, 0.0f, 0.0f);
    m_move = Vector3(0.0f, 0.0f, 0.0f);
    m_smoothedMove = Vector3(0.0f, 0.0f, 0.0f);
}

// 0x8021F964
BO_ComputerPlayer::~BO_ComputerPlayer() {
}

// 0x8021F9D4
// Called once the players exist
void BO_ComputerPlayer::FindOpponents() {
    StartCollecting();
    const Array<GameObjectHandle>& players =
        static_cast<SBLevel*>(g_world)->GetPlayerObjects();
    m_opponents.Resize(players.m_size);
    memcpy(m_opponents.m_data, players.m_data, m_opponents.m_size * sizeof(GameObjectHandle));
    m_opponents.Remove(GetPlayerObject()->m_handle);
}

// 0x8021FAE0
void BO_ComputerPlayer::Update(float a_dt) {
    m_time += a_dt;
    m_buttons = 0;
    if (m_time < m_thinkTime) {
        m_smoothedMove = Vector3(0.0f, 0.0f, 0.0f);
    } else {
        if (GetPlayer()->IsDashing()) {
            m_wasDashing = true;
            if (m_dashTarget.m_value != 0) {
                GameObject* target = GetObject(m_dashTarget);
                m_move = GetPositionRef(target) - GetPositionRef(GetPlayerObject());
                Normalize(m_move);
                m_move *= 3.0f;
            }
            m_lastDash = m_time;
        } else {
            if (m_wasDashing) {
                m_dashTarget.m_value = 0;
            }
            m_wasDashing = false;
            Think(a_dt);
        }
        MovePointTowards(&m_smoothedMove, &m_move, 5.0f * a_dt);
    }
}

// 0x8021FDA4
GameObject* BO_ComputerPlayer::GetPlayerObject() const {
    return DerefObject(m_player);
}

// 0x8021FDF8
IThink_BO_Player* BO_ComputerPlayer::GetPlayer() const {
    return static_cast<IThink_BO_Player*>(DerefObject(m_player)->m_think);
}

// 0x8021FE50
// 0.8 to 1 of full speed, by skill
float BO_ComputerPlayer::GetSpeed() {
    float speed = Lerp(0.8f, 1.0f, GetSkill());
    return sqrtf(m_move.LengthSquared()) > 0.0f ? speed : 0.0f;
}

// 0x8021FF94
const Vector3* BO_ComputerPlayer::GetMoveDirection() {
    if (m_smoothedMove.LengthSquared() < 0.01f) {
        return &g_origin;
    }
    return &m_smoothedMove;
}

// 0x8021FFD4
// A player has started winding up a dash
void BO_ComputerPlayer::TellAllWindUp() {
    SBLevel* level = static_cast<SBLevel*>(g_world);
    for (int i = 0; i < level->GetPlayerObjects().Size(); i++) {
        BOPlayer* player = LookupPlayer(level->GetPlayerObjects()[i]);
        if (player != 0 && player->GetThink() != 0 && player->GetThink()->m_computer != 0) {
            player->GetThink()->m_computer->OnWindUp();
        }
    }
}

// 0x802200A8
// An inmate has climbed far enough down to be collected
void BO_ComputerPlayer::TellAllInmateReady() {
    SBLevel* level = static_cast<SBLevel*>(g_world);
    for (int i = 0; i < level->GetPlayerObjects().Size(); i++) {
        BOPlayer* player = LookupPlayer(level->GetPlayerObjects()[i]);
        if (player != 0 && player->GetThink() != 0 && player->GetThink()->m_computer != 0) {
            player->GetThink()->m_computer->OnInmateReady();
        }
    }
}

// 0x8022017C
// Looks at the lights again
void BO_ComputerPlayer::OnWindUp() {
    m_nextLightCheck = -100.0f;
}

// 0x80220188
// While collecting, picks a rope again
void BO_ComputerPlayer::OnInmateReady() {
    if (m_state == STATE_COLLECT) {
        m_nextPick = -100.0f;
    }
}

// 0x802201A0
void BO_ComputerPlayer::OnCollected() {
    if (m_state == STATE_COLLECT) {
        m_nextPick = -100.0f;
    }
    Delay(1.25f);
}

// 0x802201D8
void BO_ComputerPlayer::OnKnocked() {
    Delay(2.0f);
    m_nextPick = -100.0f;
}

// 0x80220210
bool BO_ComputerPlayer::CanWalk() const {
    if (GetPlayer()->IsDashing() || GetPlayer()->m_state == IThink_BO_Player::STATE_WIND_UP) {
        return false;
    }
    return !HasJustGivenWay();
}

// 0x80220304
bool BO_ComputerPlayer::HasJustGivenWay() const {
    return GetTimeSinceGiveWay() < 1.0f;
}

// 0x80220334
// When two computer players are too close, the one that gave way longest ago gives way
void BO_ComputerPlayer::KeepApart() {
    if (GetTimeSinceGiveWay() < 1.0f) {
        Delay(1.0f);
        return;
    }
    IThink_BO_Player* player = static_cast<BOPlayer*>(GetPlayerObject())->GetThink();
    float reach = player->m_steer.m_probeRange + player->m_steer.m_probeRadius;
    Vector3 position;
    position = *GetPosition();
    float reachSq = reach * reach;
    SBLevel* level = static_cast<SBLevel*>(g_world);
    for (int i = 0; i < level->GetPlayerObjects().Size(); i++) {
        BOPlayer* object = LookupPlayer(level->GetPlayerObjects()[i]);
        if (object != 0 && object->GetThink() != 0 && object->GetThink()->m_computer != 0) {
            BO_ComputerPlayer* other = object->GetThink()->m_computer;
            if (other != this && !(other->GetTimeSinceGiveWay() < 1.0f) &&
                FlatDistanceSqToObject(&other->m_player, &position) < reachSq) {
                if (GetTimeSinceGiveWay() > other->GetTimeSinceGiveWay()) {
                    GiveWay(other);
                } else {
                    other->GiveWay(this);
                }
            }
        }
    }
}

// 0x8022052C
float BO_ComputerPlayer::GetTimeSinceGiveWay() const {
    return m_time - m_giveWayTime;
}

// 0x8022053C
void BO_ComputerPlayer::GiveWay(BO_ComputerPlayer* a_other) {
    m_giveWayTime = m_time;
}

// 0x80220548
// A dodge comes before its state
void BO_ComputerPlayer::Think(float a_dt) {
    PickStartState();
    Dodge(a_dt);
    if (!IsZero(m_dodgeMove)) {
        m_move = m_dodgeMove;
    } else {
        switch (m_state) {
        case STATE_RELEASE:
            UpdateRelease(a_dt);
            break;
        case STATE_COLLECT:
            UpdateCollect(a_dt);
            break;
        }
    }
    m_stateTime += a_dt;
    // In a wind up that nothing holds the button for, holds it for 0.1 s before letting go
    if (!(m_buttons & BUTTON_DASH) && GetPlayer()->m_state == IThink_BO_Player::STATE_WIND_UP) {
        m_dashHeld += a_dt;
        if (m_dashHeld < 0.1f) {
            m_buttons |= BUTTON_DASH;
        }
    } else {
        m_dashHeld = 0.0f;
    }
}

// 0x802206C0
void BO_ComputerPlayer::PickStartState() {
    if (m_state == STATE_NONE) {
        IThink_BO_Player* player = GetPlayer();
        if (player->m_inmates.m_size + player->m_jumpingInmates.m_size != 0) {
            SetState(STATE_RELEASE);
        } else {
            StartCollecting();
        }
    }
}

// 0x80220754
// Takes its inmates to a springpad and lets them go; goes back for more if it has room
void BO_ComputerPlayer::UpdateRelease(float a_dt) {
    if (GetCarriedCount(GetPlayer()) == 0) {
        StartCollecting();
        return;
    }
    float best;
    GameObjectHandle next;
    GameObjectHandle current = m_springpad;
    GameObject* springpad = LookupObject(current);
    bool isKeptBack = false;
    if (m_nextPick - m_time > 0.0f) {
        if (springpad != 0 &&
            static_cast<BOSpringpad*>(springpad)->GetThink()->m_state == IThink_BO_Springpad::STATE_READY) {
            isKeptBack = true;
        } else {
            return;
        }
    }
    if (!UpdateChoice(a_dt, 0.33f + 0.5f, 0.33f + 0.5f, 0.2f, CHOICE_SPRINGPAD)) {
        isKeptBack = true;
    }
    if (!isKeptBack) {
        m_nextPick = 0.33f + m_time + RandRange(0.0f, 0.05f);
    }
    if (springpad != 0) {
        if (static_cast<BOSpringpad*>(springpad)->GetThink()->IsReady()) {
            if (GetPlayer()->IsSpringpadInReach(springpad)) {
                m_move = Vector3(0.0f, 0.0f, 0.0f);
                PressRelease();
                return;
            }
        }
        GoToSpringpad(springpad);
    }
    if (!isKeptBack) {
        if (GetCarriedCount(GetPlayer()) < m_maxCarry) {
            if (GetPlayer()->m_freeSlots.m_size != 0 && GetFractionAlongX() < 0.35f) {
                best = 0.0f;
                PickRope(&best);
                if (best < 200.0f && StartCollecting()) {
                    return;
                }
            }
        }
        if (MakesMistake()) {
            BOManager* manager = GetPlayer()->GetManager();
            unsigned int count = manager->m_springpads.m_size;
            // a level without springpads would divide by zero
#if AVOID_UB
            if (count == 0) {
                return;
            }
#endif
            next = manager->m_springpads.m_data[rand() % count];
        } else {
            BOManager* manager = GetPlayer()->GetManager();
            next = BO_FindBest<BO_ComputerPlayer*>(manager->m_springpads, this, BO_ScoreSpringpad, IsSmaller, 0, 0,
                                                   0);
        }
        GameObject* object = DerefObject(next);
        m_springpad = next;
        GoToSpringpad(object);
    }
}

// 0x80220C14
// Goes to a rope and collects the inmate there
void BO_ComputerPlayer::UpdateCollect(float a_dt) {
    if (GetPlayer()->m_freeSlots.m_size == 0) {
        SetState(STATE_RELEASE);
        return;
    }
    if (GetCarriedCount(GetPlayer()) >= m_maxCarry) {
        SetState(STATE_RELEASE);
        return;
    }
    if (GetsItRight() && GetPlayer()->m_inmates.m_size != 0 && GetFractionAlongX() > 0.55f) {
        SetState(STATE_RELEASE);
        return;
    }
    if (m_rope.m_value != 0) {
        GameObject* rope = GetObject(m_rope);
        if (IsAtRope(rope)) {
            m_move = Vector3(0.0f, 0.0f, 0.0f);
            if (GetPlayer()->IsDocked() &&
                GetManagerThink(this)->HasInmateInReach(rope) &&
                FlipBySkill(0.2f, true)) {
                PressCollect();
            }
        }
    }
    if (!(m_nextPick - m_time > 0.0f) && UpdateChoice(a_dt, 0.33f + 0.5f, 0.33f + 0.5f, 0.2f, CHOICE_ROPE)) {
        m_nextPick = 0.33f + m_time + RandRange(0.0f, 0.05f);
        GameObjectHandle next = PickRope(0);
        GameObject* rope = GetObject(next);
        m_rope = next;
        if (IsAtRope(rope)) {
            m_move = Vector3(0.0f, 0.0f, 0.0f);
        } else {
            GoTo(GetPositionRef(rope));
        }
        if (!GetManagerThink(this)->HasInmateInReach(rope) &&
            GetPlayer()->m_inmates.m_size != 0) {
            SetState(STATE_RELEASE);
        }
    }
}

// 0x802210C8
// Whether its player is by that rope's collection place
bool BO_ComputerPlayer::IsAtRope(GameObject* a_rope) {
    if (IsNearDock(this)) {
        float reachSq = GetManagerThink(this)->GetCollectReachSq();
        return FlatDistanceSquared(GetPositionRef(a_rope), GetPlayer()->m_nearDock.m_position) < reachSq;
    }
    return false;
}

// 0x80221224
// A springpad on the move is met short of the nearest hot spot
void BO_ComputerPlayer::GoToSpringpad(GameObject* a_springpad) {
    if (static_cast<BOSpringpad*>(a_springpad)->GetThink()->m_state == IThink_BO_Springpad::STATE_READY) {
        GoTo(GetPositionRef(a_springpad));
    } else {
        IThink_BO_Manager* manager = GetManagerThink(this);
        Vector3 position = manager->GetNearestHotSpot(&GetPositionRef(a_springpad));
        position.x -= 1.3f * GetRadius();
        GoTo(position);
    }
}

// 0x80221324
// Walks there, dashing at what's in the way of a player that is near the target
void BO_ComputerPlayer::GoTo(const Vector3& a_target) {
    Array<CollisionObject*> ignored;
    GetOtherPlayersCollisions(&ignored, GetPlayerObject()->m_handle);
    CollisionWorld* world = g_world->m_collisionWorld;
    CollisionObject* body = GetCollisionObject(GetPlayerObject());
    CollisionHit hit;
    if (CanDash() && GetsItRight() &&
        world->CastBoxAgainst(body->GetCenter(), &a_target, body->GetExtent(), &hit, &ignored)) {
        float offsetZ = hit.m_object->m_center.z - a_target.z;
        float offsetX = hit.m_object->m_center.x - a_target.x;
        if (sqrtf(offsetX * offsetX + offsetZ * offsetZ) < 1.5f) {
            DashAt(hit.m_object->m_collide->IComponent::m_owner);
        }
    }
    m_move = a_target - *body->GetCenter();
    m_move.y = 0.0f;
}

// 0x802215D4
void BO_ComputerPlayer::PressCollect() {
    m_buttons |= BUTTON_COLLECT;
}

// 0x802215E4
void BO_ComputerPlayer::PressRelease() {
    m_buttons |= BUTTON_RELEASE;
}

// 0x802215F4
// Winds up and dashes at the object; at NULL, at the middle of the play area
void BO_ComputerPlayer::DashAt(GameObject* a_target) {
    Vector3 goal;
    if (a_target != 0) {
        goal = GetPositionRef(a_target);
        m_dashTarget = a_target->m_handle;
    } else {
        goal = Vector3(GetManagerThink(this)->GetMiddle());
        m_dashTarget.m_value = 0;
    }
    m_dodgeMove = goal - *GetPosition();
    Normalize(m_dodgeMove);
    m_dodgeMove *= 3.0f;
    if (GetPlayer()->GetWindUpAmount() > RandRange(0.7f, 1.0f)) {
        m_buttons = 0;
    } else {
        m_buttons |= BUTTON_DASH;
    }
}

// 0x80221920
bool BO_ComputerPlayer::CanDash() const {
    if (m_time - m_lastDash < 2.0f) {
        return false;
    }
    if (GetPlayer()->m_state == IThink_BO_Player::STATE_WIND_UP) {
        return true;
    }
    if (GetPlayer()->m_state == IThink_BO_Player::STATE_NORMAL) {
        return !GetPlayer()->IsDashing();
    }
    return false;
}

// 0x80221A60
const Vector3* BO_ComputerPlayer::GetPosition() const {
    return &GetPositionRef(GetPlayerObject());
}

// 0x80221ABC
// A light has found or left its player. The argument is ignored.
void BO_ComputerPlayer::OnLightChange(bool) {
    Delay(0.75f);
    m_dodgeClock = m_time;
}

// 0x80221AF4
// In a light: sidesteps, or runs behind another player, or dashes off
void BO_ComputerPlayer::DodgeLitLights(float a_dt) {
    if (!UpdateChoice(a_dt, 1.2f, 3.4028235e38f, 0.0f, CHOICE_LIT)) {
        if (m_dodge == DODGE_LIGHT) {
            m_dodge = DODGE_NONE;
            m_dodgeMove = Vector3(0.0f, 0.0f, 0.0f);
        }
        return;
    }
    float best;
    GameObjectHandle other;
    IThink_BO_Player* player = GetPlayer();
    GameObjectHandle first = player->m_lights.m_data[0];
    GameObject* light = LookupObject(first);
    if (!UpdateChoice(a_dt, 0.5f, 3.4028235e38f, 0.0f, CHOICE_ESCAPE)) {
        bool isOtherWay = false;
        if ((float)fmod(m_time - m_dodgeClock, 3.0) > 1.5f) {
            isOtherWay = true;
        }
        DodgeLight(light, isOtherWay);
        return;
    }
    CopyNormalized(m_toLight, GetPositionRef(light) - GetPositionRef(GetPlayerObject()));
    best = 3.4028235e38f;
    other = BO_FindBest<BO_ComputerPlayer*>(m_opponents, this, BO_ScoreEscapeTarget, IsSmaller, 0, 0, &best);
    bool isNearlyCharged = false;
    IThink_BO_Watchlight* think = static_cast<BOWatchlight*>(light)->GetThink();
    if (think->m_radius / think->m_params.m_chargedRadius <= 1.05f) {
        isNearlyCharged = true;
    }
    float reach = 3.5f + GetRadius();
    if (CanDash() && (isNearlyCharged || other.m_value == 0 || best > reach * reach)) {
        DashAt(0);
    } else {
        GameObject* object = GetObject(other);
        CopyNormalized(m_dodgeMove, GetPositionRef(object) - GetPositionRef(GetPlayerObject()));
        m_dodgeMove *= 3.0f;
    }
}

// 0x80222220
// Keeps out of the watch lights' way and away from players
void BO_ComputerPlayer::Dodge(float a_dt) {
    if (GetPlayer()->m_lights.m_size != 0) {
        DodgeLitLights(a_dt);
        return;
    }
    if (!UpdateChoice(a_dt, 0.5f, 3.4028235e38f, 0.2f, CHOICE_AVOID)) {
        m_dodge = DODGE_NONE;
        m_dodgeMove = Vector3(0.0f, 0.0f, 0.0f);
        return;
    }
    bool isNewCheck = true;
    const Array<GameObjectHandle>& watchlights = GetManagerObject(this)->m_watchlights;
    GameObjectHandle nearest = BO_FindNearestAt(watchlights, &GetPositionRef(GetPlayerObject()), 0, 0);
    GameObject* light = DerefObject(nearest);
    if (m_nextLightCheck - m_time > 0.0f) {
        float distance = FlatDistance(GetPositionRef(light), GetPositionRef(GetPlayerObject()));
        if (distance < m_lightDistance - 0.05f) {
            m_lightDistance = distance;
            isNewCheck = false;
        } else {
            return;
        }
    }
    m_nextLightCheck = 0.33f + m_time + RandRange(0.0f, 0.05f);
    m_lightDistance = 3.4028235e38f;
    m_dodge = DODGE_NONE;
    m_dodgeMove = Vector3(0.0f, 0.0f, 0.0f);
    DodgeLight(light, false);
    if (!GetsItRight()) {
        return;
    }
    if (m_dodge == DODGE_NONE) {
        if (GetPlayer()->m_inmates.m_size != 0 || GetPlayer()->HasInmatesJumpingIn()) {
            AvoidPlayers();
        }
    }
    if (m_dodge == DODGE_NONE && (isNewCheck || m_dashTarget.m_value != 0)) {
        DashAtPlayer(&m_dashTarget);
    }
}

static inline Vector3& GetMyPosition(const BO_ComputerPlayer* a_computer) {
    return GetPositionRef(a_computer->GetPlayerObject());
}

static inline float GetSpeedOf(const GameObject* a_light) {
    return Length(static_cast<const BOWatchlight*>(a_light)->GetThink()->m_velocity);
}

// 0x802226E8
// If the light is going to reach it, steps out of its way (a_isOtherWay: to the other side)
bool BO_ComputerPlayer::DodgeLight(const GameObject* a_light, bool a_isOtherWay) {
    Vector3 position(GetMyPosition(this));
    float reach = static_cast<const BOWatchlight*>(a_light)->GetThink()->GetRadius();
    if (static_cast<const BOWatchlight*>(a_light)->GetThink()->m_velocity.LengthSquared() > 0.05f) {
        reach += GetRadius();
    }
    float radius = g_BO_maxDodgeRadius < reach ? g_BO_maxDodgeRadius : reach;
    Vector3 lightPosition(a_light->m_frame->modelling.pos);
    const Vector3& step = static_cast<const BOWatchlight*>(a_light)->GetThink()->m_velocity * 0.35f;
    Vector3 lightNext = lightPosition + step * 1.5f;
    float bodyRadius = BO_GetExtentX(GetPlayerObject()->m_collide->m_object);
    Vector3 nextPosition = PredictObjectPosition(
        0.35f, GetPlayerObject(), static_cast<IMoveBiPed*>(GetPlayerObject()->m_move));
    lightPosition.y = position.y;
    lightNext.y = position.y;
    nextPosition.y = position.y;
    if (MovingSpheresTouch(reinterpret_cast<const Vector3Inline*>(&a_light->m_frame->modelling.pos),
                           reinterpret_cast<const Vector3Inline*>(&lightNext),
                           reinterpret_cast<const Vector3Inline*>(&position),
                           reinterpret_cast<const Vector3Inline*>(&nextPosition), radius, bodyRadius)) {
        m_dodge = DODGE_LIGHT;
        if (GetSpeedOf(a_light) > 1.0f &&
            Dot(static_cast<const BOWatchlight*>(a_light)->GetThink()->m_velocity, position - lightPosition) > 0.0f) {
            float angle = 1.5707964f;
            m_dodgeMove = lightNext - lightPosition;
            if (a_isOtherWay) {
                angle = -angle;
            }
            if (GetTurnAngle2D(m_dodgeMove.x, m_dodgeMove.z, position.x - lightPosition.x,
                               position.z - lightPosition.z) < 0.0f) {
                RotateY(m_dodgeMove, angle);
            } else {
                RotateY(m_dodgeMove, -angle);
            }
        } else {
            m_dodgeMove = position - lightPosition;
        }
        ScaleToLength(m_dodgeMove, 3.0f);
        KeepDodgeInside();
        return true;
    }
    return false;
}

// 0x80222DA0
// Steps aside from a player that is winding up a dash nearby
void BO_ComputerPlayer::AvoidPlayers() {
    Vector3 position(GetPositionRef(DerefObject(m_player)));
    GameObjectHandle nearest = BO_FindNearest(m_opponents, &position, BO_IsWindingUp, this);
    if (nearest.m_value != 0) {
        GameObject* player = GetObject(nearest);
        Vector3 away;
        SetWayFrom(away, player, position);
        float distance = FlatLength(away);
        if (distance < Lerp(2.0f, 4.0f, GetPlayer()->GetWindUpAmount())) {
            Normalize(away);
            Vector3 point;
            SetMoved(point, position, away);
            Vector3 facing(player->m_frame->modelling.at);
            Normalize(facing);
            Plane path(Vector3(-facing.z, 0.0f, facing.x), GetPositionRef(player));
            if (path.DistanceTo(point) < 2.0f * GetRadius()) {
                if (GetPlaneSide(path, point) == 1) {
                    away += path.m_normal;
                } else {
                    away -= path.m_normal;
                }
                Normalize(away);
            }
            m_dodgeMove = away;
            m_dodge = DODGE_PLAYER;
            KeepDodgeInside();
        }
    }
}

// 0x802234B4
// At its last target again, or at a nearby player who is carrying inmates
void BO_ComputerPlayer::DashAtPlayer(const GameObjectHandle* a_target) {
    if (CanDash()) {
        if (a_target->m_value != 0 && a_target->m_value == m_dashTarget.m_value) {
            DashAt(GetObject(*a_target));
        } else {
            GameObjectHandle nearest = BO_FindNearest(m_opponents, &GetPositionRef(GetPlayerObject()), BO_IsCarrying,
                                                      this);
            if (nearest.m_value != 0) {
                GameObject* player = GetObject(nearest);
                if (FlatDistance(GetPositionRef(player), GetPositionRef(GetPlayerObject())) < 2.0f) {
                    DashAt(player);
                }
            }
        }
    }
}

// 0x80223864
// Turns the dodge so that it doesn't run into the edge of the play area
void BO_ComputerPlayer::KeepDodgeInside() {
    if (!IsZero(m_dodgeMove)) {
        Vector3 position(GetPositionRef(GetPlayerObject()));
        Vector3 previous = m_dodgeMove;
        float ahead = 1.0f + GetRadius();
        Vector3 next = position + m_dodgeMove * ahead;
        IThink_BO_Manager* manager = GetManagerThink(this);
        if (next.x < manager->m_minX + 1.2f) {
            m_dodgeMove.x = 0.0f;
        } else if (next.x > manager->m_maxX - 1.2f) {
            m_dodgeMove.x = 0.0f;
        }
        if (!IsZero(m_dodgeMove)) {
            Normalize(m_dodgeMove);
            next = position + m_dodgeMove * ahead;
        }
        if (next.z < manager->m_minZ + 1.2f) {
            m_dodgeMove.z = 0.0f;
        } else if (next.z > manager->m_maxZ - 1.2f) {
            m_dodgeMove.z = 0.0f;
        }
        if (m_dodgeMove.LengthSquared() < 0.01f) {
            if (fabsf(previous.x) < fabsf(previous.z)) {
                if (position.x < 0.5f * (manager->m_minX + manager->m_maxX)) {
                    m_dodgeMove.x = 1.0f;
                } else {
                    m_dodgeMove.x = -1.0f;
                }
            } else {
                if (position.z < 0.5f * (manager->m_maxZ + manager->m_minZ)) {
                    m_dodgeMove.z = 1.0f;
                } else {
                    m_dodgeMove.z = -1.0f;
                }
            }
        }
        Normalize(m_dodgeMove);
        m_dodgeMove *= 3.0f;
    }
}

// 0x80223E04
// Its player's collision radius
float BO_ComputerPlayer::GetRadius() {
    return GetCollisionRadius(GetPlayerObject()->m_collide->m_object);
}

// 0x80223E74
// The best rope to go to, or with a slip its own or any
GameObjectHandle BO_ComputerPlayer::PickRope(float* a_best) {
    if (MakesMistake()) {
        if (GetPlayer()->IsDocked()) {
            return GetPlayer()->m_dock.m_rope;
        }
        BOManager* manager = GetPlayer()->GetManager();
        unsigned int count = manager->m_ropes.m_size;
        // a level without ropes would divide by zero
#if AVOID_UB
        if (count == 0) {
            return GameObjectHandle();
        }
#endif
        return manager->m_ropes.m_data[rand() % count];
    }
    BOManager* manager = GetPlayer()->GetManager();
    return BO_FindBest<BO_ComputerPlayer*>(manager->m_ropes, this, BO_ScoreRope, IsSmaller, 0, 0, a_best);
}

// 0x80224070
// How far across the play area its player is, 0 to 1
float BO_ComputerPlayer::GetFractionAlongX() const {
    IThink_BO_Manager* manager = GetManagerThink(this);
    return (GetPositionRef(GetPlayerObject()).x - manager->m_minX) / (manager->m_maxX - manager->m_minX);
}

// 0x80224150
// A player to run to (lowest is best): near, and on the far side from the light
float BO_ScoreEscapeTarget(const GameObjectHandle* a_handle, BO_ComputerPlayer* a_computer) {
    BOPlayer* player = LookupPlayer(*a_handle);
    if (player->GetThink()->m_lights.m_size != 0) {
        return 200.0f;
    }
    Vector3 way;
    SetDifference(way, GetPositionRef(a_computer->GetPlayerObject()), GetPositionRef(player));
    float towardsLight = Dot(way, a_computer->m_toLight) / sqrtf(way.LengthSquared());
    float away = 0.5f * (1.0f - towardsLight);
    float score = (1.0f + away) * sqrtf(way.x * way.x + way.z * way.z);
    return score * score;
}

// 0x80224458
// Lowest is best: near, then those another player can use, then the busy ones
float BO_ScoreSpringpad(const GameObjectHandle* a_handle, BO_ComputerPlayer* a_computer) {
    GameObjectHandle handle = *a_handle;
    GameObject* springpad = LookupObject(handle);
    GameObject* player = a_computer->GetPlayerObject();
    float distance = FlatDistance(GetPositionRef(springpad), GetPositionRef(player));
    if (!static_cast<BOSpringpad*>(springpad)->GetThink()->IsReady()) {
        return 400.0f + distance;
    }
    if (LookupPlayer(BO_FindNearestAt(a_computer->m_opponents, &GetPositionRef(springpad), 0, 0))
        ->GetThink()->IsSpringpadInReach(springpad)) {
        return 200.0f + distance;
    }
    return distance;
}

// 0x802246C8
// Lowest is best: near, then those with no inmate, then those with a player by them
float BO_ScoreRope(const GameObjectHandle* a_handle, BO_ComputerPlayer* a_computer) {
    GameObject* rope = GetObject(*a_handle);
    GameObject* player = a_computer->GetPlayerObject();
    float distance = FlatDistance(GetPositionRef(rope), GetPositionRef(player));
    GameObjectHandle nearest = BO_FindNearestAt(a_computer->m_opponents, &GetPositionRef(rope), 0, 0);
    GameObject* other = GetObject(nearest);
    if (FlatDistance(GetPositionRef(other), GetPositionRef(rope)) < 1.5f) {
        return 400.0f + distance;
    }
    if (!GetManagerThink(a_computer)->HasInmateInReach(rope)) {
        return 200.0f + distance;
    }
    return distance;
}

// 0x80224A5C
bool BO_IsWindingUp(const GameObjectHandle* a_handle, void* a_computer) {
    return static_cast<BOPlayer*>(DerefObject(*a_handle))->GetThink()->m_state == IThink_BO_Player::STATE_WIND_UP;
}

// 0x80224AD4
bool BO_IsCarrying(const GameObjectHandle* a_handle, void* a_computer) {
    return static_cast<BOPlayer*>(DerefObject(*a_handle))->GetThink()->m_inmates.m_size != 0;
}

// 0x80224B4C
// Goes for inmates, unless it already carries all it may
bool BO_ComputerPlayer::StartCollecting() {
    if (m_maxCarry != 0) {
        IThink_BO_Player* player = GetPlayer();
        if (player->m_inmates.m_size + player->m_jumpingInmates.m_size >= m_maxCarry) {
            return false;
        }
    }
    SetState(STATE_COLLECT);
    return true;
}

// 0x80224BE8
// Collecting, it decides how many to carry: 1, 2 or 3
void BO_ComputerPlayer::SetState(int a_state) {
    if (m_state != a_state) {
        switch (m_state) {
        case STATE_COLLECT:
            m_rope.m_value = 0;
            break;
        case STATE_RELEASE:
            m_springpad.m_value = 0;
            break;
        }
        switch (a_state) {
        case STATE_COLLECT:
            if (!FlipBySkill(0.2f, true)) {
                m_maxCarry = 1;
            } else if (!FlipBySkill(0.0f, true)) {
                m_maxCarry = 2;
            } else {
                m_maxCarry = 3;
            }
            break;
        }
        m_state = a_state;
        m_stateTime = 0.0f;
        Delay(1.0f);
        m_nextPick = -100.0f;
    }
}

// 0x80224CD0
// Waits before the next thought (less with more skill), at most every 2 s
void BO_ComputerPlayer::Delay(float a_time) {
    if (m_time - m_thinkTime < 2.0f) {
        return;
    }
    float delay = a_time * RandRange(0.0f, 1.0f - GetSkill());
    m_thinkTime = m_time + delay;
}

// 0x80224D84
// Rarer with more skill
bool BO_ComputerPlayer::MakesMistake() {
    return RandomFlipToTrue(GetSkill(), 0.0f);
}

// 0x80224DAC
// Likelier with more skill
bool BO_ComputerPlayer::GetsItRight() {
    return RandomFlipToFalse(GetSkill(), 0.0f);
}

// 0x80224DD4
// RandomFlip with its skill
bool BO_ComputerPlayer::FlipBySkill(float a_bias, bool a_value) {
    return RandomFlip(a_value, GetSkill(), a_bias);
}

// 0x80224E18
// 0 to 1
float BO_ComputerPlayer::GetSkill() {
    return Clamp(GetPlayer()->GetSkill(), g_BO_minSkill, g_BO_maxSkill);
}

// 0x80224EAC
// Decides afresh whether to act every a_period (by skill), and in any case after a_offTime without
bool BO_ComputerPlayer::UpdateChoice(float a_dt, float a_period, float a_offTime, float a_bias, int a_choice) {
    int half;
    if ((float)fmod(m_time, 2.0f * a_period) < a_period) {
        half = 0;
    } else {
        half = 1;
    }
    if (m_choices[a_choice].m_half != half) {
        m_choices[a_choice].m_half = half;
        m_choices[a_choice].m_isOn = FlipBySkill(a_bias, true);
    }
    if (m_choices[a_choice].m_isOn) {
        m_choices[a_choice].m_lastActTime = m_time;
    } else if (m_time - m_choices[a_choice].m_lastActTime > a_offTime) {
        m_choices[a_choice].m_isOn = true;
    }
    return m_choices[a_choice].m_isOn;
}

// 0x80225024
void BO_ComputerPlayer::Init(const GameObjectHandle* a_player) {
    m_player = *a_player;
    m_thinkTime = RandRange(0.0f, Lerp(0.5f, 1.2f, GetSkill()));
}

// 0x8022511C
// Where the object will be in a_time, going the way it faces at its mover's speed
Vector3 PredictObjectPosition(float a_time, GameObject* a_object, IMoveBiPed* a_mover) {
    Vector3 position(0.0f, 0.0f, 0.0f);
    if (a_object != 0) {
        position = GetPositionRef(a_object);
        if (a_mover != 0) {
            float speed = a_mover->GetSpeed();
            Vector3 facing(a_object->m_frame->modelling.at);
            Normalize(facing);
            position += facing * speed * a_time;
        }
    }
    return position;
}

// 0x80225330
GameObjectHandle BO_FindNearest(const Array<GameObjectHandle>& a_list,
                                const Vector3* a_position,
                                bool (*a_filter)(const GameObjectHandle*, void*), void* a_filterArg) {
    return BO_FindBest<const Vector3*>(a_list, a_position, DistanceSqToObject, IsSmaller, a_filter, a_filterArg, 0);
}

// 0x8022537C
// The same for a position that isn't const
GameObjectHandle BO_FindNearestAt(const Array<GameObjectHandle>& a_list, Vector3* a_position,
                                  bool (*a_filter)(const GameObjectHandle*, void*), void* a_filterArg) {
    return BO_FindBest<Vector3*>(
        a_list, a_position,
        reinterpret_cast<float (*)(const GameObjectHandle*, Vector3*)>(DistanceSqToObject),
        IsSmaller, a_filter, a_filterArg, 0);
}
