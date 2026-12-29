// Jellyfish Jamboree: The computer player. It chases jellyfish and nets them, keeps away from the ones
// that would zap it and from whirlpools, takes its jellyfish to the extractor (finding a path if it
// can't walk straight there) and slings jellyfish at other players.
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)).

#include "engine/macros.h"
#include "game/system/SBLevel.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJExtractor.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.h"
#include "game/util/MotionUtil.h"
#include "game/util/Geometry2D.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Extractor.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayer.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJWhirlpool.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Whirlpool.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/Origin.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <stdlib.h>

// The height paths are checked at (IThink_JJ_Manager.cpp)
extern const float g_jjPathHeight;

// The defaults of the values read from the script, and the range skill is kept in
static float s_extractorReturnOffset = 1.1f;
static float s_maxSwipeTargetingError = 1.0f;
static float s_slingReturnPlayerAngle = 45.0f;
static float s_maxReturnTargetingError = 1.0f;
static float s_minJellyfishPursueTime = 0.4f;
#pragma explicit_zero_data on
static float s_minSkill = 0.0f;
#pragma explicit_zero_data reset
static float s_maxSkill = 1.0f;

static inline void ZeroVector(Vector3& vector) {
    vector.x = vector.y = vector.z = 0.0f;
}

// Sets out to the vector made one long (zero if it's zero)
static inline void SetNormalized(Vector3& out, const Vector3& vector) {
    float length = Length(vector);
    if (length == 0.0f) {
        out.x = out.y = out.z = 0.0f;
    } else {
        out = vector * (1.0f / length);
    }
}

// The distance without the height; z before x here, unlike FlatDistance.h's
inline float JJ_FlatDistance(const Vector3& from, const Vector3& to) {
    float dz = from.z - to.z;
    float dx = from.x - to.x;
    return sqrtf(dx * dx + dz * dz);
}

// The object of a handle (NULL if it's been freed)
inline GameObject* JJ_GetObjectOf(const GameObjectHandle& a_handle) {
    GameObjectHandle handle(a_handle);
    GameObject* object = GetObject(handle);
    return object != 0 ? object : 0;
}

// The computer player's player object
static inline GameObject* JJ_PlayerObjectOf(const JJBot* a_bot) {
    return a_bot->GetPlayerObject();
}

// A waypoint's position
static inline const Vector3& WaypointPosition(const Waypoint& waypoint) {
    return reinterpret_cast<const Vector3&>(waypoint);
}

static inline void ClearVector(Vector3& vector) {
    vector.x = 0.0f;
    vector.y = 0.0f;
    vector.z = 0.0f;
}

inline Vector3::Vector3() {}

// 0x801AB774
// Starts as yes
JJBotDecision::JJBotDecision() : m_lastTrueTime(-100.0f), m_halfPeriod(-1), m_isTrue(true) {
}

// 0x801AB790
JJBot::JJBot() {
    m_extractorReturnOffset = 0.0f;
    m_maxSwipeTargetingError = 0.0f;
    m_slingReturnPlayerAngle = 0.0f;
    m_maxReturnTargetingError = 0.0f;
    m_minJellyfishPursueTime = 0.0f;
    m_bumpTime = 0.0f;
    m_bumpIgnoreTime = 0.0f;
    m_state = JJ_BOT_OFF;
    m_player.m_value = 0;
    m_targetJellyfish.m_value = 0;
    unk358 = 0.0f;
    m_lastDodgeTime = -100.0f;
    ClearVector(m_lastDodgeDirection);
    m_stateTime = 0.0f;
    m_time = 0.0f;
    m_stuckTime = 0.0f;
    ClearVector(m_recentMove);
    ClearVector(m_moveSum);
    m_moveIndex = 0;
    for (unsigned int i = 0; i < 60; i++) {
        ClearVector(m_moveHistory[i]);
    }
    m_skipMove = true;
    m_pressSwipe = false;
    m_holdsSling = false;
    unkA = false;
    m_holdStill = false;
    m_minPursueTime = 0.0f;
    m_pathIndex = -1;
    m_destination.x = m_destination.y = m_destination.z = 0.0f;
    m_isPathRequested = false;
    m_bumpedPlayer.m_value = 0;
    m_retargetTime = 0.0f;
    m_moveDelay = 0.0f;
    ClearVector(m_lastAim);
    m_aimError = 0.0f;
}

// 0x801ABA14
void JJBot::SetPlayer(const GameObjectHandle* a_player) {
    m_player = *a_player;
    ReadProperties();
}

// The computer player's position, without the height
static inline Vector3 PositionOfBot(const JJBot* bot)
{
    Vector3 position = bot->GetPosition();
    return position;
}

// 0x801ABA3C
void JJBot::Update(float a_deltaTime, bool a_isFree) {
    if (GetPlayerThink() != 0 && GetPlayerThink()->m_whirlpool.HasOccupant()) {
        StopMoving();
    }
    if (!m_skipMove) {
        IMove* mover = GetPlayerObject()->m_move;
        Vector3 position = PositionOfBot(this);
        Vector3 lastPosition = mover->GetPosition();
        lastPosition.y = 0.0f;
        Vector3 moved(position.x - lastPosition.x, position.y - lastPosition.y, position.z - lastPosition.z);
        if (m_moveIndex == 0) {
            m_recentMove = m_moveSum;
            ClearVector(m_moveSum);
        }
        m_moveIndex = (m_moveIndex + 1) % ARRAY_SIZE(m_moveHistory);
        m_recentMove -= m_moveHistory[m_moveIndex];
        m_recentMove += moved;
        m_moveSum += moved;
        m_moveHistory[m_moveIndex] = moved;
    }
    m_skipMove = false;
    m_holdStill = false;
    m_pressSwipe = false;
    m_holdsSling = false;
    unkA = false;
    m_stateTime += a_deltaTime;
    m_time += a_deltaTime;
    if (!a_isFree) {
        GetPlayerObject()->m_move->SetFlags(0);
        SetState(JJ_BOT_LOOK);
    } else {
        if (GetPlayerThink()->m_netAction == JJ_NET_SLING_PULL) {
            SetState(JJ_BOT_SLING);
        }
        if (m_state != JJ_BOT_SLING) {
            LookForDanger(a_deltaTime);
        }
        switch (m_state) {
        case JJ_BOT_LOOK:
            LookForAction(a_deltaTime);
            break;
        case JJ_BOT_CHASE:
            ChaseJellyfish(a_deltaTime);
            break;
        case JJ_BOT_SLING:
            StepSling(a_deltaTime);
            break;
        case JJ_BOT_RETURN:
            ReturnToExtractor(a_deltaTime);
            break;
        }
        if (m_holdStill) {
            IMove* mover = GetPlayerObject()->m_move;
            if (mover != 0 && mover->GetFlags() == MOVE_STATE_TO_TARGET) {
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            }
        }
    }
    if (m_state != JJ_BOT_SLING) {
        HandleBump(a_deltaTime);
        FollowPath(static_cast<IMoveBiPed*>(GetPlayerObject()->m_move));
    }
}

