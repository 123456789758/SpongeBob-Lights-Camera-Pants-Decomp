// Loot Scootin': The computer player: it steers a player's character to load ingots and take them
// back to the chest, balancing the stack, giving way to the others and dodging the Dutchman and the
// cannonballs. The file name is made up (the original's isn't known). The names are made up;
// unknown things keep their address names.
#include "game/minigames/bonus/lootscootin/LSBot.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/math/Origin.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/world/World.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IPfx.h"
#include "game/minigames/bonus/lootscootin/IThink_LSPlayer.h"
#include "game/minigames/bonus/lootscootin/LSPlayer.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/bonus/lootscootin/LSManager.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Dutchman.h"
#include "game/minigames/bonus/lootscootin/LSDutchman.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Manager.h"
#include "game/ui/SBDisplayModule.h"
#include "game/system/SBLevel.h"
#include "game/minigames/jail/breakinout/BO_ComputerPlayer.h"
#include "game/minigames/jail/breakinout/IThink_BO_Player.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include "engine/physics/SphereTests.h"
#include "engine/macros.h"

// The lower ends of the ranges values are kept in (the lean's speed in degrees, the counter lean,
// speeds, the skill)
float g_lsBotLeanSpeedMin = -33.333332f;
float g_lsBotCounterLeanMin = -18.0f;
float g_lsBotCarrySpeedMin = 0.2f;
float g_lsBotCarrySpeedMax = 1.0f;
float g_lsBotBalanceSpeedMin = 0.3f;
float g_lsBotBalanceSpeedMax = 1.0f;
float g_lsBotOwnSideMin = 0.5f;
unsigned int g_lsBotIngotsMin = 1;
#pragma explicit_zero_data on
float g_lsBotSkillMin = 0.0f;
float g_lsBotSkillMax = 1.0f;
#pragma explicit_zero_data off

// The upper ends of the first two ranges
static const float s_botLeanSpeedMax = 33.333332f;
static const float s_botCounterLeanMax = 18.0f;

inline Vector3::Vector3() {}

static inline LSPlayer* GetPlayerByHandle(const GameObjectHandle& a_handle) {
    GameObjectHandle handle(a_handle);
    LSPlayer* player = static_cast<LSPlayer*>(GetObject(handle));
    if (player != 0) {
        return player;
    }
    return 0;
}

static inline GameObject* GetHandleObject(const GameObjectHandle& a_handle) {
    GameObjectHandle handle = a_handle;
    return handle.Get();
}

static inline gmUserObject* GetUserObject(const gmVariable& a_variable) {
    return static_cast<gmUserObject*>(GM_OBJECT(a_variable.m_value.m_ref));
}

// A vector from the object's script table (a_default if it hasn't one)
static inline Vector3 GetScriptVector(const GameObject* a_object, const char* a_name,
                                      const Vector3& a_default) {
    gmVariable variable = a_object->m_script->m_table.Get(g_scriptMachine, a_name);
    if (variable.m_type == GM_VECTOR3) {
        gmUserObject* user = GetUserObject(variable);
        if (user->m_userType == GM_VECTOR3 && user->m_user != 0) {
            return *static_cast<Vector3*>(user->m_user);
        }
    }
    return a_default;
}

static inline const Vector3& GetPlayerPosition(const LSBot* a_bot) {
    return PositionOf(a_bot->GetPlayerGameObject());
}

static inline void RotateAboutUp(Vector3* a_vector, float a_angle) {
    Vector3 turned;
    RotateVectorAboutY(&turned, a_vector, a_angle);
    *a_vector = turned;
}

// 0x802AA654
LSBotDecision::LSBotDecision() {
    m_lastTrueTime = -100.0f;
    m_halfPeriod = -1;
    m_isTrue = true;
}

