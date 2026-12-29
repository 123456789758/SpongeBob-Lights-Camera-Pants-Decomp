// Breakin' Out: the manager's think part. It collects the level's spots (where the springpads move,
// where inmates climb down, the sheet ropes, the containment pen) and hands them out, steers things
// round what's in their way, and binds BOGetJailFishCount and BOSpawnJailFish.
// The file name and the names are made up; the gmf functions are named after their script functions.

#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "game/minigames/jail/breakinout/IThink_BO_Player.h"
#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "game/minigames/jail/breakinout/BOJailfish.h"
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/jail/breakinout/IThink_BO_Jailfish.h"
#include "game/minigames/jail/breakinout/BO_VectorUtil.h"
#include "game/system/SBLevel.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/UnlockIds.h"
#include "game/util/RenderMatrix.h"
#include "game/rendering/Viewport.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/macros.h"
#include "engine/math/FlatDistance.h"

inline Vector3::Vector3() {}

// From BO_ComputerPlayer.cpp; its header doesn't declare it
template <class K>
GameObjectHandle BO_FindBest(const Array<GameObjectHandle>& a_list, K a_key,
                             float (*a_score)(const GameObjectHandle*, K),
                             bool (*a_better)(const float*, const float*),
                             bool (*a_filter)(const GameObjectHandle*, void*), void* a_filterArg, float* a_best);

IThink_BO_Manager::IThink_BO_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_playerCount = 0;
    m_minX = 3.4028235e38f;
    m_maxX = -3.4028235e38f;
    m_minZ = 3.4028235e38f;
    m_maxZ = -3.4028235e38f;
}

// 0x802350B4
IThink_BO_Manager::~IThink_BO_Manager() {
}

// 0x802351B0
IThink_BO_Manager* CreateIThink_BO_Manager(GameObject* a_owner, IThink_BO_ManagerData* a_data) {
    IThink_BO_Manager* manager = (IThink_BO_Manager*)MemAlloc(sizeof(IThink_BO_Manager), 0);
    new (manager) IThink_BO_Manager;
    manager->SetOwner(a_owner);
    manager->m_collectReach = a_data->m_collectReach;
    manager->m_safeSpotName = a_data->m_safeSpotName;
    manager->m_hotSpotName = a_data->m_hotSpotName;
    manager->m_collectionName = a_data->m_collectionName;
    manager->m_escapeName = a_data->m_escapeName;
    manager->m_spawnName = a_data->m_spawnName;
    manager->m_containmentName = a_data->m_containmentName;
    manager->m_ropeName = a_data->m_ropeName;
    manager->m_lightWallName = a_data->m_lightWallName;
    manager->m_lightBoundsName = a_data->m_lightBoundsName;
    manager->m_collisionWallName = a_data->m_collisionWallName;
    BindBOJailfishLib(g_scriptMachine);
    return manager;
}

// 0x80235358
void IThink_BO_Manager::Release() {
    this->~IThink_BO_Manager();
    MemFree(this);
}

// 0x8023539C
void IThink_BO_Manager::Update(float a_dt) {
    UpdateLighting();
}

// 0x802353BC
// Collects the level's objects by name (OBJ_rope01, ...) and counts the players
bool IThink_BO_Manager::Activate() {
    Array<GameObject*> objects;
    unsigned int i;
    FindNumberedObjects(&objects, m_ropeName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        GetManagerObject()->RegisterRope(GameObjectHandle(objects.m_data[i]), true);
    }
    FindNumberedObjects(&objects, m_safeSpotName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        AddSpringpadSpot(objects.m_data[i], SPOTS_SAFE);
    }
    FindNumberedObjects(&objects, m_hotSpotName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        AddSpringpadSpot(objects.m_data[i], SPOTS_HOT);
    }
    FindNumberedObjects(&objects, m_collectionName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        AddRopePlace(objects.m_data[i], PLACES_COLLECTION);
    }
    FindNumberedObjects(&objects, m_escapeName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        AddRopePlace(objects.m_data[i], PLACES_ESCAPE);
    }
    FindNumberedObjects(&objects, m_spawnName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        AddSpawnPlace(objects.m_data[i]);
    }
    FindNumberedObjects(&objects, m_containmentName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        AddContainmentPlace(objects.m_data[i]);
    }
    FindNumberedObjects(&objects, m_lightWallName, 1, 2, true);
    for (i = 0; i < objects.m_size; i++) {
        AddToBounds(objects.m_data[i]);
    }
    SBLevel* level = static_cast<SBLevel*>(g_world);
    for (int player = 0; player < level->GetPlayerObjects().Size(); player++) {
        if (level->GetPlayerObjects()[player].m_value != 0) {
            m_playerCount++;
        }
    }
    return true;
}