// 0x801ABDD8
void JJBot::StepSling(float a_deltaTime) {
    IMove* mover = GetPlayerObject()->m_move;
    bool isAimed = false;
    Vector3 facing(GetPlayerObject()->m_frame->modelling.at);
    facing.y = 0.0f;
    Normalize(facing);
    Vector3 aimPoint;
    ZeroVector(aimPoint);
    bool canAim = AimAtExtractor(&Vector3(facing), &aimPoint, 0.0f);
    aimPoint.x += m_aimError;
    Vector3 toAim = aimPoint - GetPosition();
    toAim.y = 0.0f;
    Normalize(toAim);
    bool isOnTarget = false;
    if (fabsf(AngleBetween(&facing, &toAim)) <= 0.1f) {
        isOnTarget = true;
    } else {
        bool isUnset = m_lastAim.x == 0.0f && m_lastAim.y == 0.0f && m_lastAim.z == 0.0f;
        if (!isUnset) {
            float toLastAim = AngleBetween(&facing, &m_lastAim);
            float fromLastAim = AngleBetween(&m_lastAim, &toAim);
            if (fabsf(toLastAim) <= 0.1f && fabsf(fromLastAim) <= 0.1f) {
                isOnTarget = true;
            }
        }
    }
    if (canAim) {
        m_lastAim = toAim;
    } else {
        ClearVector(m_lastAim);
    }
    if (isOnTarget && canAim) {
        isAimed = true;
    } else {
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        GoTo(&aimPoint, JJ_BOT_MOVE_EXTRACTOR, false);
    }
    float minTime = GetPlayerThink()->m_minNetSlingReleaseTime;
    bool isPulledEnough = GetPlayerThink()->m_netActionTime > minTime;
    if (isPulledEnough && m_stateTime >= 1.0f && isAimed) {
        SetState(JJ_BOT_LOOK);
        GetPlayerObject()->m_move->SetFlags(0);
    } else {
        m_holdsSling = true;
        StopIfMoving();
    }
}

// 0x801AC350
void JJBot::LookForDanger(float a_deltaTime) {
    if (!UpdateDecision(0, a_deltaTime, 0.5f, 3.4028235e38f, 0.2f)) {
        return;
    }
    Vector3 position = PositionOf(GetPlayerObject());
    Vector3 away(0.0f, 0.0f, 0.0f);
    Vector3 awayFromZappers(0.0f, 0.0f, 0.0f);
    int count = 0;
    GameObject* manager = JJ_GetPlayerThink(GetPlayerObject())->GetManagerObject();
    IThink_JJ_Manager* think = JJ_GetManagerThink(manager);
    GameObject* zapper = 0;
    for (unsigned int i = 0; i < think->m_zappingJellyfish.m_size; i++) {
        GameObject* jellyfish = JJ_GetObjectOf(think->m_zappingJellyfish.m_data[i]);
        if (jellyfish != 0 && JJ_GetJellyfishThink(jellyfish)->IsZapping(GetPlayerObject())) {
            Vector3 jellyfishPosition = PositionOf(jellyfish);
            IThink_JJ_Jellyfish* jellyfishThink = JJ_GetJellyfishThink(jellyfish);
            float reach = 1.1f * jellyfishThink->m_playerZapDistanceLimit;
            Vector3 offset = position - jellyfishPosition;
            float distance = sqrtf(offset.x * offset.x + offset.z * offset.z);
            if (distance < 2.0f * reach) {
                awayFromZappers += offset;
                if (distance < reach) {
                    away += offset;
                    count++;
                    zapper = jellyfish;
                }
            }
        }
    }
    IThink_JJ_Manager* whirlpoolThink = JJ_GetManagerThink(manager);
    float margin = 2.0f;
    if (m_moveMode == JJ_BOT_MOVE_DODGE) {
        margin += 1.5f;
    }
    for (IThink_JJ_WhirlpoolList::Iterator it(whirlpoolThink->m_whirlpools); it.IsValid(); it.Next()) {
        GameObject* whirlpool = JJ_GetObjectOf(it.m_node->m_whirlpool);
        float reach = JJ_GetWhirlpoolThink(whirlpool)->GetRadiusFor(JJ_PlayerObjectOf(this));
        Vector3 offset;
        SetDifference(offset, position, PositionOf(whirlpool));
        if (sqrtf(offset.x * offset.x + offset.z * offset.z) < reach + margin) {
            away += offset;
            count++;
        }
    }
    bool isNetting = false;
    if (RollSkill() && count == 1 && zapper != 0 && GetPlayerThink()->GetNetRoom() != 0) {
        float zapTime = JJ_GetJellyfishThink(zapper)->GetZapTimeLeft();
        Vector3 facing(GetPlayerObject()->m_frame->modelling.at);
        if (zapTime >= 0.5f && facing.x * away.x + facing.y * away.y + facing.z * away.z < 0.0f) {
            isNetting = true;
            if (!(m_targetJellyfish == zapper->m_handle)) {
                StartChase(zapper);
                return;
            }
        }
    }
    if (count > 0 && !isNetting) {
        away *= 1.0f / count;
        if (IsZero(away)) {
            away.z = 1.0f;
        }
        Normalize(away);
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        mover->SetFlags(MOVE_STATE_TO_TARGET | MOVE_STATE_TURN_TO_TARGET);
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        Normalize(away);
        Vector3 target = GetPosition() + away;
        GoTo(&target, JJ_BOT_MOVE_DODGE, true);
        m_lastDodgeTime = m_time;
        m_lastDodgeDirection = away;
        Normalize(m_lastDodgeDirection);
    } else if (count == 0) {
        if (!IsZero(awayFromZappers)) {
            IMoveBiPed* mover =
                static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
            Vector3 target;
            if (mover->HasScriptFlags(MOVE_OPT_DIRECTION)) {
                target = *mover->GetTarget();
            } else {
                target = *mover->GetTarget() - GetPosition();
            }
            awayFromZappers.y = 0.0f;
            target.y = 0.0f;
            if (Dot(target, awayFromZappers) <= 0.0f) {
                m_holdStill = true;
            }
        } else if (m_moveMode == JJ_BOT_MOVE_DODGE) {
            StopMoving();
        }
    }
}