// 0x802AA670
//! @bug: m_buttons isn't set, and it's read while the start delay runs
LSBot::LSBot() : unk34(0), m_hasLoadPoint(false) {
    m_walkRamp = 0.0f;
    m_standTime = 0.0f;
    m_isBalancing = false;
    m_isStanding = false;
    m_startDelay = 0.0f;
    m_wantedIngots = 0;
    m_isBackingOff = false;
    m_speed = 0.0f;
    m_time = 0.0f;
    m_yieldTime = -100.0f;
    unk14 = -100.0f;
    unk18 = 0.0f;
    m_fallCount = 0;
    m_goal = LS_BOT_NO_GOAL;
    m_danger = LS_BOT_NO_DANGER;
    m_goalTime = 0.0f;
    m_nextDangerCheck = -100.0f;
    m_nextPointPick = -100.0f;
    m_dodgeDirection = Vector3(0.0f, 0.0f, 0.0f);
    m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
    m_direction.x = 0.0f;
    m_direction.y = 0.0f;
    m_direction.z = 0.0f;
    m_lastAngle = 0.0f;
    m_leanSpeedSum = 0.0f;
    m_nextLeanSpeedSum = 0.0f;
    for (int i = 0; i < ARRAY_SIZE(m_leanSpeeds); i++) {
        m_leanSpeeds[i] = 0.0f;
    }
    m_leanSpeedIndex = 0;
#if AVOID_UB || FIX_BUGS
    m_buttons = 0;
#endif
}

// 0x802AA78C
LSBot::~LSBot() {
}

// 0x802AA7FC
// Lists the other players, and starts
void LSBot::Start() {
    SetGoal(LS_BOT_COLLECT);
    SBLevel* level = static_cast<SBLevel*>(g_world);
    unsigned int count = level->m_playerObjects.m_size;
    m_otherPlayers.Resize(count);
    memcpy(m_otherPlayers.m_data, level->m_playerObjects.m_data, m_otherPlayers.m_size * sizeof(GameObjectHandle));
    m_otherPlayers.Remove(GetPlayerGameObject()->m_handle);
}

// 0x802AA90C
// Waits out its delay (not while scripted), then decides where to go and turns towards it
void LSBot::Update(float a_dt) {
    if (m_startDelay > 0.0f) {
        if (GetPlayerThink()->m_state != LS_PLAYER_SCRIPTED) {
            m_startDelay -= a_dt;
        }
    } else {
        m_time += a_dt;
        m_buttons = 0;
        Think(a_dt);
        MovePointTowards(&m_direction, &m_wantedDirection, 10.0f * a_dt);
    }
}

// 0x802AA9A4
GameObject* LSBot::GetPlayerGameObject() const {
    GameObject* object = GetHandleObject(m_player);
    return object != 0 ? object : 0;
}

// 0x802AA9F8
IThink_LSPlayer* LSBot::GetPlayerThink() const {
    GameObject* object = GetPlayerGameObject();
    return static_cast<IThink_LSPlayer*>(object->m_think);
}

// 0x802AAA50
float LSBot::GetSpeed() const {
    return m_speed;
}

// 0x802AAA58
const Vector3* LSBot::GetDirection() const {
    if (m_direction.LengthSquared() < 0.01f) {
        return &g_origin;
    }
    return &m_direction;
}

// 0x802AAA98
bool LSBot::ShouldAvoidWalls() const {
    if (m_isBackingOff) {
        return false;
    }
    return !IsYielding();
}

// How near another player counts as bumping into them
static inline float GetBumpRange(const IThink_LSPlayer* a_think) {
    return a_think->m_steer.m_probeRange + a_think->m_steer.m_probeRadius;
}

// 0x802AAAD8
// Bumped into another computer player: whichever of the two gave way longer ago gives way now
void LSBot::HandleBump() {
    if (!IsYielding()) {
        IThink_LSPlayer* think =
            static_cast<LSPlayer*>(GetPlayerGameObject())->GetThink();
        float range = GetBumpRange(think);
        Vector3 position = *GetPosition();
        SBLevel* level = static_cast<SBLevel*>(g_world);
        for (int i = 0; i < level->m_playerObjects.m_size; i++) {
            LSPlayer* player = GetPlayerByHandle(level->m_playerObjects[i]);
            if (player != 0 && player->GetThink() != 0 && player->GetThink()->m_bot != 0) {
                LSBot* other = player->GetThink()->m_bot;
                if (other != this && !other->IsYielding() &&
                    FlatDistanceSqToObject(&other->m_player, &position) < range * range) {
                    float otherTime = other->GetTimeSinceYield();
                    if (GetTimeSinceYield() > otherTime) {
                        YieldTo(other);
                    } else {
                        other->YieldTo(this);
                    }
                }
            }
        }
    }
}

// 0x802AACB8
float LSBot::GetTimeSinceYield() const {
    return m_time - m_yieldTime;
}

// 0x802AACC8
// Gives way; a_other isn't used
void LSBot::YieldTo(LSBot* a_other) {
    m_yieldTime = m_time;
}

// 0x802AACD4
// Whether it gave way less than a second ago
bool LSBot::IsYielding() const {
    return m_time - m_yieldTime < 1.0f;
}

