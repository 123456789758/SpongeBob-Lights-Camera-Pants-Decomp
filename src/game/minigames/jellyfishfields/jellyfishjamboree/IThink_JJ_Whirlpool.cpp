// Jellyfish Jamboree: The whirlpool's think part: it grows, pulls the players and jellyfish near
// it in, spins them round, flings them out, and shrinks away when its time is up.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/system/SBLevel.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Whirlpool.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJWhirlpool.h"
#include "game/system/SBZone.h"
#include "game/system/CallScriptFunction.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/UnlockIds.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "engine/physics/Transform.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/Quaternion.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include "engine/math/VectorSet.h"
#include "engine/objects/parts/MoveHelpers.h"
#include <math.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
}

extern gmType GM_VECTOR3;

inline Vector3::Vector3() {}

// The values its script can change, and the ranges of two factors
#pragma explicit_zero_data on
float g_jjWhirlpoolEntryRadius = 1.5f;
float g_jjWhirlpoolThresholdHysteresis = 0.7f;
float g_jjWhirlpoolShrinkRate = 0.2f;
float g_jjWhirlpoolSpinRadiusRateOfChange = 1.5f;
float g_jjWhirlpoolSpinRadiusMin = 0.3f;
float g_jjWhirlpoolSpinRadiusMax = 0.6f;
float g_jjWhirlpoolCircleForce = 1.0f;
float g_jjWhirlpoolPullForce = 1.0f;
float g_jjWhirlpoolPlayerSpeedMultiplier = 1.0f;
float g_jjWhirlpoolPlayerExitSpeedMultiplier = 0.6f;
float g_jjWhirlpoolPlayerExitSpeedMin = 7.0f;
float g_jjWhirlpoolJellyfishSpeedMultiplier = 1.0f;
float g_jjWhirlpoolJellyfishExitSpeedMultiplier = 0.4f;
float g_jjWhirlpoolJellyfishExitSpeedMin = 7.0f;
float g_jjWhirlpoolJellyfishExitDeceleration = 12.0f;
float g_jjWhirlpoolLifetime = 10.0f;
float g_jjWhirlpoolOriginYOffset = 1.0f;
float g_jjWhirlpoolJellyfishSpinSpeed = 540.0f;
float g_jjWhirlpoolJellyfishSpinAcceleration = 5.0f;
float g_jjWhirlpoolTime = 2.5f;
float g_jjWhirlpoolExitBlockCheckRadius = 1.0f;
float g_jjSpinInnerMin = 0.0f;
float g_jjSpinInnerMax = 1.0f;
float g_jjExitKeepMin = 0.2f;
float g_jjExitKeepMax = 1.0f;
#pragma explicit_zero_data reset

// The most a caught one's speed counts for when it's flung out
static const float s_maxFlingSpeed = 12.0f;

// A whirlpool object
static inline JJWhirlpool* AsWhirlpool(GameObject* a_object)
{
    return static_cast<JJWhirlpool*>(a_object);
}

// Shows a_object, or hides it
static inline void ShowObject(GameObject* a_object, bool a_isShown)
{
    if (a_object->m_render != 0) {
        a_object->m_render->Enable(a_isShown);
    }
}

// Scales a_matrix's axes
static inline void ScaleMatrix(RwMatrixTag& a_matrix, float a_x, float a_y, float a_z)
{
    a_matrix.right.x *= a_x;
    a_matrix.right.y *= a_x;
    a_matrix.right.z *= a_x;
    a_matrix.up.x *= a_y;
    a_matrix.up.y *= a_y;
    a_matrix.up.z *= a_y;
    a_matrix.at.x *= a_z;
    a_matrix.at.y *= a_z;
    a_matrix.at.z *= a_z;
    RwMatrixOptimize(&a_matrix, 0);
}