// 0x801ACE58
bool JJBot::AimAtExtractor(Vector3* a_direction, Vector3* a_aim, float a_margin) {
    Normalize(a_direction);
    IThink_JJ_Player* part = GetPlayerThink();
    float flightTime = 0.0f;
    GameObject* extractor = GetPlayerThink()->GetExtractorObject();
    if (a_direction->z < -0.02f) {
        GameObject* player = GetPlayerObject();
        float distanceZ = extractor->m_frame->modelling.pos.z - player->m_frame->modelling.pos.z;
        if (distanceZ < 0.0f) {
            unsigned int count = part->m_netJellyfish.m_size;
            flightTime = fabsf(distanceZ / (a_direction->z * part->GetLaunchSpeed(count != 0 ? count - 1 : 0)));
        }
    }
    *a_aim = JJ_GetExtractorThink(extractor)->GetPositionIn(flightTime, true);
    bool isInRange = false;
    if (a_aim->x >= part->m_acceptableReturnRangeXMin && a_aim->x <= part->m_acceptableReturnRangeXMax - a_margin) {
        isInRange = true;
    }
    return isInRange;
}

// 0x801AD0EC
Vector3 JJBot::GetExtractorFront(float a_distance) {
    JJExtractor* extractor = static_cast<JJExtractor*>(GetPlayerThink()->GetExtractorObject());
    Vector3 position = PositionOf(extractor);
    if (a_distance != 0.0f) {
        Vector3 direction = extractor->m_homeDirection;
        Normalize(direction);
        position = position + direction * a_distance;
    }
    position.y = 0.0f;
    return position;
}

// 0x801AD280
void JJBot::ReturnToExtractor(float a_deltaTime) {
    IMove* mover = GetPlayerObject()->m_move;
    if (!GetPlayerThink()->HasJellyfish()) {
        SetState(JJ_BOT_LOOK);
        return;
    }
    bool isReady = HasClearSling();
    if (m_stateTime >= 8.0f) {
        isReady = true;
    }
    if (isReady) {
        m_holdsSling = true;
        StopIfMoving();
    } else {
        m_moveDelay -= a_deltaTime;
        if (!(m_moveDelay > 0.0f)) {
            m_moveDelay = 0.35f;
            Vector3 front = GetExtractorFront(m_extractorReturnOffset);
            GoTowards(&front, JJ_BOT_MOVE_EXTRACTOR, false, a_deltaTime, 0.0f);
            mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        }
    }
}

// 0x801AD3FC
void JJBot::StopMoving() {
    if (m_moveMode != JJ_BOT_MOVE_NONE) {
        IMove* mover = GetPlayerObject()->m_move;
        m_moveMode = JJ_BOT_MOVE_NONE;
        mover->SetFlags(0);
        m_stuckTime = 0.0f;
        ForgetPath();
    }
}

// 0x801AD464
bool JJBot::CanGoStraightTo(const Vector3* a_target, bool a_isZoneCheck, float a_radius) {
    if (GetPlayerObject()->m_world->m_collisionWorld == 0) {
        return false;
    }
    if (GetPlayerThink() != 0 && GetPlayerThink()->GetManagerObject() != 0 &&
        JJ_GetManagerThink(GetPlayerThink()->GetManagerObject()) != 0) {
        Vector3 start = PositionOf(GetPlayerObject());
        start.y += g_jjPathHeight;
        bool isHit = false;
        JJ_GetManagerThink(GetPlayerThink()->GetManagerObject())
            ->ClipPath(a_radius, GetPlayerThink(), start, *a_target, a_isZoneCheck, &isHit);
        return !isHit;
    }
    return false;
}