// 0x802AACF4
void LSBot::Think(float a_dt) {
    PickFirstGoal();
    LookForDanger(a_dt);
    if (!IsZero(m_dodgeDirection)) {
        m_wantedDirection = m_dodgeDirection;
        if (GetPlayerThink()->m_state == LS_PLAYER_LOADING) {
            SetGoal(LS_BOT_RETURN);
        }
    } else {
        switch (m_goal) {
        case LS_BOT_RETURN:
            ReturnToChest(a_dt);
            break;
        case LS_BOT_COLLECT:
            CollectIngots(a_dt);
            break;
        }
    }
    m_isBalancing = Balance(a_dt);
    m_isStanding = m_isBalancing && IsZero(m_wantedDirection);
    if (m_isStanding && m_standTime <= 0.0f) {
        m_standTime = RandRange(0.0f, 0.3f);
    }
    if (m_walkRamp < 1.0f && IsZero(m_dodgeDirection)) {
        m_speed = Lerp(0.0f, m_speed, m_walkRamp);
    }
    m_goalTime += a_dt;
}

static inline float GetStackAngle(const LSBot* a_bot) {
    return a_bot->GetPlayerThink()->m_stack.m_angle;
}

static inline bool HasLength(const Vector3& a_vector) {
    return Length(a_vector) > 0.0f;
}

// Of the stack's last leaning speeds
static float GetAverageLeanSpeed(const LSBot* a_bot) {
    return a_bot->m_leanSpeedSum / ARRAY_SIZE(a_bot->m_leanSpeeds);
}