// A vector from a_object's script (a_default if it has none)
static inline Vector3 GetScriptVector(GameObject* a_object, const char* a_key,
                                      const Vector3& a_default)
{
    gmVariable variable = a_object->m_script->m_table.Get(g_scriptMachine, a_key);
    if (variable.m_type == GM_VECTOR3) {
        gmUserObject* userObject = static_cast<gmUserObject*>(GM_OBJECT(variable.m_value.m_ref));
        if (userObject->m_userType == GM_VECTOR3 && userObject->m_user != 0) {
            return *static_cast<Vector3*>(userObject->m_user);
        }
    }
    return a_default;
}

// How far a player or a jellyfish moved last frame
static inline Vector3 GetLastMove(const IThink_JJ_Player* a_player)
{
    return a_player->m_lastMove;
}
static inline Vector3 GetLastMove(const IThink_JJ_Jellyfish* a_jellyfish)
{
    return a_jellyfish->m_lastMove;
}

// 0x80190E74
IThink_JJ_Whirlpool::~IThink_JJ_Whirlpool()
{
}

// 0x80190EF8
IThink_JJ_Whirlpool* CreateIThink_JJ_Whirlpool(GameObject* a_object, ObjectData* a_data)
{
    IThink_JJ_Whirlpool* part = new (MemAlloc(sizeof(IThink_JJ_Whirlpool), 0)) IThink_JJ_Whirlpool;
    part->SetOwner(a_object);
    BindJJWhirlpoolLib(g_scriptMachine);
    return part;
}

// 0x80191020
void IThink_JJ_Whirlpool::Release()
{
    this->~IThink_JJ_Whirlpool();
    MemFree(this);
}

// 0x80191064
void IThink_JJ_Whirlpool::Expire()
{
    if (m_age < m_whirlpoolLifetime) {
        m_age = m_whirlpoolLifetime;
    }
}

// 0x8019107C
void IThink_JJ_Whirlpool::OnPostLoaded()
{
    if (GetManagerObject() != 0) {
        GameObjectHandle handle = IComponent::m_owner->GetHandle();
        JJ_GetManagerThink(GetManagerObject())->AddOrRemoveWhirlpool(handle, true);
    }
    m_entryRadius = GetScriptFloat(IComponent::m_owner, "m_entryRadius", g_jjWhirlpoolEntryRadius);
    m_thresholdHysteresis =
        GetScriptFloat(IComponent::m_owner, "m_thresholdHysteresis", g_jjWhirlpoolThresholdHysteresis);
    m_shrinkRate = GetScriptFloat(IComponent::m_owner, "m_shrinkRate", g_jjWhirlpoolShrinkRate);
    m_spinRadiusRateOfChange =
        GetScriptFloat(IComponent::m_owner, "m_spinRadiusRateOfChange", g_jjWhirlpoolSpinRadiusRateOfChange);
    m_spinRadiusMin = GetScriptFloat(IComponent::m_owner, "m_spinRadiusMin", g_jjWhirlpoolSpinRadiusMin);
    m_spinRadiusMax = GetScriptFloat(IComponent::m_owner, "m_spinRadiusMax", g_jjWhirlpoolSpinRadiusMax);
    m_circleForce = GetScriptFloat(IComponent::m_owner, "m_circleForce", g_jjWhirlpoolCircleForce);
    m_pullForce = GetScriptFloat(IComponent::m_owner, "m_pullForce", g_jjWhirlpoolPullForce);
    m_playerSpeedMultiplier =
        GetScriptFloat(IComponent::m_owner, "m_playerSpeedMultiplier", g_jjWhirlpoolPlayerSpeedMultiplier);
    m_playerExitSpeedMultiplier =
        GetScriptFloat(IComponent::m_owner, "m_playerExitSpeedMultiplier", g_jjWhirlpoolPlayerExitSpeedMultiplier);
    m_playerExitSpeedMin =
        GetScriptFloat(IComponent::m_owner, "m_playerExitSpeedMin", g_jjWhirlpoolPlayerExitSpeedMin);
    m_jellyfishSpeedMultiplier =
        GetScriptFloat(IComponent::m_owner, "m_jellyfishSpeedMultiplier", g_jjWhirlpoolJellyfishSpeedMultiplier);
    m_jellyfishExitSpeedMultiplier = GetScriptFloat(IComponent::m_owner, "m_jellyfishExitSpeedMultiplier",
                                                    g_jjWhirlpoolJellyfishExitSpeedMultiplier);
    m_jellyfishExitSpeedMin =
        GetScriptFloat(IComponent::m_owner, "m_jellyfishExitSpeedMin", g_jjWhirlpoolJellyfishExitSpeedMin);
    m_jellyfishExitDeceleration =
        GetScriptFloat(IComponent::m_owner, "m_jellyfishExitDeceleration", g_jjWhirlpoolJellyfishExitDeceleration);
    m_whirlpoolLifetime = GetScriptFloat(IComponent::m_owner, "m_whirlpoolLifetime", g_jjWhirlpoolLifetime);
    m_originYOffset = GetScriptFloat(IComponent::m_owner, "m_originYOffset", g_jjWhirlpoolOriginYOffset);
    m_jellyfishCaughtSpinSpeed =
        GetScriptFloat(IComponent::m_owner, "m_jellyfishCaughtSpinSpeed", g_jjWhirlpoolJellyfishSpinSpeed);
    m_jellyfishSpinAcceleration =
        GetScriptFloat(IComponent::m_owner, "m_jellyfishSpinAcceleration", g_jjWhirlpoolJellyfishSpinAcceleration);
    m_jellyfishSpinAxis = GetScriptVector(IComponent::m_owner, "m_jellyfishSpinAxis",
                                          Vector3(0.0f, 1.0f, 0.0f));
    m_whirlpoolTime = GetScriptFloat(IComponent::m_owner, "m_whirlpoolTime", g_jjWhirlpoolTime);
    m_exitBlockCheckRadius =
        GetScriptFloat(IComponent::m_owner, "m_exitBlockCheckRadius", g_jjWhirlpoolExitBlockCheckRadius);
}