// 0x802356CC
Vector3* IThink_BO_Manager::TakeSpot(const Vector3* a_position, int a_set) {
    BO_SpringpadSpot* best = 0;
    float bestDistance = 3.4028235e38f;
    Array<BO_SpringpadSpot>& spots = m_springpadSpots[a_set];
    for (unsigned int i = 0; i < spots.m_size; i++) {
        BO_SpringpadSpot& spot = spots[i];
        if (!spot.m_isTaken) {
            float dx = spot.m_position.x - a_position->x;
            float dz = spot.m_position.z - a_position->z;
            float distance = dx * dx + dz * dz;
            if (best == 0 || distance < bestDistance) {
                best = &spot;
                bestDistance = distance;
            }
        }
    }
    if (best != 0) {
        best->m_isTaken = true;
        return &best->m_position;
    }
    return 0;
}

// The index of the last spot whose position is a_position (-1 if none)
static inline unsigned int FindSpot(const Array<BO_SpringpadSpot>& a_spots,
                                    const Vector3* a_position) {
    if (a_spots.m_size == 0) {
        return -1;
    }
    unsigned int index = a_spots.m_size - 1;
    do {
        if (&a_spots.m_data[index].m_position == a_position) {
            return index;
        }
    } while (index-- != 0);
    return -1;
}

// 0x80235768
void IThink_BO_Manager::FreeSpot(const Vector3* a_position, int a_set) {
    Array<BO_SpringpadSpot>& spots = m_springpadSpots[a_set];
    unsigned int index = FindSpot(spots, a_position);
    if (index != -1) {
        spots.m_data[index].m_isTaken = false;
    }
}

// 0x802357DC
Vector3 IThink_BO_Manager::GetNearestHotSpot(const Vector3* a_position) {
    BO_SpringpadSpot* best = 0;
    float bestDistance = 3.4028235e38f;
    for (unsigned int i = 0; i < m_springpadSpots[SPOTS_HOT].m_size; i++) {
        BO_SpringpadSpot& spot = m_springpadSpots[SPOTS_HOT].m_data[i];
        float dx = spot.m_position.x - a_position->x;
        float dz = spot.m_position.z - a_position->z;
        float distance = dx * dx + dz * dz;
        if (best == 0 || distance < bestDistance) {
            best = &spot;
            bestDistance = distance;
        }
    }
    return best->m_position;
}

// 0x8023585C
BO_RopePlace IThink_BO_Manager::GetCollectionPlace(const Vector3* a_position) {
    return GetRopePlace(a_position, PLACES_COLLECTION);
}

// 0x8023588C
BO_RopePlace IThink_BO_Manager::GetEscapePlace(const Vector3* a_position) {
    return GetRopePlace(a_position, PLACES_ESCAPE);
}

// 0x802358BC
BO_RopePlace IThink_BO_Manager::GetRopePlace(const Vector3* a_position, int a_which) {
    return BO_FindNearestPlace(a_position, m_ropePlaces[a_which], false);
}

// 0x80235904
BO_IndexedPlace IThink_BO_Manager::TakeContainmentPlace(const Vector3* a_position) {
    return BO_FindNearestPlace(a_position, m_containmentPlaces, true);
}

// 0x80235940
void IThink_BO_Manager::ReturnContainmentPlace(const BO_IndexedPlace& a_place) {
    m_containmentPlaces.Add(a_place);
}

// Whether the inmate can be collected (a_readyOnly: only while it's waiting on the rope)
static inline bool IsCollectableInmate(BOJailfish* a_inmate, bool a_readyOnly) {
    if (a_readyOnly) {
        return GetInmateThink(a_inmate)->IsCollectable();
    }
    return a_inmate->GetThink()->IsCollectable() || a_inmate->GetThink()->IsNearlyDown();
}