// 0x802AAF3C
// Walks under the stack to keep it up; true if it's balancing
bool LSBot::Balance(float a_dt) {
    if (!Decide(LS_BOT_DECIDE_BALANCE, a_dt, 1.0f, Lerp(0.2f, 0.0f, GetSkill()), 0.2f)) {
        return false;
    }
    float oldX = m_wantedDirection.x;
    float oldZ = m_wantedDirection.z;
    float stackAngle = GetStackAngle(this);
    float leanSpeed = (stackAngle - m_lastAngle) / a_dt;
    m_lastAngle = stackAngle;
    if (m_leanSpeedIndex == 0) {
        m_leanSpeedSum = m_nextLeanSpeedSum;
        m_nextLeanSpeedSum = 0.0f;
    }
    m_leanSpeedIndex = (m_leanSpeedIndex + 1) % ARRAY_SIZE(m_leanSpeeds);
    m_leanSpeedSum -= m_leanSpeeds[m_leanSpeedIndex];
    m_leanSpeedSum += leanSpeed;
    m_nextLeanSpeedSum += leanSpeed;
    m_leanSpeeds[m_leanSpeedIndex] = leanSpeed;
    float leanSpeedDegrees = ClampToRange(180.0f * GetAverageLeanSpeed(this) / 3.1415927f,
                                          g_lsBotLeanSpeedMin, s_botLeanSpeedMax);
    m_speed = HasLength(m_wantedDirection) ? 1.0f : 0.0f;
    IThink_LSPlayer* think = GetPlayerThink();
    if (think->m_stack.m_count <= 1 || think->IsLoading()) {
        m_walkRamp = 1.0f;
        return false;
    }
    float angle = 180.0f * think->m_stack.m_angle / 3.1415927f;
    if (m_isStanding && m_danger != LS_BOT_CANNONBALL) {
        bool settle;
        if (fabsf(angle) > 4.0f) {
            settle = true;
        } else {
            m_standTime -= a_dt;
            settle = m_standTime > 0.0f;
            if (!settle) {
                m_walkRamp = 0.0f;
            }
        }
        if (settle) {
            m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
            return true;
        }
    }
    m_isStanding = false;
    angle += 0.15f * leanSpeedDegrees;
    float limit = m_isBalancing ? 25.0f : 30.0f;
    if (fabsf(angle) >= limit) {
        m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
        return true;
    }
    if (m_walkRamp < 1.0f && Lerp(a_dt, 0.0f, 0.1f * fabsf(angle)) > 0.0f) {
        m_walkRamp += a_dt;
    }
    angle -= 180.0f *
             (GetHeading2D(-think->m_stack.m_pull.x, -think->m_stack.m_pull.y) - 1.5707964f) /
             3.1415927f;
    if (fabsf(angle) >= limit) {
        m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
        return true;
    }
    float counterLean = -ClampToRange(18.0f * m_wantedDirection.x, g_lsBotCounterLeanMin, s_botCounterLeanMax);
    float difference = angle - counterLean;
    if (fabsf(difference) < 8.5f) {
        if (IsZero(m_dodgeDirection) && fabsf(m_wantedDirection.x) > fabsf(m_wantedDirection.z)) {
            if (fabsf(counterLean) > 5.0f) {
                m_speed = 0.5f;
            } else {
                m_speed = ClampToRange(1.0f - fabsf(difference) / 8.5f, g_lsBotCarrySpeedMin, g_lsBotCarrySpeedMax);
            }
        }
        return false;
    }
    float range = m_isBalancing ? 20.0f : 25.0f;
    if (m_danger == LS_BOT_CANNONBALL && fabsf(difference) < range) {
        return false;
    }
    float most = m_isBalancing ? 20.0f : 25.0f;
    m_speed = ClampToRange(fabsf(difference) / most, g_lsBotBalanceSpeedMin, g_lsBotBalanceSpeedMax);
    m_wantedDirection.z *= 1.0f - m_speed;
    if (difference < 0.0f) {
        m_wantedDirection.x = -m_speed;
    } else {
        m_wantedDirection.x = m_speed;
    }
    ScaleToLength(m_wantedDirection, 3.0f);
    if (fabsf(angle) > 5.0f) {
        CollisionObject* body = GetCollisionObject(GetPlayerGameObject());
        ZoneCollisionWorld* collision = GetPlayerGameObject()->m_world->m_collisionWorld;
        Vector3 sideStep(-0.5f, 0.0f, 0.0f);
        if (angle < 0.0f) {
            sideStep = -sideStep;
        }
        Vector3 end = *body->GetCenter() + sideStep;
        CollisionHit hit;
        if (collision->CastBox(body->GetCenter(), &end, body->GetExtent(), &hit, GROUP_LEVEL_ONLY, 0)) {
            if (fabsf(angle) > 15.0f) {
                m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
                return true;
            }
            m_wantedDirection.x = 0.0f;
            m_wantedDirection.y = 0.0f;
            m_wantedDirection.z = oldZ;
            return false;
        }
    }
    if (fabsf(counterLean) > 5.0f && GetSkill() > 0.9f) {
        if (counterLean > 0.0f && difference < 0.0f) {
            m_wantedDirection.x = 3.0f;
            m_wantedDirection.y = 0.0f;
            m_wantedDirection.z = 0.0f;
            m_speed = 1.0f;
            return false;
        }
        if (counterLean < 0.0f && difference > 0.0f) {
            m_wantedDirection.x = -3.0f;
            m_wantedDirection.y = 0.0f;
            m_wantedDirection.z = 0.0f;
            m_speed = 1.0f;
            return false;
        }
    } else if (fabsf(oldX) > fabsf(0.5f * oldZ) && fabsf(oldZ) < 2.0f && m_wantedDirection.x * oldX < 0.0f) {
        m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
        return true;
    }
    return false;
}

// 0x802AB994
// Goes for the chest if it's carrying anything, else for ingots
void LSBot::PickFirstGoal() {
    if (m_goal == LS_BOT_NO_GOAL) {
        if (GetPlayerThink()->m_stack.m_count > 0) {
            SetGoal(LS_BOT_RETURN);
        } else {
            SetGoal(LS_BOT_COLLECT);
        }
    }
}

// 0x802ABA28
void LSBot::ReturnToChest(float a_dt) {
    if (GetPlayerThink()->m_stack.m_count <= 0) {
        SetGoal(LS_BOT_COLLECT);
        return;
    }
    if (GetPlayerThink()->IsInChestZone()) {
        m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
        PressUnload();
        return;
    }
    HeadForChest();
}