// 0x801AD5B0
void JJBot::GoTowards(const Vector3* a_target, int a_move, bool a_isAlwaysShort, float a_deltaTime,
                      float a_stopDistance) {
    IMove* mover = GetPlayerObject()->m_move;
    if (GetPlayerObject()->m_world->m_collisionWorld != 0) {
        float height = GetPlayerObject()->m_frame->modelling.pos.y;
        height += g_jjPathHeight;
        Vector3 destination = *a_target;
        destination.y = height;
        Vector3 direction(0.0f, 0.0f, 0.0f);
        Vector3 position = PositionOf(GetPlayerObject());
        if (a_stopDistance != 0.0f) {
            Vector3 toTarget(a_target->x - position.x, a_target->y - position.y, a_target->z - position.z);
            if (a_isAlwaysShort || sqrtf(toTarget.LengthSquared()) >= a_stopDistance) {
                Normalize(toTarget);
                destination -= toTarget * a_stopDistance;
            }
        }
        if (m_moveMode != JJ_BOT_MOVE_NONE && !IsNewDestination(&destination, a_move)) {
            if (sqrtf(m_recentMove.LengthSquared()) < 0.5f || mover->GetFlags() == 0) {
                if (m_stuckTime > 1.0f) {
                    mover->SetFlags(0);
                    return;
                }
                m_stuckTime += a_deltaTime;
            }
        }
        if (!(sqrtf((position - destination).LengthSquared()) < 0.4f)) {
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            if (GetPlayerThink() != 0 && GetPlayerThink()->GetManagerObject() != 0 && a_move != JJ_BOT_MOVE_EXTRACTOR) {
                IThink_JJ_Manager* think = JJ_GetManagerThink(GetPlayerThink()->GetManagerObject());
                if (think != 0 && think->IsBlocked(&destination, GetPlayerThink())) {
                    Vector3 wanted = destination;
                    direction = destination - position;
                    destination = think->ClipPath(0.05f, GetPlayerThink(), position, wanted, true, 0);
                    Vector3 unit(0.0f, 0.0f, 0.0f);
                    SetNormalized(unit, direction);
                    destination -= unit * 0.3f;
                    if (Dot(destination - position, wanted - position) < 0.0f) {
                        return;
                    }
                }
            }
            if (!(sqrtf((position - destination).LengthSquared()) < 0.4f)) {
                GoTo(&destination, a_move, true);
            }
        }
    }
}

// 0x801ADF8C
void JJBot::ChaseJellyfish(float a_deltaTime) {
    if (m_moveMode == JJ_BOT_MOVE_DODGE) {
        m_targetJellyfish.m_value = 0;
        return;
    }
    GameObject* nearest = 0;
    m_retargetTime += a_deltaTime;
    if (m_targetJellyfish.m_value == 0 || (m_retargetTime >= 0.4f && RollSkill())) {
        m_retargetTime = 0.0f;
        nearest = FindJellyfish();
    }
    if (nearest != 0 && !(nearest->m_handle == m_targetJellyfish)) {
        StartChase(nearest);
    } else if (!JJ_IsCatchable(&m_targetJellyfish, this)) {
        SetState(JJ_BOT_LOOK);
        return;
    }
    m_moveDelay -= a_deltaTime;
    if (!(m_moveDelay > 0.0f)) {
        m_moveDelay = 0.35f;
        GameObject* player = GetPlayerObject();
        IMove* mover;
        IThink_JJ_Player* part = GetPlayerThink();
        GameObject* jellyfish = JJ_GetObjectOf(m_targetJellyfish);
        mover = player->m_move;
        if (jellyfish != 0) {
            if (ShouldReturn(jellyfish) && HasClearSling()) {
                SetState(JJ_BOT_LOOK);
                return;
            }
            Vector3 position;
            Vector3 jellyfishPosition;
            if (JJ_GetJellyfishThink(jellyfish)->IsLaunched()) {
                jellyfishPosition = JJ_PredictPosition(jellyfish, static_cast<IMoveFly*>(jellyfish->m_move), 0.1f);
            } else {
                jellyfishPosition = PositionOf(jellyfish);
            }
            position = PositionOf(player);
            float distance = JJ_FlatDistance(position, jellyfishPosition);
            float spread = m_maxSwipeTargetingError * (1.0f - GetSkill());
            Vector3 target = JJ_SpreadTarget(&jellyfishPosition, &position, spread, 1.0f);
            if (distance >= 0.3f) {
                float stopDistance = 0.0f;
                if (!JJ_GetJellyfishThink(jellyfish)->IsLaunched()) {
                    JJPlayer* jjPlayer = part->GetJJPlayer();
                    stopDistance = 0.5f * jjPlayer->m_poleLength;
                }
                GoTowards(&target, JJ_BOT_MOVE_CHASE, false, a_deltaTime, stopDistance);
            } else if (mover->GetFlags() == 0) {
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                mover->SetScriptFlags(MOVE_OPT_UNSCALED);
                GoTo(&target, JJ_BOT_MOVE_CHASE, false);
            }
            bool isClear = true;
            if (RollSkill()) {
                isClear = CanGoStraightTo(&jellyfishPosition, false, 0.15f);
            }
            float netRadius = sqrtf(part->GetNetRadiusSq());
            float swipeReach = part->GetSwipeReach(true);
            float poleLength = part->GetJJPlayer()->m_poleLength;
            if (isClear || distance <= poleLength) {
                float sideReach = netRadius + RandRange(-spread, spread);
                Vector3 flatTarget(jellyfishPosition.x, 0.0f, jellyfishPosition.z);
                if (IsInReach(flatTarget, swipeReach, sideReach)) {
                    m_pressSwipe = true;
                }
            }
        }
    }
}