// Grows it, up to its full size, and shows it
inline void IThink_JJ_Whirlpool::Grow(float a_dt)
{
    Vector3 scale = AsWhirlpool(IComponent::m_owner)->m_startScale;
    m_size = m_shrinkRate * a_dt + m_size;
    if (m_size >= 1.0f) {
        m_size = 1.0f;
        m_isFullyGrown = true;
    }
    Matrix matrix = IComponent::m_owner->m_frame->modelling;
    TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
    ScaleMatrix(matrix, scale.x * m_size, scale.y * m_size, scale.z * m_size);
    PlaceObject(IComponent::m_owner, &matrix);
    ShowObject(IComponent::m_owner, true);
}

// Adds a_object's handle to a_list, if it isn't in it yet
static inline void AddOnce(Array<GameObjectHandle>& a_list, GameObject* a_object)
{
    GameObjectHandle handle(a_object);
    if (a_list.Find(handle) == -1) {
        a_list.Add(handle);
    }
}

// Has a_world free a_object
static inline void QueueDestroy(World* a_world, GameObject* a_object)
{
    AddOnce(a_world->m_destroyQueue, a_object);
}

// 0x801913F0
void IThink_JJ_Whirlpool::Update(float a_dt)
{
#if FIX_BUGS
    if (GetManagerObject() != 0 && JJ_GetManagerThink(GetManagerObject())->m_scriptedState)
#else
    if (JJ_GetManagerThink(GetManagerObject())->m_scriptedState)
#endif
    {
        return;
    }
    // It can't catch anything until it's half grown
    bool isGrowing;
    if (m_isFullyGrown) {
        isGrowing = false;
    } else if (m_age > m_whirlpoolLifetime) {
        isGrowing = false;
    } else {
        isGrowing = m_size < 1.0f;
    }
    if (isGrowing) {
        Grow(a_dt);
        if (m_size <= 0.5f) {
            return;
        }
    }
    // A player it can't fling out ends it early
    bool wasExpired = m_age > m_whirlpoolLifetime;
    if (m_stuckFlingCount >= 3 && m_age < m_whirlpoolLifetime) {
        m_age = m_whirlpoolLifetime;
    }
    m_age += a_dt;
    if (m_age > m_whirlpoolLifetime && !wasExpired) {
        m_hasJustExpired = true;
        GameObjectHandle handle = IComponent::m_owner->GetHandle();
#if FIX_BUGS
        if (GetManagerObject() != 0) {
            JJ_GetManagerThink(GetManagerObject())->AddOrRemoveWhirlpool(handle, false);
        }
#else
        JJ_GetManagerThink(GetManagerObject())->AddOrRemoveWhirlpool(handle, false);
#endif
    } else {
        m_hasJustExpired = false;
    }
    // Shrinks away, then destroys itself
    if (m_age > m_whirlpoolLifetime) {
        Matrix matrix = IComponent::m_owner->m_frame->modelling;
        m_size = -(m_shrinkRate * a_dt - m_size);
        if (m_size < 0.0f) {
            CallScriptFunction(IComponent::m_owner, "OnDestroy");
            World* owningWorld = IComponent::m_owner->m_world;
            QueueDestroy(owningWorld, IComponent::m_owner);
            return;
        }
        TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
        const Vector3& scale = AsWhirlpool(IComponent::m_owner)->m_startScale;
        ScaleMatrix(matrix, scale.x * m_size, scale.y * m_size, scale.z * m_size);
        PlaceObject(IComponent::m_owner, &matrix);
    }
    SBLevel* world = static_cast<SBLevel*>(IComponent::m_owner->m_world);
    if (world != 0) {
        float x = IComponent::m_owner->m_frame->modelling.pos.x;
        float z = IComponent::m_owner->m_frame->modelling.pos.z;
        for (unsigned int i = 0; i < world->m_playerObjects.m_size; i++) {
            if (JJ_GetHandle(world->m_playerObjects, i).m_value != 0) {
                GameObject* object = JJ_LookUp(JJ_GetHandle(world->m_playerObjects, i));
                if (object != 0) {
                    float dx = x - object->m_frame->modelling.pos.x;
                    float dz = z - object->m_frame->modelling.pos.z;
                    UpdateCatch<IThink_JJ_Player>(object, dx * dx + dz * dz, a_dt);
                    if (JJ_GetPlayerThink(object)->m_whirlpool.HasLeft()
                        && JJ_GetPlayerThink(object)->m_whirlpool.m_isFlung) {
                        if (JJ_GetPlayerThink(object)->CanUnload(0)) {
                            JJ_GetPlayerThink(object)->ReleaseAllJellyfish();
                        }
                        CallScriptFunction(object, "OnWhirlpoolFlung");
                    }
                }
            }
        }
        for (unsigned int j = 0; j < world->m_jellyfish.m_size; j++) {
            GameObject* object = JJ_LookUp(JJ_GetHandle(world->m_jellyfish, j));
            if (object != 0) {
                float dx = x - object->m_frame->modelling.pos.x;
                float dz = z - object->m_frame->modelling.pos.z;
                UpdateCatch<IThink_JJ_Jellyfish>(object, dx * dx + dz * dz, a_dt);
                if (JJ_GetJellyfishThink(object)->m_whirlpool.HasLeft()
                    && JJ_GetJellyfishThink(object)->m_aiState == AIS_LAUNCHED) {
                    LookAlong(object, JJ_GetJellyfishThink(object)->m_lastMove, Vector3(0.0f, 1.0f, 0.0f));
                }
            }
        }
    }
}