// 0x802ABB28
// Goes to a load point and loads until it has as many as it wants
void LSBot::CollectIngots(float a_dt) {
    IThink_LSPlayer* think = GetPlayerThink();
    if (think->m_params.m_maxIngots - think->m_stack.m_count == 0) {
        SetGoal(LS_BOT_RETURN);
        return;
    }
    if (GetPlayerThink()->m_stack.m_count >= m_wantedIngots) {
        SetGoal(LS_BOT_RETURN);
        return;
    }
    if (m_hasLoadPoint && IsInLoadZone()) {
        m_wantedDirection = Vector3(0.0f, 0.0f, 0.0f);
        if (RollSkill(true, 0.2f)) {
            PressLoad();
        }
    } else {
        bool shouldPick = true;
        if (m_nextPointPick - m_time > 0.0f) {
            shouldPick = false;
        } else if (!Decide(LS_BOT_DECIDE_LOAD_POINT, a_dt, 0.83000004f, 0.83000004f, 0.2f)) {
            shouldPick = false;
        }
        if (shouldPick) {
            m_nextPointPick = 0.33f + m_time + RandRange(0.0f, 0.05f);
            if (m_hasLoadPoint && IsPlayerNear(&m_loadPoint, 1.3f)) {
                m_hasLoadPoint = false;
            }
            if (!m_hasLoadPoint) {
                Vector3 point = PickLoadPoint();
                m_loadPoint = point;
                m_hasLoadPoint = true;
            }
        }
        if (m_hasLoadPoint) {
            HeadTowards(&m_loadPoint);
        }
    }
}

// 0x802ABDA0
// Comes at the chest from in front
void LSBot::HeadForChest() {
    Vector3 target = GetChestPoint();
    Vector3 position = GetPlayerGameObject()->m_frame->modelling.pos;
    float dx = fabsf(position.x - target.x);
    if (dx > 1.5f && fabsf(position.z - target.z) < 1.2f) {
        target.z = position.z + dx;
    }
    HeadTowards(&target);
}

// 0x802ABE8C
// While collecting, it always heads at least a little towards -z (and then doesn't steer around
// walls). The list of objects found isn't used.
void LSBot::HeadTowards(const Vector3* a_point) {
    Array<CollisionObject*> found;
    GetOtherPlayersCollisions(&found, GetPlayerGameObject()->m_handle);
    CollisionObject* body = GetPlayerGameObject()->m_collide->m_object;
    m_wantedDirection = *a_point - *body->GetCenter();
    m_wantedDirection.y = 0.0f;
    m_isBackingOff = false;
    if (m_goal == LS_BOT_COLLECT && m_wantedDirection.z > -1.0f) {
        m_wantedDirection.z = -1.0f;
        m_isBackingOff = true;
    }
}

// 0x802ABFF4
void LSBot::PressLoad() {
    unk34 = 0;
    m_buttons |= LS_BOT_PRESS_LOAD;
}

// 0x802AC00C
void LSBot::PressUnload() {
    m_buttons |= LS_BOT_PRESS_UNLOAD;
}

// 0x802AC01C
const RwV3d* LSBot::GetPosition() const {
    return &GetPlayerGameObject()->m_frame->modelling.pos;
}

static inline IThink_LS_Manager* GetManagerPart(const LSBot* a_bot) {
    return a_bot->GetPlayerThink()->GetManagerObject()->GetThink();
}

// Whether the Dutchman is on screen and out on an attack
static inline bool IsDangerous(IThink_LS_Dutchman* a_dutchman) {
    return a_dutchman->m_state != LS_DUTCHMAN_HIDDEN && a_dutchman->IsOnScreen() &&
           (a_dutchman->m_state == LS_DUTCHMAN_PATROLLING ||
            a_dutchman->m_state == LS_DUTCHMAN_MOVING_TO_PROD ||
            a_dutchman->m_state == LS_DUTCHMAN_PRODDING);
}

// 0x802AC078
// Cannonballs first, then the Dutchman
void LSBot::LookForDanger(float a_dt) {
    if (!Decide(LS_BOT_DECIDE_DODGE, a_dt, 0.5f, 3.4028235e38f, 0.2f)) {
        m_danger = LS_BOT_NO_DANGER;
        m_dodgeDirection = Vector3(0.0f, 0.0f, 0.0f);
        return;
    }
    if (!(m_nextDangerCheck - m_time > 0.0f)) {
        m_nextDangerCheck = 0.1f + m_time + RandRange(0.0f, 0.05f);
        m_danger = LS_BOT_NO_DANGER;
        m_dodgeDirection = Vector3(0.0f, 0.0f, 0.0f);
        IThink_LS_Manager* manager = GetManagerPart(this);
        for (unsigned int i = 0; i < manager->m_cannonballs.m_size; i++) {
            if (DodgeCannonball(GetHandleObject(manager->m_cannonballs.m_data[i].m_ball))) {
                break;
            }
        }
        if (m_danger == LS_BOT_NO_DANGER) {
            manager = GetPlayerThink()->GetManagerObject()->GetThink();
            GameObject* object = GetHandleObject(manager->m_dutchman);
            GameObject* dutchman = object != 0 ? object : 0;
            if (dutchman != 0) {
                IThink_LS_Dutchman* think = LS_GetDutchmanThink(dutchman);
                if (IsDangerous(think)) {
                    DodgeDutchman(dutchman);
                }
            }
        }
    }
}