// 0x801AE67C
bool JJBot::HasClearSling() {
    GameObject* manager = GetPlayerThink()->GetManagerObject();
    SBLevel* world = static_cast<SBLevel*>(manager->m_world);
    if (JJ_GetPlayerThink(GetPlayerObject())->GetExtractorObject() == 0) {
        return true;
    }
    Vector3 front = GetExtractorFront(0.0f);
    Vector3 position = GetPosition();
    Vector3 toFront = front - position;
    toFront.y = 0.0f;
    if (Length(toFront) < 2.0f) {
        return true;
    }
    if (RollMistake()) {
        return !(rand() % 2);
    }
    for (IThink_JJ_WhirlpoolList::Iterator it(JJ_GetManagerThink(manager)->m_whirlpools); it.IsValid(); it.Next()) {
        GameObject* whirlpool = JJ_GetObjectOf(it.m_node->m_whirlpool);
        if (whirlpool != 0) {
            float radius = JJ_GetWhirlpoolThink(whirlpool)->GetRadius();
            Vector3 whirlpoolPosition = PositionOf(whirlpool);
            whirlpoolPosition.y = 0.0f;
            if (IsAheadWithin(&position, &toFront, &whirlpoolPosition, Length(toFront), 0.2f + radius)) {
                return false;
            }
        }
    }
    for (unsigned int i = 0; i < world->m_playerObjects.m_size; i++) {
        GameObjectHandle handle = JJ_GetHandle(world->m_playerObjects, i);
        if (handle.m_value != 0) {
            GameObject* other = JJ_GetObjectOf(handle);
            if (other != 0 && !(other->m_handle == m_player)) {
                GameObject* extractor = JJ_GetPlayerThink(other)->GetExtractorObject();
                if (extractor != 0) {
                    Vector3 extractorPosition = PositionOf(extractor);
                    extractorPosition.y = 0.0f;
                    float radius = JJ_GetExtractorThink(extractor)->GetRange();
                    if (IsAheadWithin(&position, &toFront, &extractorPosition, Length(toFront), 0.2f + radius)) {
                        return false;
                    }
                }
            }
        }
    }
    CollisionWorld* collision;
    IThink_JJ_Player* part = GetPlayerThink();
    if (part->HasJellyfish()) {
        GameObject* jellyfish = JJ_GetObjectOf(part->m_netJellyfish.m_data[0]);
        collision = GetPlayerObject()->m_world->m_collisionWorld;
        if (jellyfish != 0 && JJ_GetJellyfishThink(jellyfish) != 0 && collision != 0) {
            Vector3 start = position;
            Vector3 end = front;
            start.y = part->GetNetPosition().y;
            end.y = JJ_GetJellyfishThink(jellyfish)->GetLaunchedHeight();
            float radius = GetObjectRadius(jellyfish);
            if (collision->TouchesSphere(radius, &start, GROUP_LEVEL_ONLY, (unsigned int)jellyfish->m_zones[0])) {
                return false;
            }
            CollisionHit hit;
            if (collision->CastSphere(radius, &start, &end, &hit, GROUP_LEVEL_ONLY,
                                      (unsigned int)jellyfish->m_zones[0])) {
                return false;
            }
        }
    }
    Vector3 facing(GetPlayerObject()->m_frame->modelling.at);
    facing.y = 0.0f;
    Normalize(facing);
    Vector3 aimPoint;
    if (AimAtExtractor(&facing, &aimPoint, 1.0f)) {
        return true;
    }
    return false;
}

// 0x801AF080
void JJBot::ReadProperties() {
    m_extractorReturnOffset = GetPlayerObject()->m_script->GetFloat("m_extractorReturnOffset", s_extractorReturnOffset);
    m_maxSwipeTargetingError =
        GetPlayerObject()->m_script->GetFloat("m_maxSwipeTargetingError", s_maxSwipeTargetingError);
    m_slingReturnPlayerAngle =
        GetPlayerObject()->m_script->GetFloat("m_slingReturnPlayerAngle", s_slingReturnPlayerAngle);
    m_maxReturnTargetingError =
        GetPlayerObject()->m_script->GetFloat("m_maxReturnTargetingError", s_maxReturnTargetingError);
    m_minJellyfishPursueTime =
        GetPlayerObject()->m_script->GetFloat("m_minJellyfishPursueTime", s_minJellyfishPursueTime);
}

// 0x801AF154
bool JJBot::IsNewDestination(const Vector3* a_target, int a_move) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    if (mover != 0) {
        return sqrtf((*mover->GetTarget() - *a_target).LengthSquared()) > 0.1f || a_move != m_moveMode;
    }
    return true;
}

// 0x801AF300
void JJBot::GoTo(const Vector3* a_target, int a_move, bool a_usePath) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    if (IsNewDestination(a_target, a_move)) {
        m_stuckTime = 0.0f;
    }
    m_destination = *a_target;
    m_moveMode = a_move;
    if (a_usePath) {
        Vector3 flatDestination = m_destination;
        flatDestination.y = g_jjPathHeight;
        if (CanGoStraightTo(&flatDestination, true, 0.05f)) {
            m_path.Resize(0);
            m_path.Add(m_destination);
            m_pathIndex = 0;
        } else {
            RequestPath(&m_destination);
        }
    } else {
        mover->SetTarget(&m_destination);
        ForgetPath();
    }
}

// 0x801AF6C4
bool JJBot::ShouldReturn(GameObject* a_jellyfish) {
    if (m_moveMode == JJ_BOT_MOVE_DODGE) {
        return false;
    }
    if (GetPlayerThink()->GetNetRoom() == 0) {
        return true;
    }
    bool isNear = a_jellyfish != 0;
    if (isNear) {
        isNear = JJ_FlatDistance(a_jellyfish->m_frame->modelling.pos, GetPlayerObject()->m_frame->modelling.pos) < 2.5f;
    }
    if (GetPlayerThink()->m_netJellyfish.m_size >= 1 && !isNear) {
        return true;
    }
    return false;
}

// 0x801AF880
void JJBot::LookForAction(float a_deltaTime) {
    GetPlayerObject();
    IThink_JJ_Player* part = GetPlayerThink();
    GameObject* jellyfish = FindJellyfish();
#if FIX_BUGS
    if (ShouldReturn(jellyfish))
#else
    if (ShouldReturn(jellyfish) && HasClearSling())
#endif
    {
        if (m_moveMode != JJ_BOT_MOVE_DODGE) {
            if (part->m_powerup == JJ_POWERUP_AUTO_TARGETER) {
                m_holdsSling = true;
                StopIfMoving();
            } else if (HasClearSling()) {
                m_holdsSling = true;
                StopIfMoving();
            } else {
                //! @bug: the outer condition already needs a clear sling, so this is only reached when
                //! the second HasClearSling() disagrees (its random mistake). With its way blocked, the
                //! computer player doesn't walk to the extractor but goes after something else.
                m_moveDelay = 0.0f;
                SetState(JJ_BOT_RETURN);
            }
        }
    } else {
        if (jellyfish != 0) {
            StartChase(jellyfish);
            return;
        }
        if (m_moveMode == JJ_BOT_MOVE_OPPONENT) {
            m_moveDelay -= a_deltaTime;
            if (m_moveDelay > 0.0f) {
                return;
            }
        }
        m_moveDelay = 0.35f;
        GameObject* opponent = FindOpponent();
        if (opponent != 0) {
            Vector3 spot = GetSlingSpot(opponent);
            GoTowards(&spot, JJ_BOT_MOVE_OPPONENT, false, a_deltaTime, 0.0f);
            IMove* mover = GetPlayerObject()->m_move;
            if (mover != 0) {
                mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
            }
        } else {
            StopMoving();
        }
    }
}