// 0x80191B70
float IThink_JJ_Whirlpool::GetRadius() const
{
    return m_entryRadius;
}

// 0x80191B78
float IThink_JJ_Whirlpool::GetRadiusFor(GameObject* a_object) const
{
    if (a_object->GetType() == GOT_JJ_PLAYER) {
        return GetPlayerRadius(JJ_GetPlayerThink(a_object));
    }
    return m_entryRadius;
}

// 0x80191BE4
float IThink_JJ_Whirlpool::GetPlayerRadius(IThink_JJ_Player* a_player) const
{
    return GetRadiusAt(a_player->GetSkill());
}

// 0x80191C1C
float IThink_JJ_Whirlpool::GetRadiusAt(float a_skill) const
{
    return Lerp(0.8f * m_entryRadius, 1.2f * m_entryRadius, a_skill);
}

// Up to m_spinRadiusRateOfChange either way. Only called inline, so it isn't in the game by itself
float IThink_JJ_Whirlpool::GetRandomRadiusChange() const
{
    return RandRange(-m_spinRadiusRateOfChange, m_spinRadiusRateOfChange);
}

// Sets a_out to a_left - a_right, leaving the height out
static inline void SetFlatDifference(Vector3& a_out, const Vector3& a_left, const Vector3& a_right)
{
    SetVector(a_out, a_left.x - a_right.x, 0.0f, a_left.z - a_right.z);
}