static inline BO_RopePlace GetRopePlaceOf(GameObject* a_inmate) {
    return GetInmateThink(a_inmate)->m_spawnPlace;
}

// 0x802359CC
// An inmate whose rope is within reach of a_position; unless a_keep, it's taken off the list and its
// spawn place is free again
GameObjectHandle IThink_BO_Manager::FindInmate(const RwV3d* a_position, bool a_keep, bool a_readyOnly) {
    if (m_collectableInmates.m_size == 0) {
        return GameObjectHandle();
    }
    float reachSq = GetCollectReachSq();
    for (unsigned int i = 0; i < m_collectableInmates.m_size; i++) {
        BOJailfish* inmate = Deref<BOJailfish>(m_collectableInmates.m_data[i]);
        if (IsCollectableInmate(inmate, a_readyOnly)) {
            BO_RopePlace place = GetRopePlaceOf(inmate);
            const Vector3& spot = place.m_position;
            if (FlatDistanceSquared(spot, *a_position) <= reachSq) {
                if (!a_keep) {
                    m_spawnPlaces.Add(place);
                    m_collectableInmates.RemoveAt(i);
                }
                return inmate->GetHandle();
            }
        }
    }
    return GameObjectHandle();
}

// 0x80235C04
GameObjectHandle IThink_BO_Manager::FindReadySpringpad(const Vector3* a_position) {
    return FindNearest(GetManagerObject()->m_springpads, a_position, IsSpringpadReady, this);
}

// 0x80235C6C
bool IThink_BO_Manager::HasInmateInReach(const GameObject* a_object) {
    return FindInmate(&a_object->GetMatrix().pos, true, false).m_value != 0;
}

// 0x80235CB4
bool IThink_BO_Manager::IsSpringpadReady(const GameObjectHandle* a_handle, IThink_BO_Manager* a_manager) {
    BOSpringpad* springpad = Deref<BOSpringpad>(*a_handle);
    return springpad->GetThink()->IsReady();
}

// 0x80235D20
// Each player calls this every frame. Once all have, their lists of touched objects are cleared
void IThink_BO_Manager::OnPlayerUpdated(GameObject* a_player) {
    if (m_updatedPlayers.Find(a_player->m_handle) == -1) {
        m_updatedPlayers.Add(a_player->m_handle);
    }
    if (m_updatedPlayers.m_size >= m_playerCount) {
        for (unsigned int i = 0; i < m_updatedPlayers.m_size; i++) {
            BOPlayer* object = Deref<BOPlayer>(m_updatedPlayers.m_data[i]);
            IThink_BO_Player* player = object->GetThink();
            player->m_touched.Resize(0);
        }
        m_updatedPlayers.Resize(0);
    }
}

// 0x80235EAC
GameObjectHandle IThink_BO_Manager::GetLightBounds() {
    if (m_lightBounds.m_value == 0) {
        GameObject* object = g_world->FindObject(m_lightBoundsName);
        if (object != 0) {
            m_lightBounds = object->m_handle;
        }
    }
    return m_lightBounds;
}

// 0x80235F10
GameObjectHandle IThink_BO_Manager::GetCollisionWall() {
    if (m_collisionWall.m_value == 0) {
        GameObject* object = g_world->FindObject(m_collisionWallName);
        if (object != 0) {
            m_collisionWall = object->m_handle;
        }
    }
    return m_collisionWall;
}

// 0x80235F74
// Where the light bounds object (OBJ_spotlightBoundingFailsafe) is
const RwV3d& IThink_BO_Manager::GetMiddle() {
    return GetObject(m_lightBounds)->m_frame->modelling.pos;
}

// 0x80235FB4
void IThink_BO_Manager::AddInmate(const GameObjectHandle& a_handle) {
    m_collectableInmates.Add(a_handle);
}

// Counts the time spent on one obstacle; true while the side should be reversed
static inline bool UpdateGoRoundTimer(float* a_time, float a_dt) {
    bool isReversed = false;
    *a_time += a_dt;
#if FIX_BUGS
    if (*a_time > 5.0f) {
        *a_time = 0.0f;
    }
#endif
    if (*a_time > 2.5f) {
        isReversed = true;
        //! @bug: never true (the test above takes every time over 2.5), so the timer isn't reset: after
        //! 2.5 s on one obstacle a springpad (only they use this) keeps going round the other way
        //! instead of switching back.
    } else if (*a_time > 5.0f) {
        *a_time = 0.0f;
    }
    return isReversed;
}