// 0x801AFD18
GameObject* JJBot::FindOpponent() {
    GameObject* player = GetPlayerObject();
    return JJ_GetObjectOf(JJ_FindBest<GameObject*>(
        static_cast<SBLevel*>(player->m_world)->GetPlayerObjects(), GetPlayerObject(), JJ_SlingSpotDistance,
        IsSmaller, JJ_IsSlingTarget, this, 0));
}

// 0x801AFDD4
Vector3 JJBot::GetSlingSpot(GameObject* a_opponent) {
    return JJ_GetSlingSpot(GetPlayerObject(), a_opponent);
}

// 0x801AFE20
Vector3 JJ_GetSlingSpot(GameObject* a_player, GameObject* a_opponent) {
    if (a_opponent == 0 || a_player == 0) {
        return g_origin;
    }
    if (JJ_GetPlayerThink(a_opponent)->HasJellyfish()) {
        JJ_GetPlayerThink(a_player)->HasJellyfish();
    }
    Vector3 position = PositionOf(a_player);
    Vector3 opponentPosition = PositionOf(a_opponent);
    Vector3 extractorPosition = JJ_GetPlayerThink(a_opponent)->GetExtractorPosition();
    Vector3 toExtractor(extractorPosition.x - opponentPosition.x, 0.0f, extractorPosition.z - opponentPosition.z);
    Vector3 side(-toExtractor.z, 0.0f, toExtractor.x);
    Normalize(side);
    float fraction;
    float sideFraction;
    if (IntersectLines2D(fraction, sideFraction, opponentPosition.x, opponentPosition.z, toExtractor.x, toExtractor.z,
                         position.x, position.z, side.x, side.z) != 2 &&
        fraction >= 0.0f && fraction <= 1.0f) {
        float length = sqrtf(toExtractor.LengthSquared());
        float distance;
        if (length > 4.0f) {
            Normalize(toExtractor);
            float margin = 2.0f;
            distance = ClampToRange(fraction * length, margin, length - margin);
        } else {
            distance = 0.5f;
        }
        return opponentPosition + toExtractor * distance;
    }
    return opponentPosition + toExtractor * 0.5f;
}

// 0x801B035C
GameObject* JJBot::FindJellyfish() {
    SBLevel* world = static_cast<SBLevel*>(GetPlayerObject()->m_world);
    Vector3 position = PositionOf(GetPlayerObject());
    return JJ_GetObjectOf(JJ_FindNearest(world->m_jellyfish, &position, JJ_IsCatchable, this));
}

// 0x801B041C
void JJBot::StartChase(GameObject* a_jellyfish) {
    if (a_jellyfish != 0) {
        SetState(JJ_BOT_CHASE);
        m_targetJellyfish = a_jellyfish->m_handle;
        m_moveDelay = 0.0f;
        StopMoving();
    }
}

// 0x801B04B0
float JJ_SlingSpotDistance(const GameObjectHandle* a_opponent, GameObject* a_player) {
    GameObject* opponent = JJ_GetObjectOf(*a_opponent);
    if (opponent == 0) {
        return 3.4028235e38f;
    }
    Vector3 position = PositionOf(a_player);
    Vector3 spot = JJ_GetSlingSpot(a_player, opponent);
    float dz = position.z - spot.z;
    float dx = position.x - spot.x;
    return sqrtf(dx * dx + dz * dz);
}

// 0x801B0648
bool JJ_IsSlingTarget(const GameObjectHandle* a_player, void* a_bot) {
    JJBot* bot = static_cast<JJBot*>(a_bot);
    GameObject* player = JJ_GetObjectOf(*a_player);
    if (player != 0) {
        if (JJ_GetPlayerThink(player)->HasJellyfish() && bot != 0 && !(player->m_handle == bot->m_player)) {
            Vector3 position = PositionOf(player);
            Vector3 extractorPosition = JJ_GetPlayerThink(player)->GetExtractorPosition();
            if (JJ_FlatDistance(position, extractorPosition) >= 2.0f) {
                return true;
            }
        }
    }
    return false;
}

// A filter's argument, as the computer player
static inline JJBot* AsBot(void* a_arg) {
    return static_cast<JJBot*>(a_arg);
}

// 0x801B0840
bool JJ_IsCatchable(const GameObjectHandle* a_jellyfish, void* a_bot) {
    JJBot* bot = AsBot(a_bot);
    GameObject* object = JJ_GetObjectOf(*a_jellyfish);
    if (object != 0) {
        IThink_JJ_Jellyfish* jellyfish = JJ_GetJellyfishThink(object);
        if (jellyfish->m_whirlpool.HasOccupant() && bot != 0 && bot->RollSkill()) {
            return false;
        }
        if (!jellyfish->IsPursuable(bot->m_minPursueTime)) {
            return false;
        }
        if (!jellyfish->IsInClear()) {
            return false;
        }
        if (jellyfish->m_aiState == AIS_LAUNCHED && bot != 0 && bot->GetPlayerObject() != 0) {
            GameObjectHandle launcher = jellyfish->m_launcher;
            if (bot->GetPlayerObject()->m_handle == launcher) {
                return false;
            }
        }
        return jellyfish->CanBeNetted();
    }
    return false;
}

// 0x801B0988
GameObject* JJBot::GetPlayerObject() const {
    return JJ_GetObjectOf(m_player);
}