// 1 in the middle, 0 at a_reach
static inline float GetCloseness(float a_distance, float a_reach)
{
    return Lerp(1.0f, 0.0f, a_distance / a_reach);
}

// 0x80191C3C
void IThink_JJ_Whirlpool::PullIn(GameObject* a_object, OccupantTracker* a_tracker, float a_dt)
{
    if (a_dt == 0.0f) {
        return;
    }
    Vector3 center = PositionOf(IComponent::m_owner);
    Vector3 position = PositionOf(a_object);
    Vector3 offset;
    SetFlatDifference(offset, center, position);
    float distanceSq = offset.LengthSquared();
    float distance = sqrtf(distanceSq);
    float closeness = GetCloseness(distance, GetRadiusFor(a_object));
    if (closeness <= 0.01f) {
        a_tracker->ResetTime();
        return;
    }
    // Within twice the spinning radius, the pull fades to 0 at the radius
    float inner = closeness;
    float change = a_dt * GetRandomRadiusChange();
    m_spinRadius = ClampToRange(m_spinRadius + change, m_spinRadiusMin, m_spinRadiusMax);
    float radius = m_spinRadius;
    a_tracker->m_isNearCentre = distance <= 1.5f * radius;
    if (distance <= 2.0f * radius) {
        inner = ClampToRange(distance / radius - 1.0f, g_jjSpinInnerMin, g_jjSpinInnerMax);
    }
    Vector3 side(offset.z, 0.0f, -offset.x);
    Normalize(offset);
    float circle = closeness * m_circleForce;
    inner *= m_pullForce;
    Vector3 velocity;
    AssignVector(velocity, side * circle + offset * inner);
    // A jellyfish leaves sideways, a player straight out
    Vector3 wayOut = a_object->GetType() == GOT_JJ_JELLYFISH ? side : -offset;
    if (!a_tracker->m_isFlung) {
        a_tracker->GetWayOut() = wayOut;
    }
    bool isFlingingOut = ShouldFlingOut(a_object, &position, a_tracker, wayOut);
    if (a_object->GetType() == GOT_JJ_JELLYFISH) {
        MoveJellyfish(a_object, a_tracker, velocity, isFlingingOut, a_dt, closeness);
    } else if (a_object->GetType() == GOT_JJ_PLAYER) {
        MovePlayer(a_object, a_tracker, velocity, isFlingingOut, a_dt, closeness);
    }
}