void BO_PickGoRound(GameObject* a_object, CollisionObject* a_body, IMove* a_mover, BO_GoRoundState* a_state);
void BO_SteerRound(CollisionObject* a_body, const CollisionObject* a_obstacle, IMove* a_mover, int a_side,
                   BO_GoRoundState* a_state, float a_dt);

// A script variable set on an object while something is going round it
static const char s_beingCircledName[] = "im_isBeingCircled";

// 0x80236024
bool BO_UpdateGoRound(GameObject* a_object, int a_side, BO_GoRoundState* a_state, float a_dt) {
    IMove* mover = a_object->m_move;
    CollisionObject* body = a_object->m_collide->m_object;
    BO_PickGoRound(a_object, body, mover, a_state);
    bool isSteered = false;
    IScript* script = a_object->GetOrCreateScript();
    float wait = script->GetFloat(s_beingCircledName, 0.0f);
    if (mover->GetFlags() == MOVE_STATE_TO_TARGET && wait <= 0.0f) {
        GameObjectSlot& slot = g_objectSlots.m_data[a_state->m_obstacle.m_parts.m_slot];
        GameObject* target = slot.Get(a_state->m_obstacle.m_parts.m_generation);
        if (target != 0) {
            isSteered = true;
            BO_SteerRound(body, target->m_collide->m_object, mover, a_side, a_state, a_dt);
            target->GetOrCreateScript()->SetFloat(s_beingCircledName, 0.5f);
        }
    }
    if (a_state->m_isSteering && !isSteered) {
        mover->SetFlags(0);
        a_state->m_isSteering = false;
    }
    if (wait > 0.0f) {
        script->SetFloat(s_beingCircledName, wait - a_dt);
    }
    return a_state->m_obstacle.m_value != 0;
}

// 0x802361C0
// After 0.5 s without getting nearer or turning towards its target, the mover should stop to turn for a second
bool BO_UpdateStuckCheck(GameObject* a_object, BO_StuckCheck* a_check, float a_dt) {
    IMove* mover = a_object->m_move;
    bool isStuck = false;
    if (mover->GetFlags() == MOVE_STATE_TO_TARGET || mover->GetFlags() == MOVE_STATE_STOP_TO_TURN) {
        CollisionObject* body = a_object->m_collide->m_object;
        Vector3 goal = GetMoveTarget(mover);
        if (a_check->m_isSet && IsNear(a_check->m_target, goal, 0.1f)) {
            float distance = sqrtf((body->m_center - goal).LengthSquared());
            Vector3 direction = Normalized(a_object->m_frame->modelling.at);
            if (distance < a_check->m_distance || Dot(direction, a_check->m_direction) < 0.9f) {
                a_check->m_heldTime = 0.0f;
                a_check->m_distance = distance;
                a_check->m_direction = direction;
            } else {
                a_check->m_heldTime += a_dt;
                if (a_check->m_heldTime > 1.5f) {
                    a_check->m_heldTime = 0.0f;
                } else if (a_check->m_heldTime > 0.5f) {
                    isStuck = true;
                }
            }
        } else {
            a_check->m_target = goal;
            a_check->m_distance = 3.4028235e38f;
            a_check->m_direction = Vector3(0.0f, 0.0f, 0.0f);
            a_check->m_heldTime = 0.0f;
            a_check->m_isSet = true;
        }
        if (isStuck) {
            //! @bug: a biped's next Update clears this flag (only springpads use this check, and they're
            //! bipeds), so the mover isn't held for the second: it stops briefly and the check starts over
            mover->SetFlags(MOVE_STATE_STOP_TO_TURN);
        } else if (mover->GetFlags() == MOVE_STATE_STOP_TO_TURN) {
            mover->SetFlags(MOVE_STATE_TO_TARGET);
        }
    } else {
        a_check->m_isSet = false;
    }
    return isStuck;
}

// 0x80236630
BOManager* IThink_BO_Manager::GetManagerObject() {
    return static_cast<BOManager*>(IComponent::m_owner);
}