// 0x802AC318
// If the cannonball is coming this way: steps aside, or backs away from a slow one
bool LSBot::DodgeCannonball(const GameObject* a_cannonball) {
    Vector3 position = GetPlayerGameObject()->m_frame->modelling.pos;
    float ballRadius = 0.2f + a_cannonball->m_collide->m_object->GetExtent()->x;
    Vector3 ballPosition = a_cannonball->m_frame->modelling.pos;
    Vector3 velocity =
        GetScriptVector(a_cannonball, "m_velocity", Vector3(0.0f, 0.0f, 0.0f));
    if (Length(velocity) < 0.1f) {
        return false;
    }
    const Vector3& toPlayer = position - ballPosition;
    if (Dot(toPlayer, velocity) < 0.0f) {
        return false;
    }
    Vector3 ballEnd = ballPosition + velocity * 0.5f;
    float playerRadius = GetPlayerGameObject()->m_collide->m_object->GetExtent()->x;
    GameObject* player = GetPlayerGameObject();
    IMoveBiPed* mover = GetBiPed(GetPlayerGameObject());
    Vector3 nextPosition = PredictObjectPosition(0.5f, player, mover);
    ballPosition.y = position.y;
    ballEnd.y = position.y;
    nextPosition.y = position.y;
    if (MovingSpheresTouch(reinterpret_cast<const Vector3Inline*>(&ballPosition),
                           reinterpret_cast<const Vector3Inline*>(&ballEnd),
                           reinterpret_cast<const Vector3Inline*>(&position),
                           reinterpret_cast<const Vector3Inline*>(&nextPosition), ballRadius, playerRadius)) {
        m_danger = LS_BOT_CANNONBALL;
        if (Length(velocity) > 1.2f && Dot(velocity, position - ballPosition) > 0.0f) {
            m_dodgeDirection = ballEnd - ballPosition;
            float quarterTurn = 1.5707964f;
            if (GetTurnAngle2D(m_dodgeDirection.x, m_dodgeDirection.z, position.x - ballPosition.x,
                               position.z - ballPosition.z) < 0.0f) {
                RotateAboutUp(&m_dodgeDirection, quarterTurn);
            } else {
                RotateAboutUp(&m_dodgeDirection, -quarterTurn);
            }
        } else {
            m_dodgeDirection = position - ballPosition;
        }
        Normalize(m_dodgeDirection);
        m_dodgeDirection *= 3.0f;
        KeepDodgeInBounds();
        return true;
    }
    return false;
}

// 0x802ACABC
// The same for the Dutchman
bool LSBot::DodgeDutchman(GameObject* a_dutchman) {
    const Vector3& playerAt = GetPlayerPosition(this);
    const Vector3& dutchmanAt = PositionOf(a_dutchman);
    Vector3 position = playerAt;
    Vector3 start = dutchmanAt;
    const Vector3& velocity = LS_GetDutchmanThink(a_dutchman)->GetVelocity() * 0.8f;
    Vector3 end = start + velocity * 1.5f;
    float playerRadius = GetPlayerGameObject()->m_collide->m_object->GetExtent()->x;
    GameObject* player = GetPlayerGameObject();
    IMoveBiPed* mover = GetBiPed(GetPlayerGameObject());
    Vector3 nextPosition = PredictObjectPosition(0.8f, player, mover);
    start.y = position.y;
    end.y = position.y;
    nextPosition.y = position.y;
    if (MovingSpheresTouch(reinterpret_cast<const Vector3Inline*>(&start),
                           reinterpret_cast<const Vector3Inline*>(&end),
                           reinterpret_cast<const Vector3Inline*>(&position),
                           reinterpret_cast<const Vector3Inline*>(&nextPosition), 0.8f, playerRadius)) {
        m_danger = LS_BOT_DUTCHMAN;
        if (Length(LS_GetDutchmanThink(a_dutchman)->GetVelocity()) > 1.0f &&
            Dot(LS_GetDutchmanThink(a_dutchman)->GetVelocity(), position - start) > 0.0f) {
            m_dodgeDirection = end - start;
            float quarterTurn = 1.5707964f;
            if (GetTurnAngle2D(m_dodgeDirection.x, m_dodgeDirection.z, position.x - start.x,
                               position.z - start.z) < 0.0f) {
                RotateAboutUp(&m_dodgeDirection, quarterTurn);
            } else {
                RotateAboutUp(&m_dodgeDirection, -quarterTurn);
            }
        } else {
            m_dodgeDirection = position - start;
        }
        Normalize(m_dodgeDirection);
        m_dodgeDirection *= 3.0f;
        KeepDodgeInBounds();
        return true;
    }
    return false;
}