// 0x80192220
void IThink_JJ_Whirlpool::MovePlayer(GameObject* a_player, OccupantTracker* a_tracker, Vector3 a_velocity,
                                     bool a_isFlingingOut, float a_dt, float a_closeness)
{
    IMoveBiPed* mover = GetBiPed(a_player);
    a_velocity *= m_playerSpeedMultiplier;
    if (mover == 0) {
        return;
    }
    float speed = sqrtf(GetLastMove(JJ_GetPlayerThink(a_player)).LengthSquared());
    if (a_isFlingingOut) {
        float speedPerSecond = Lesser(speed / a_dt, s_maxFlingSpeed);
        float exitSpeed = Greater(m_playerExitSpeedMin, speedPerSecond * m_playerExitSpeedMultiplier);
        if (!a_tracker->m_isFlung || speed <= 0.000001f) {
            float exit = exitSpeed;
            if (a_tracker->m_isFlung) {
                float farness = 1.0f - a_closeness;
                m_stuckFlingCount++;
                if (farness <= 0.4f) {
                    farness = 0.0f;
                }
                exit *= ClampToRange(1.0f - farness, g_jjExitKeepMin, g_jjExitKeepMax);
            }
            mover->SetSpeed(0.0f);
            Vector3 wayOut;
            AssignVector(wayOut, a_tracker->GetWayOut());
            wayOut.y = 0.7f;
            mover->ApplyPhysicsImpulse(&(wayOut * exit));
        }
        a_tracker->m_isFlung = true;
        return;
    }
    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
    mover->SetScriptFlags(MOVE_OPT_DIRECTION);
    mover->SetTarget(&Vector3(a_velocity.z, 0.0f, -a_velocity.x));
    mover->Update(5.0f * a_dt * a_closeness);
    mover->MoveBy(&(a_velocity * a_dt), false);
}

// 0x8019259C
void IThink_JJ_Whirlpool::MoveJellyfish(GameObject* a_jellyfish, OccupantTracker* a_tracker, Vector3 a_velocity,
                                        bool a_isFlingingOut, float a_dt, float a_closeness)
{
    IMoveFly* mover = static_cast<IMoveFly*>(a_jellyfish->m_move);
    Vector3 position(a_jellyfish->m_frame->modelling.pos);
    if (mover == 0) {
        return;
    }
    float speed = sqrtf(GetLastMove(JJ_GetJellyfishThink(a_jellyfish)).LengthSquared());
    a_velocity *= m_jellyfishSpeedMultiplier;
    if (a_isFlingingOut) {
        float speedPerSecond = Lesser(speed / a_dt, s_maxFlingSpeed);
        float exit = Greater(m_jellyfishExitSpeedMin, speedPerSecond * m_jellyfishExitSpeedMultiplier);
        if (!a_tracker->m_isFlung || speed == 0.0f) {
            float deceleration = m_jellyfishExitDeceleration;
            mover->SetAcceleration(0.0f);
            mover->SetDeceleration(0.0f);
            Vector3& wayOut = a_tracker->GetWayOut();
            float x = wayOut.x, y = wayOut.y, z = wayOut.z;
            Vector3 direction(x, y, z);
            direction.y = 0.0f;
            LookAlong(a_jellyfish, Vector3(direction.x, 0.0f, direction.z), Vector3(0.0f, 1.0f, 0.0f));
            JJ_GetJellyfishThink(a_jellyfish)->Push(&direction, exit, deceleration);
        }
        a_tracker->m_isFlung = true;
        return;
    }
    float spin = 0.0f;
    if (!a_tracker->HasArrived()) {
        spin = JJ_GetJellyfishThink(a_jellyfish)->m_spinSpeed;
    }
    MoveTowards(&spin, m_jellyfishCaughtSpinSpeed, a_dt * m_jellyfishSpinAcceleration);
    JJ_GetJellyfishThink(a_jellyfish)->m_spinSpeed = spin;
    Vector3 axis = m_jellyfishSpinAxis;
    Matrix matrix = a_jellyfish->m_frame->modelling;
    RtQuat rotation;
    QuatFromAxisAngle(&rotation, reinterpret_cast<const RwV3d*>(&axis),
                      a_closeness * (a_dt * (0.017453292f * spin)), 1);
    MatrixRotate(&matrix, &rotation);
    matrix.pos.x = position.x;
    matrix.pos.y = position.y;
    matrix.pos.z = position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_jellyfish->m_frame, &matrix, 0);
    mover->MoveBy(a_velocity * a_dt);
    if (JJ_GetJellyfishThink(a_jellyfish)->m_aiState == AIS_LAUNCHED) {
        if (a_tracker->HasBeenInLongerThan(0.2f)) {
            mover->SetSpeed(0.0f);
            mover->SetFlags(0);
            return;
        }
        Vector3 heading = GetLastMove(JJ_GetJellyfishThink(a_jellyfish));
        heading.y = 0.0f;
        Normalize(heading);
        const Vector3* target = mover->GetTarget();
        float magnitude = Length(*target);
        heading *= magnitude;
        if (mover->GetScriptFlags() & MOVE_OPT_DIRECTION) {
            mover->SetTarget(&heading);
            return;
        }
        mover->SetTarget(&(position + heading));
    }
}