// 0x801B09DC
IThink_JJ_Player* JJBot::GetPlayerThink() const {
    return static_cast<IThink_JJ_Player*>(JJ_GetObjectOf(m_player)->m_think);
}

// 0x801B0A34
void JJBot::SetState(int a_state) {
    if (m_state != a_state) {
        IMoveBiPed* mover =
            static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        int& current = m_state;
        int old = current;
        current = a_state;
        m_stateTime = 0.0f;
        switch (old) {
        case JJ_BOT_LOOK:
            break;
        case JJ_BOT_CHASE:
            m_targetJellyfish.m_value = 0;
            break;
        }
        switch (a_state) {
        case JJ_BOT_LOOK:
            break;
        case JJ_BOT_SLING: {
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            float error = GetAimError();
            m_aimError = RandRange(-error, error);
            GetExtractorFront(0.0f);
            GoTo(&GetExtractorFront(0.0f), JJ_BOT_MOVE_EXTRACTOR, false);
            ClearVector(m_lastAim);
            break;
        }
        }
    }
}

// 0x801B0BC4
float JJBot::GetAimError() {
    float error = m_maxReturnTargetingError;
    return error * (1.0f - GetSkill());
}

// 0x801B0C04
void JJBot::Start() {
    SetState(JJ_BOT_LOOK);
    m_minPursueTime = m_minJellyfishPursueTime;
}

// 0x801B0C3C
bool JJBot::IsInReach(Vector3 a_point, float a_range, float a_width) {
    if (JJ_GetObjectOf(m_player) != 0 && GetPlayerObject()->m_think != 0) {
        GameObject* player = GetPlayerObject();
        Vector3 facing(player->m_frame->modelling.at);
        facing.y = 0.0f;
        a_point.y = 0.0f;
        Vector3 position = GetPosition();
        float distance = Distance(a_point, position);
        if (distance <= a_range + sqrtf(GetPlayerThink()->GetNetRadiusSq())) {
            return true;
        }
        return IsAheadWithin(&position, &facing, &a_point, a_range, a_width);
    }
    return false;
}

// 0x801B1038
Vector3 JJBot::GetPosition() const {
    Vector3 position(0.0f, 0.0f, 0.0f);
    if (JJ_GetObjectOf(m_player) != 0) {
        position = PositionOf(JJ_GetObjectOf(m_player));
        position.y = 0.0f;
    }
    return position;
}

// 0x801B10F8
bool JJBot::RollMistake() {
    return RandomFlipToTrue(GetSkill(), 0.0f);
}

// 0x801B1120
bool JJBot::RollSkill() {
    return RandomFlipToFalse(GetSkill(), 0.0f);
}

// 0x801B1148
float JJBot::GetSkill() {
    return Clamp(GetPlayerThink()->GetSkill(), s_minSkill, s_maxSkill);
}

// 0x801B11DC
// Picks the decision again at each half of the wave; it can't stay no for longer than a_maxFalseTime
bool JJBot::UpdateDecision(int a_decision, float a_deltaTime, float a_halfPeriod, float a_maxFalseTime,
                           float a_chance) {
    int halfPeriod;
    if (fmodf(m_time, 2.0f * a_halfPeriod) < a_halfPeriod) {
        halfPeriod = 0;
    } else {
        halfPeriod = 1;
    }
    if (m_decisions[a_decision].m_halfPeriod != halfPeriod) {
        m_decisions[a_decision].m_halfPeriod = halfPeriod;
        m_decisions[a_decision].m_isTrue = RandomFlip(true, GetSkill(), a_chance);
    }
    if (m_decisions[a_decision].m_isTrue) {
        m_decisions[a_decision].m_lastTrueTime = m_time;
    } else if (m_time - m_decisions[a_decision].m_lastTrueTime > a_maxFalseTime) {
        m_decisions[a_decision].m_isTrue = true;
    }
    return m_decisions[a_decision].m_isTrue;
}

// 0x801B1354
void JJBot::RequestPath(const Vector3* a_goal) {
    WaypointGraph* graph = GetObject(m_player)->m_world->m_waypoints;
    if (graph != 0 && !m_isPathRequested) {
        Vector3 position = PositionOf(GetObject(m_player));
        m_pathRequest.m_from = graph->FindNearestWaypoint(&position, 0, -1, true);
        m_pathRequest.m_to = graph->FindNearestWaypoint(a_goal, 0, -1, true);
        graph->QueuePath(&m_pathRequest, false);
        m_isPathRequested = true;
    }
}

// 0x801B1464
bool JJBot::IsUsingPath() {
    return m_pathIndex >= 0 || m_isPathRequested;
}

// 0x801B148C
void JJBot::FollowPath(IMoveBiPed* a_mover) {
    if (a_mover->GetFlags() == MOVE_STATE_TURN_TO_TARGET || m_state == JJ_BOT_SLING) {
        ForgetPath();
        return;
    }
    if (m_isPathRequested && m_pathRequest.m_path != 0) {
        WaypointGraph* graph;
        bool isOnSegment = false;
        Vector3 from;
        Vector3 to;
        if (m_pathIndex >= 0 && m_pathIndex + 1 < (int)m_path.m_size) {
            isOnSegment = true;
            from = m_path[m_pathIndex];
            to = m_path[m_pathIndex + 1];
        }
        m_path.Resize(0);
        m_path.Add(m_destination);
        m_path[0].y = 0.0f;
        graph = GetObject(m_player)->m_world->m_waypoints;
        if (graph != 0) {
            for (int i = m_pathRequest.m_path->m_size - 1; i >= 0; i--) {
                m_path.Add(WaypointPosition(graph->m_points[(unsigned short)(*m_pathRequest.m_path)[i]]));
                m_path[m_path.m_size - 1].y = 0.0f;
            }
            graph->FreePath(&m_pathRequest);
            if (isOnSegment && m_path.m_size >= 2) {
                if (IsSameVector(from, m_path[m_path.m_size - 2]) &&
                    IsSameVector(to, m_path[m_path.m_size - 1])) {
                    m_path.EraseOrdered(m_path.m_size - 1);
                }
            }
        }
        m_pathIndex = m_path.m_size - 1;
        m_pathRequest.m_path = 0;
        m_isPathRequested = false;
    }
    if (m_pathIndex >= 0) {
        Vector3 position = PositionOf(GetObject(m_player));
        position.y = 0.0f;
        if (m_pathIndex > 1) {
            if (Dot(m_path[m_pathIndex] - position, m_destination - position) < 0.0f) {
                Vector3 next = m_path[m_pathIndex - 1];
                next.y = g_jjPathHeight;
                if (CanGoStraightTo(&next, true, 0.05f)) {
                    m_pathIndex--;
                }
            }
        }
        if (sqrtf((m_path[m_pathIndex] - position).LengthSquared()) < 0.3f) {
            m_pathIndex--;
        }
        if (m_pathIndex >= 0) {
            a_mover->SetTarget(&m_path[m_pathIndex]);
            a_mover->SetFlags(MOVE_STATE_TO_TARGET);
        }
    } else {
        a_mover->SetFlags(0);
    }
}