// 0x80236638
float IThink_BO_Manager::GetCollectReachSq() {
    return m_collectReach * m_collectReach;
}

// Whether a_first and a_second point much the same way, once a_distance has reached a_radius
static inline bool HasPassed(const Vector3& a_first, const Vector3& a_second, float a_firstLength,
                             float a_secondLength, float a_distance, float a_radius) {
    if (a_distance < a_radius || a_firstLength < 0.2f || a_secondLength < 0.2f) {
        return false;
    }
    return Dot(a_second, a_first) / a_firstLength / a_secondLength > 0.6f;
}

static inline void SetFlatDifference(Vector3& a_out, const Vector3& a_to,
                                     const Vector3& a_from) {
    SetDifference(a_out, a_to, a_from);
    a_out.y = 0.0f;
}
// The flat direction; returns the length
static inline float SetFlatDirection(Vector3& a_out, const Vector3& a_to,
                                     const Vector3& a_from) {
    SetFlatDifference(a_out, a_to, a_from);
    return Normalize(a_out);
}

// 0x80236644
// Picks what to go round: a player, inmate or springpad it touches that is ahead of it. Otherwise
// the last one stays until it has been passed
void BO_PickGoRound(GameObject* a_object, CollisionObject* a_body, IMove* a_mover,
                    BO_GoRoundState* a_state) {
    CollisionContact* contact = 0;
    if (a_mover->GetFlags() != 0) {
        contact = a_body->GetContacts();
    }
    GameObjectHandle obstacle;
    for (; contact != 0; contact = contact->m_next) {
        GameObjectHandle handle = GetOtherContactObject(contact, &a_object->m_handle);
        GameObject* other = GetObject(handle);
        const RwMatrixTag& frame = a_object->GetMatrix();
        Vector3 goal = GetMoveTarget(a_mover);
        Vector3 toGoal;
        SetFlatDifference(toGoal, goal, frame.pos);
        Vector3 toOther;
        SetFlatDifference(toOther, other->GetMatrix().pos, a_object->GetMatrix().pos);
        if (Dot(toGoal, toOther) > 0.0f
            && (other->GetType() == GOT_BO_PLAYER || other->GetType() == GOT_BO_JAILFISH
                || other->GetType() == GOT_BO_SPRINGPAD)) {
            obstacle = handle;
            if (handle == a_state->m_obstacle || a_state->m_obstacle.m_value == 0) {
                break;
            }
        }
    }
    if (obstacle.m_value != 0) {
        GameObjectHandle previous = a_state->m_obstacle;
        if (previous.m_value == 0) {
            a_state->m_side = 0;
            a_state->m_start = GetMoveTarget(a_mover);
            a_state->m_visited.Resize(0);
        }
        if (!(previous == obstacle) && a_state->m_visited.Find(obstacle) == -1) {
            a_state->m_obstacle = obstacle;
            a_state->m_time = 0.0f;
            GameObject* object = GetObject(a_state->m_obstacle);
            a_state->m_radius = GetObjectRadius(a_object);
            a_state->m_obstacleRadius = GetObjectRadius(object);
            a_state->m_visited.Add(obstacle);
        }
        return;
    }
    GameObject* object = GetObject(a_state->m_obstacle);
    if (object == 0) {
        return;
    }
    CollisionObject* obstacleBody = object->m_collide->m_object;
    // Only while the obstacle still blocks it
    int mask = a_body->m_group;
    mask = obstacleBody->m_blockMask & mask;
    if (mask <= 0) {
        a_state->m_obstacle.m_value = 0;
        return;
    }
    Vector3 center = obstacleBody->m_center;
    Vector3 goal = GetMoveTarget(a_mover);
    Vector3 offset;
    float distance = SetFlatDirection(offset, a_state->m_start, center);
    offset = offset * a_state->m_obstacleRadius;
    Vector3 edge;
    SetSum(edge, center, offset);
    Vector3 startToEdge;
    SetFlatDifference(startToEdge, edge, a_state->m_start);
    Vector3 selfToEdge;
    SetFlatDifference(selfToEdge, edge, a_body->m_center);
    float startLength = Length(startToEdge);
    float selfLength = Length(selfToEdge);
    bool isPassed = HasPassed(startToEdge, selfToEdge, startLength, selfLength, distance, a_state->m_obstacleRadius);
    float reach = 0.2f + (0.4f + (a_state->m_radius + a_state->m_obstacleRadius));
    Vector3 position = a_object->GetMatrix().pos;
    if (isPassed || FlatLength(center.x - position.x, center.z - position.z) > reach) {
        a_state->m_obstacle.m_value = 0;
    }
}