// 0x802AD11C
// Keeps the dodge inside the players' bounds
void LSBot::KeepDodgeInBounds() {
    if (!IsZero(m_dodgeDirection)) {
        GameObject* object = GetPlayerGameObject();
        Vector3 position(object->m_frame->modelling.pos);
        Vector3 oldDirection(m_dodgeDirection);
        float step = 1.0f + GetRadius();
        float stepX = m_dodgeDirection.x * step;
        float stepZ = m_dodgeDirection.z * step;
        float nextX = position.x + stepX;
        float nextZ = position.z + stepZ;
        IThink_LS_Manager* manager = GetPlayerThink()->GetManagerObject()->GetThink();
        if (nextX < manager->m_minX) {
            m_dodgeDirection.x = 0.0f;
        } else if (nextX > manager->m_maxX) {
            m_dodgeDirection.x = 0.0f;
        }
        if (!IsZero(m_dodgeDirection)) {
            Normalize(m_dodgeDirection);
            stepZ = m_dodgeDirection.z * step;
            nextZ = position.z + stepZ;
        }
        if (nextZ < manager->m_minZ) {
            m_dodgeDirection.z = 0.0f;
        } else if (nextZ > manager->m_maxZ) {
            m_dodgeDirection.z = 0.0f;
        }
        if (m_dodgeDirection.LengthSquared() < 0.01f) {
            if (fabsf(oldDirection.x) < fabsf(oldDirection.z)) {
                if (position.x < 0.5f * (manager->m_minX + manager->m_maxX)) {
                    m_dodgeDirection.x = 1.0f;
                } else {
                    m_dodgeDirection.x = -1.0f;
                }
            } else if (position.z < 0.5f * (manager->m_maxZ + manager->m_minZ)) {
                m_dodgeDirection.z = 1.0f;
            } else {
                m_dodgeDirection.z = -1.0f;
            }
        }
        Normalize(m_dodgeDirection);
        m_dodgeDirection *= 3.0f;
    }
}

// 0x802AD6A4
float LSBot::GetRadius() const {
    return GetCollisionRadius(GetPlayerGameObject()->m_collide->m_object);
}

// 0x802AD714
// Where to stand in front of the chest
Vector3 LSBot::GetChestPoint() const {
    GameObject* object = GetPlayerGameObject();
    return static_cast<IThink_LSPlayer*>(object->m_think)->GetChestStandPoint();
}

// 0x802AD794
bool LSBot::IsInLoadZone() const {
    return GetPlayerThink()->m_isInLoadZone;
}

// 0x802AD7F0
Vector3 LSBot::PickLoadPoint() {
    IThink_LS_Manager* manager = GetPlayerThink()->GetManagerObject()->GetThink();
    float low = 0.5f + manager->m_minX;
    float high = manager->m_maxX - 0.5f;
    float middle = 0.5f * (low + high);
    if (rand() % 2 == 0) {
        return PickFreePoint(low, middle - 2.0f);
    }
    return PickFreePoint(2.0f + middle, high);
}

// 0x802AD914
// May pick near where it is now; steps away from a place another player is by
Vector3 LSBot::PickFreePoint(float a_minX, float a_maxX) {
    if (RollSkillCheck()) {
        float ownX = GetPlayerGameObject()->m_frame->modelling.pos.x;
        float halfWidth = (a_maxX - a_minX) * (1.0f - GetSkill());
        halfWidth = g_lsBotOwnSideMin > halfWidth ? g_lsBotOwnSideMin : halfWidth;
        a_minX = ClampToRange(ownX - halfWidth, a_minX, a_maxX);
        a_maxX = ClampToRange(ownX + halfWidth, a_minX, a_maxX);
    }
    IThink_LS_Manager* manager = GetPlayerThink()->GetManagerObject()->GetThink();
    float margin = GetSkill();
    float first = a_minX + margin;
    float last = a_maxX - margin;
    float pointX = first < last ? RandRange(first, last) : 0.5f * (a_minX + a_maxX);
    Vector3 point(pointX, 0.0f, 0.5f + manager->m_minZ);
    bool isNearMin = true;
    if (fabsf(point.x - a_minX) > fabsf(point.x - a_maxX)) {
        isNearMin = false;
    }
    for (unsigned int i = 0; i < 3; i++) {
        if (!IsPlayerNear(&point, 1.3f)) {
            break;
        }
        //! @bug: sets x to 0.8 instead of adding 0.8 to it
#if FIX_BUGS
        point.x = isNearMin ? point.x + 0.8f : point.x - 0.8f;
#else
        point.x = isNearMin ? 0.8f : point.x - 0.8f;
#endif
    }
    point.x = ClampToRange(point.x, a_minX, a_maxX);
    return point;
}