// 0x801B1AC0
bool JJBot::HandleBump(float a_deltaTime) {
    if (m_bumpIgnoreTime > 0.0f) {
        m_bumpIgnoreTime -= a_deltaTime;
        return false;
    }
    Vector3 position = PositionOf(GetObject(m_player));
    if (m_bumpedPlayer.m_value == 0) {
        GameObject* player = GetObject(m_player);
        CollisionObject* collision = player->m_collide->m_object;
        if (collision != 0) {
            SBLevel* world = static_cast<SBLevel*>(player->m_world);
            int count = world->m_playerObjects.m_size;
            for (int i = 0; i < count; i++) {
                GameObjectHandle handle = world->m_playerObjects[i];
                if (handle.m_value == 0) {
                    continue;
                }
                GameObject* object = JJ_GetObjectOf(handle);
                if (object != 0 && object != player && JJ_GetPlayerThink(object) != 0) {
                    JJBot* bot = JJ_GetPlayerThink(object)->m_bot;
                    if (bot != 0 && bot->m_bumpedPlayer == player->m_handle) {
                        continue;
                    }
                    CollisionObject* otherCollision = object->m_collide->m_object;
                    for (CollisionContact* contact = collision->GetContacts(); contact != 0;
                         contact = contact->m_next) {
                        if (contact->m_hit.m_object == otherCollision) {
                            m_bumpedPlayer = object->m_handle;
                            break;
                        }
                    }
                }
            }
        }
    }
    GameObject* other = JJ_GetObjectOf(m_bumpedPlayer);
    if (other != 0) {
        m_bumpTime += a_deltaTime;
        if (m_bumpTime >= 1.2f) {
            m_bumpTime = 0.0f;
            m_bumpIgnoreTime = 2.4f;
            return false;
        }
        Vector3 otherPosition = PositionOf(other);
        if (sqrtf((otherPosition - position).LengthSquared()) > 1.5f) {
            m_bumpedPlayer.m_value = 0;
        } else {
            Vector3 away = position + position - otherPosition;
            m_path.Resize(0);
            m_path.Add(away);
            m_pathIndex = 0;
        }
        return true;
    }
    MoveTowards(&m_bumpTime, 0.0f, a_deltaTime);
    return false;
}

// 0x801B1F1C
void JJBot::ForgetPath() {
    WaypointGraph* graph = GetObject(m_player)->m_world->m_waypoints;
    if (m_isPathRequested && graph != 0) {
        if (m_pathRequest.m_path != 0) {
            graph->FreePath(&m_pathRequest);
        } else {
            graph->DequeuePath(&m_pathRequest);
        }
        m_isPathRequested = false;
    }
    m_path.Resize(0);
    m_pathIndex = -1;
}

// 0x801B1FE4
Vector3 JJ_SpreadTarget(const Vector3* a_target, const Vector3* a_from, float a_spread,
                        float a_unused) {
    if (a_spread >= 0.000001f) {
        Vector3 side(-(a_target->z - a_from->z), 0.0f, a_target->x - a_from->x);
        Normalize(side);
        float offset = RandRange(-a_spread, a_spread);
        return *a_target + side * offset;
    }
    return *a_target;
}

// 0x801B2214
bool IsSmaller(const float* a_first, const float* a_second) {
    return *a_first < *a_second;
}

// 0x801B222C
GameObjectHandle JJ_FindNearest(const Array<GameObjectHandle>& a_list, const Vector3* a_position,
                                bool (*a_filter)(const GameObjectHandle*, void*), void* a_arg) {
    return JJ_FindBest<const Vector3*>(a_list, a_position, DistanceSqToObject, IsSmaller, a_filter,
                                       a_arg, 0);
}

// 0x801B2278, 0x801B2380
// Compiled for points (JJ_FindNearest) and for objects (FindOpponent)
template <class Key>
GameObjectHandle JJ_FindBest(const Array<GameObjectHandle>& a_list, Key a_key,
                             float (*a_score)(const GameObjectHandle*, Key),
                             bool (*a_isBetter)(const float*, const float*),
                             bool (*a_filter)(const GameObjectHandle*, void*), void* a_arg,
                             float* a_bestScore) {
    GameObjectHandle found;
    float foundScore;
    for (unsigned int i = 0; i < a_list.m_size; i++) {
        GameObjectHandle handle = a_list.m_data[i];
        if (a_filter == 0 || a_filter(&handle, a_arg)) {
            float score = a_score(&handle, a_key);
            if (found.m_value == 0 || a_isBetter(&score, &foundScore)) {
                found = handle;
                foundScore = score;
            }
        }
    }
    if (found.m_value != 0 && a_bestScore != 0) {
        *a_bestScore = foundScore;
    }
    return found;
}