// Sets the mover's target a step from a_from
static inline void MoveMover(IMove* a_mover, const Vector3& a_from, const Vector3& a_step) {
    Vector3 target = a_from + a_step;
    static_cast<IMoveBiPed*>(a_mover)->SetTarget(&target);
}

// 0x80236E40
// Steers round the obstacle. a_side is 1 or 2, or 0 to pick by where the start is
void BO_SteerRound(CollisionObject* a_body, const CollisionObject* a_obstacle, IMove* a_mover, int a_side,
                   BO_GoRoundState* a_state, float a_dt) {
    float radius = a_state->m_radius + a_state->m_obstacleRadius;
    Vector3 toObstacle = a_obstacle->m_center - a_body->m_center;
    toObstacle.y = 0.0f;
    float distance = sqrtf(toObstacle.LengthSquared());
    float angle = RemapClamped(distance, radius, 0.4f + radius, 110.0f, 80.0f);
    if (a_side == 0) {
        if (a_state->m_side == 0) {
            Vector3 normal(-(a_state->m_start.z - a_obstacle->m_center.z), 0.0f,
                           a_state->m_start.x - a_obstacle->m_center.x);
            const Vector3& center = a_obstacle->m_center;
            const Vector3& toCenter = center - a_body->m_center;
            if (Dot(toCenter, normal) < 0.0f) {
                a_state->m_side = 1;
            } else {
                a_state->m_side = 2;
            }
        }
        a_side = a_state->m_side;
    }
    if (UpdateGoRoundTimer(&a_state->m_time, a_dt)) {
        if (a_side == 1) {
            a_side = 2;
        } else if (a_side == 2) {
            a_side = 1;
        }
    }
    if (a_side == 2) {
        angle = -angle;
    }
    Vector3 direction;
    RotateY(&direction, toObstacle, 0.017453292f * angle);
    Normalize(direction);
    a_state->m_isSteering = true;
    MoveMover(a_mover, a_body->m_center, direction);
}

// 0x80237234
// Every render part looks for its lights again, and the manager's zones update their point lights
void IThink_BO_Manager::UpdateLighting() {
    World* world = g_world;
    if (world == 0) {
        return;
    }
    for (ListIterator<GameObjectBase> iterator(&world->m_objects); iterator.IsValid(); ++iterator) {
        GameObject* object = static_cast<GameObject*>(*iterator);
        if (object->m_render != 0) {
            object->m_render->m_findLights = 1;
        }
    }
    for (int i = 0; i < GetManagerObject()->m_zoneCount; i++) {
        GetManagerObject()->m_zones[i]->UpdatePointLights();
    }
}

// 0x80237310
void IThink_BO_Manager::AddToBounds(GameObject* a_object) {
    RwMatrixTag* frame = &a_object->m_frame->modelling;
    m_minX = Lesser(m_minX, frame->pos.x);
    m_maxX = Greater(m_maxX, frame->pos.x);
    m_minZ = Lesser(m_minZ, frame->pos.z);
    m_maxZ = Greater(m_maxZ, frame->pos.z);
}

// 0x80237388
void IThink_BO_Manager::AddSpringpadSpot(GameObject* a_object, int a_set) {
    if (a_object != 0) {
        Vector3 position = a_object->m_frame->modelling.pos;
        m_springpadSpots[a_set].Add(BO_SpringpadSpot(false, position));
    }
}

// 0x80237464
void IThink_BO_Manager::AddRopePlace(GameObject* a_object, int a_which) {
    if (a_object != 0) {
        Vector3 position = a_object->m_frame->modelling.pos;
        GameObjectHandle rope = BO_FindBest<Vector3*>(
            GetManagerObject()->m_ropes, &position,
            reinterpret_cast<float (*)(const GameObjectHandle*, Vector3*)>(FlatDistanceSqToObject),
            IsSmaller, 0, 0, 0);
        m_ropePlaces[a_which].Add(BO_RopePlace(position, m_ropePlaces[a_which].m_size, rope));
    }
}