// 0x80192D70
bool IThink_JJ_Whirlpool::ShouldFlingOut(GameObject* a_object, const Vector3* a_position,
                                         OccupantTracker* a_tracker, Vector3 a_direction)
{
    float flingTime = m_whirlpoolTime;
    if (a_object->GetType() == GOT_JJ_PLAYER) {
        flingTime *= Lerp(0.8f, 1.2f, JJ_GetPlayerThink(a_object)->GetSkill());
    }
    bool isFlingingOut = false;
    if (a_object->GetType() == GOT_JJ_PLAYER) {
        isFlingingOut = a_tracker->m_time >= flingTime;
    }
    if (m_hasJustExpired && a_tracker->m_time > 0.4f) {
        isFlingingOut = true;
    } else if (isFlingingOut && a_object->GetType() == GOT_JJ_PLAYER && !a_tracker->m_isExitClear) {
        Normalize(&a_direction);
        if (!IsExitClear(a_position, &a_direction)) {
            isFlingingOut = false;
        } else {
            a_tracker->m_isExitClear = true;
            m_stuckFlingCount = 0;
        }
    }
    return isFlingingOut;
}

// 0x80192FF0
bool IThink_JJ_Whirlpool::IsExitClear(const Vector3* a_position, const Vector3* a_direction)
{
    CollisionWorld* collision = g_world->m_collisionWorld;
    float radius = 0.2f + GetRadiusAt(1.0f);
    Vector3 from = *a_position;
    from.y += m_exitBlockCheckRadius;
    Vector3 direction = *a_direction;
    Normalize(direction);
    Vector3 to = from + direction * radius;
    CollisionHit hit;
    if (collision->CastSphere(m_exitBlockCheckRadius, &from, &to, &hit, GROUP_LEVEL_ONLY,
                              reinterpret_cast<unsigned int>(
                                             IComponent::m_owner->m_zones[0]))) {
        return false;
    }
    return true;
}

// 0x801931E8
GameObject* IThink_JJ_Whirlpool::GetManagerObject()
{
    if (m_manager.m_value == 0) {
        IScript* script = IComponent::m_owner->m_script;
        const char* name = "OBJ_manager";
        name = script->GetString("m_managerObjectName", name);
        if (name != 0) {
            GameObject* object = IComponent::m_owner->m_world->FindObject(name);
            //! @bug: object isn't checked for NULL, unlike in the player's and jellyfish's copies, so a
            //! level without the manager would crash. The game's level has it
#if FIX_BUGS
            if (object == 0) {
                return 0;
            }
#endif
            m_manager = object->GetHandle();
            return object;
        }
        return 0;
    }
    return JJ_LookUp(m_manager);
}

// 0x801932A8
bool IThink_JJ_Whirlpool::Activate()
{
    IRender* render = IComponent::m_owner->m_render;
    if (render != 0) {
        render->Enable(false);
    }
    return true;
}

// 0x801932D0
void IThink_JJ_Whirlpool::Deactivate()
{
}

// 0x801932D4
void BindJJWhirlpoolLib(gmMachine* a_machine)
{
}