// 0x802ADBF8
// Whether the nearest other player is within a_range of a_point
bool LSBot::IsPlayerNear(const Vector3* a_point, float a_range) {
    GameObjectHandle nearest = FindNearest<GameObjectHandle, void*>(m_otherPlayers, a_point, 0, 0);
    Vector3 position = GetObject(nearest)->m_frame->modelling.pos;
    return (position - *a_point).LengthSquared() < a_range * a_range;
}

// 0x802ADCE0
// When it changes to taking them back, it decides how many to load next time (fewer the more often
// it has fallen)
void LSBot::SetGoal(int a_goal) {
    if (m_goal != a_goal) {
        switch (m_goal) {
        case LS_BOT_RETURN:
            m_hasLoadPoint = false;
            break;
        }
        switch (a_goal) {
        case LS_BOT_RETURN: {
            unsigned int least = Lerp(1.0f, 4.0f, GetSkill());
            unsigned int count = rand() % (GetPlayerThink()->m_params.m_maxIngots + 1);
            m_wantedIngots = least > count ? least : count;
            if (!RollSkill(true, 0.1f)) {
                unsigned int half = 0.5f * (unsigned int)m_wantedIngots;
                m_wantedIngots = g_lsBotIngotsMin > half ? g_lsBotIngotsMin : half;
            }
            if (m_fallCount >= (unsigned int)m_wantedIngots) {
                m_wantedIngots = 1;
            } else {
                m_wantedIngots -= m_fallCount;
            }
            break;
        }
        }
        m_goal = a_goal;
        m_goalTime = 0.0f;
        m_nextPointPick = -100.0f;
    }
}

// 0x802ADE70
bool LSBot::RollSkillCheck() const {
    return RandomFlipToFalse(GetSkill(), 0.0f);
}

// 0x802ADE98
bool LSBot::RollSkill(bool a_choice, float a_minChance) const {
    return RandomFlip(a_choice, GetSkill(), a_minChance);
}

// 0x802ADEDC
// How well it plays (0 to 1)
float LSBot::GetSkill() const {
    return ClampToRange(GetPlayerThink()->GetSkill(), g_lsBotSkillMin, g_lsBotSkillMax);
}

// 0x802ADF70
// Whether it acts on a kind of decision: decided anew each half period, and taken anyway once it
// has waited long enough
bool LSBot::Decide(int a_kind, float a_dt, float a_period, float a_patience, float a_chance) {
    float time = fmod(m_time, 2.0f * a_period);
    int phase;
    if (time < a_period) {
        phase = 0;
    } else {
        phase = 1;
    }
    if (m_decisions[a_kind].m_halfPeriod != phase) {
        m_decisions[a_kind].m_halfPeriod = phase;
        m_decisions[a_kind].m_isTrue = RollSkill(true, a_chance);
    }
    if (m_decisions[a_kind].m_isTrue) {
        m_decisions[a_kind].m_lastTrueTime = m_time;
    } else if (m_time - m_decisions[a_kind].m_lastTrueTime > a_patience) {
        m_decisions[a_kind].m_isTrue = true;
    }
    return m_decisions[a_kind].m_isTrue;
}

// 0x802AE0E8
// The start delay is random, its range narrower the better it plays
void LSBot::SetPlayer(GameObjectHandle a_player) {
    m_player = a_player;
    float middle = 0.5f * GetPlayerThink()->m_params.m_botStartDelayMax;
    float unskill = 1.0f - GetPlayerThink()->GetSkill();
    float most = Lerp(middle, GetPlayerThink()->m_params.m_botStartDelayMax, unskill);
    m_startDelay = RandRange(GetPlayerThink()->m_params.m_botStartDelayMin, most);
}