// 0x80237588
void IThink_BO_Manager::AddContainmentPlace(GameObject* a_object) {
    if (a_object != 0) {
        Vector3 position = a_object->m_frame->modelling.pos;
        m_containmentPlaces.Add(BO_IndexedPlace(position, m_containmentPlaces.m_size));
    }
}

// 0x80237648
void IThink_BO_Manager::AddSpawnPlace(GameObject* a_object) {
    if (a_object != 0) {
        Vector3 position = a_object->m_frame->modelling.pos;
        GameObjectHandle rope = BO_FindBest<Vector3*>(
            GetManagerObject()->m_ropes, &position,
            reinterpret_cast<float (*)(const GameObjectHandle*, Vector3*)>(FlatDistanceSqToObject),
            IsSmaller, 0, 0, 0);
        m_spawnPlaces.Add(BO_RopePlace(position, m_spawnPlaces.m_size, rope));
    }
}

// 0x80237748
void IThink_BO_Manager::Deactivate() {
}

// 0x8023774C
// The near plane of the first camera
Plane BO_GetViewPlane() {
    return GetViewportSidePlane(g_viewportManager->GetFirstViewport());
}

// 0x80237794
// a_position moved straight up onto the view plane, at most 25
Vector3 BO_ProjectUp(const Vector3& a_position) {
    Plane plane = BO_GetViewPlane();
    float height;
    if (!BO_HitPlane(a_position, Vector3(0.0f, 1.0f, 0.0f), plane, &height)) {
        height = 25.0f;
    } else {
        float maxHeight = 25.0f;
        if (height >= maxHeight) {
            height = maxHeight;
        }
    }
    return Vector3(a_position.x, a_position.y + height, a_position.z);
}

// The think part of the object if it's the manager, or NULL
static inline IThink_BO_Manager* GetManagerThink(GameObject* a_object) {
    if (a_object == 0 || a_object->GetType() != GOT_BO_MANAGER) {
        return 0;
    }
    return static_cast<IThink_BO_Manager*>(a_object->m_think);
}

// 0x80237898
// Named after their script functions (real); the gmf prefix is made up
int gmfBOGetJailFishCount(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_BO_Manager* manager = GetManagerThink(object);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(manager->GetManagerObject()->m_inmates.m_size);
    return GM_OK;
}

// Creates an inmate from a template at a random spawn place that's free
inline GameObject* IThink_BO_Manager::SpawnInmate(const char* a_templateName) {
    unsigned int count = m_spawnPlaces.m_size;
    if (count == 0) {
        return 0;
    }
    const char* templateName = a_templateName;
    if (templateName == 0) {
        return 0;
    }
    int index = rand() % count;
    BO_RopePlace& place = m_spawnPlaces[index];
    GameObject* inmate = CreateObjectInRoom(GetManagerObject(), templateName, true);
    RenderMatrix frame = GetRenderMatrix(inmate);
    frame.m_matrix.pos.x = place.m_position.x;
    frame.m_matrix.pos.y = place.m_position.y;
    frame.m_matrix.pos.z = place.m_position.z;
    g_world->MoveObject(inmate, GetManagerObject()->m_zones[0], &frame.m_matrix);
    GetInmateThink(inmate)->m_spawnPlace = place;
    if (index < m_spawnPlaces.m_size) {
        m_spawnPlaces.Erase(index);
    }
    return inmate;
}

// 0x80237960
int gmfBOSpawnJailFish(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_BO_Manager* manager = GetManagerThink(object);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GameObject* inmate = manager->SpawnInmate("TMP_jailfish");
    if (inmate != 0) {
        a_thread->PushUser(inmate->GetOrCreateScript()->GetUserObject());
    } else {
        a_thread->PushNull();
    }
    return GM_OK;
}

gmFunctionEntry s_BO_JailfishLib[] = {
    {"BOGetJailFishCount", gmfBOGetJailFishCount},
    {"BOSpawnJailFish", gmfBOSpawnJailFish},
};

// 0x80237C1C
void BindBOJailfishLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_BO_JailfishLib, ARRAY_SIZE(s_BO_JailfishLib));
}
