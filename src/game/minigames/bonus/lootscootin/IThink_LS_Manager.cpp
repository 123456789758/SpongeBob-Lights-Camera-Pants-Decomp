// Loot Scootin': The manager's think part: it flies ingots into the chest, drops the ones that fall
// off a stack, has the cannonballs knock players over and rocks the ship, and the LS script
// functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.
#include "engine/util/ValueArray.h"
#include "engine/macros.h"
#include "game/system/SBLevel.h"
#include "game/minigames/bonus/lootscootin/LSHelpers.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Manager.h"
#include "game/minigames/bonus/lootscootin/LSPlayer.h"
#include "game/minigames/bonus/lootscootin/IThink_LSPlayer.h"
#include "game/system/SBZone.h"
#include "game/rendering/MaterialManager.h"
#include "game/rendering/Viewport.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/util/Rotation.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include <new>
#include <math.h>
#include "engine/objects/parts/IPfx.h"
#include "engine/input/Input.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Dutchman.h"
#include "game/minigames/bonus/lootscootin/LSDutchman.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "game/rendering/WorldRenderer.h"
#include "game/minigames/bonus/lootscootin/LSManagerScriptCalls.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/world/ObjectWorld.h"
#include "engine/math/FlatDistance.h"

void BindLSManagerLib(gmMachine* a_machine);

// The light animation's earliest time, a thrown ingot's flight (its range, the most of the curve
// it covers, the longest it's lifted) and the flag dropped ingots give their script
#pragma explicit_zero_data on
float g_lsLightTimeMin = 0.0f;
float g_lsThrowBlendMin = 0.0f;
#pragma explicit_zero_data reset
float g_lsThrowBlendMax = 1.0f;
float g_lsThrowShareMax = 1.0f;
float g_lsThrowLiftMax = 0.5f;
bool g_lsIsDroppedIngot = true;

inline Vector3::Vector3() {}

// The object a_handle points to, as a T (NULL if it's gone)
template <class T>
static inline T* GetAs(GameObjectHandle a_handle)
{
    GameObject* object = LookUpHandle(a_handle);
    if (object != 0) {
        return static_cast<T*>(object);
    }
    return 0;
}

static inline float Distance(const RwV3d& a_first, Vector3& a_second)
{
    return sqrtf(Vector3(a_first.x - a_second.x, a_first.y - a_second.y, a_first.z - a_second.z)
                     .LengthSquared());
}

extern int g_activeScreen;
extern Input* g_input;

// 0x8028FAF4
// LSDutchman's, defined here
unsigned int LSDutchman::GetType()
{
    return GOT_LS_DUTCHMAN;
}

// 0x8028FAFC
IThink_LS_Manager::~IThink_LS_Manager()
{
}

// 0x8028FBF0
IThink* CreateIThink_LS_Manager(GameObject* a_object, LSManagerData* a_data)
{
    IThink_LS_Manager* part = new (MemAlloc(sizeof(IThink_LS_Manager), 0)) IThink_LS_Manager();
    part->SetOwner(a_object);
    part->m_params = a_data->m_params;
    BindLSManagerLib(g_scriptMachine);
    return part;
}

// 0x8028FD64
void IThink_LS_Manager::Release()
{
    this->~IThink_LS_Manager();
    MemFree(this);
}

// 0x8028FDA8
void IThink_LS_Manager::Update(float a_dt)
{
    m_time += a_dt;
    UpdateRocking(a_dt);
    UpdateIngots(a_dt);
    UpdateCannonballs(a_dt);
}

// 0x8028FE0C
Vector3 IThink_LS_Manager::GetShipDown()
{
    const RwV3d& up = GetShip()->m_frame->modelling.up;
    return Vector3(-up.x, -up.y, -up.z);
}

// 0x8028FE64
void IThink_LS_Manager::NotePlayerUpdated(GameObject* a_player)
{
    if (m_updatedPlayers.Find(a_player->m_handle) == -1) {
        m_updatedPlayers.Add(a_player->m_handle);
    }
    if (m_updatedPlayers.m_size >= m_playerCount) {
        for (unsigned int i = 0; i < m_updatedPlayers.m_size; i++) {
            GetAs<LSPlayer>(m_updatedPlayers.m_data[i])->GetThink()->DropOldContacts();
        }
        m_updatedPlayers.Resize(0);
    }
}

// 0x8028FFE4
void IThink_LS_Manager::ToppleStack(const GameObject* a_source, const Vector3& a_pivot,
                                    const Array<GameObjectHandle>& a_ingots)
{
    unsigned int count = m_droppedIngots.m_size;
    m_droppedIngots.Resize(count + a_ingots.m_size);
    m_droppedIngots.Resize(count);
    for (unsigned int i = 0; i < a_ingots.m_size; i++) {
        GameObject* ingot = GetObject(a_ingots.m_data[i]);
        DetachIngot(ingot, true);
        // The cast drops const, so a_pivot is read again for the entry below
        float radius = Distance(RwPositionOf(ingot), const_cast<Vector3&>(a_pivot));
        m_droppedIngots.Add(LSDroppedIngot(a_pivot, radius, a_ingots.m_data[i], a_source->m_handle));
    }
}

// 0x80290304
void IThink_LS_Manager::ScatterStack(const GameObject* a_source, const Vector3& a_position,
                                     const Array<GameObjectHandle>& a_ingots)
{
    unsigned int count = m_droppedIngots.m_size;
    m_droppedIngots.Resize(count + a_ingots.m_size);
    m_droppedIngots.Resize(count);
    for (unsigned int i = 0; i < a_ingots.m_size; i++) {
        GameObject* ingot = GetObject(a_ingots.m_data[i]);
        DetachIngot(ingot, true);
        Vector3 position(RwPositionOf(ingot));
        IMovePhysics* mover = static_cast<IMovePhysics*>(ingot->m_move);
        Vector3 target(position.x + RandRange(-0.4f, 0.4f), position.y, position.z + RandRange(-0.4f, 0.4f));
        mover->Throw(RandRange(0.1f, 0.4f), &target);
        m_droppedIngots.Add(LSDroppedIngot(Vector3(0.0f, 0.0f, 0.0f), -1.0f, a_ingots.m_data[i],
                                           a_source->m_handle));
    }
}

// 0x802905FC
void IThink_LS_Manager::ThrowIntoChest(IThink* a_source,
                                       const Array<GameObjectHandle>& a_ingots)
{
    unsigned int first = m_thrownIngots.m_size;
    m_thrownIngots.Resize(first + a_ingots.m_size);
    m_thrownIngots.Resize(first);
    // (the count is read afresh each time round, and that reading is used in the body)
    unsigned int total;
    for (unsigned int i = 0; i < (total = a_ingots.m_size); i++) {
        ThrowIngot(a_source, a_ingots.m_data[i], (float)i / (float)total);
    }
}

// 0x802906EC
void IThink_LS_Manager::ThrowIngot(IThink* a_source, GameObjectHandle a_ingot, float a_order)
{
    GameObject* ingot = GetObject(a_ingot);
    DetachIngot(ingot, false);
    IMovePhysics* mover = static_cast<IMovePhysics*>(ingot->m_move);
    mover->SetAcceleration(&g_origin);
    mover->SetVelocity(0.0f, &g_origin);
    const RwV3d& start = RwPositionOf(ingot);
    LSThrownIngot thrown(a_ingot, a_source->IComponent::m_owner->m_handle);
    thrown.m_speed = Lerp(1.0f, 1.8f, a_order);
    thrown.m_curve.m_square = 1.5f + (-15.8f + 2.0f * start.y);
    thrown.m_curve.m_linear = 15.8f - 3.0f * start.y - 0.75f;
    thrown.m_curve.m_constant = start.y;
    thrown.m_startTime = m_time;
    thrown.m_fallSpeed = 0.0f;
    thrown.m_start = Vector3(start);
    thrown.m_hasEnteredChest = false;
    m_thrownIngots.Add(thrown);
}

// 0x802908F0
// Counts the players and finds their bounds
bool IThink_LS_Manager::Activate()
{
    m_playerCount = 0;
    SBLevel* level = static_cast<SBLevel*>(g_world);
    int i;
    for (i = 0; i < level->m_playerObjects.m_size; i++) {
        if (level->m_playerObjects[i].m_value != 0) {
            m_playerCount++;
        }
    }
    Array<GameObject*> bounds;
    FindNumberedObjects(&bounds, m_params.m_boundsPrefix, 1, 2, true);
    for (i = 0; i < bounds.m_size; i++) {
        AddToBounds(bounds.m_data[i]);
    }
    return true;
}

// 0x802909DC
void IThink_LS_Manager::Deactivate()
{
}

// 0x802909E0
void IThink_LS_Manager::SetUpShip()
{
    if (m_isSetUp) {
        return;
    }
    GameObject* owner = IComponent::m_owner;
    if (owner->m_zoneCount > 0 && owner->m_zones[0]->IsPlayable()) {
        Zone* zone = GetZone(IComponent::m_owner);
        for (unsigned int i = 0; i < zone->m_objects.m_size; i++) {
            GameObjectHandle handle(zone->m_objects[i]);
            GameObject* object = GetObject(handle);
            if (object != 0 && object->GetType() == GOT_CAMERA) {  // a camera
                m_cameras.Add(object->m_handle);
            }
        }
        GetWorldRenderer()->m_materials.SetAnimSpeed(m_params.m_lightMaterial, 0.0f);
        UpdateRocking(0.0f);
        m_isSetUp = true;
    }
}

// 0x80290B34
// The first view's near plane
static Plane GetNearPlane()
{
    return GetViewportSidePlane(g_viewportManager->GetFirstViewport());
}

// 0x80290B7C
// Looked up by name once
GameObject* IThink_LS_Manager::GetChest()
{
    if (m_chest.m_value == 0) {
        GameObject* object = g_world->FindObject(m_params.m_chestName);
        m_chest = object->m_handle;
        return object;
    }
    return GetObject(m_chest);
}

// 0x80290BFC
Vector3 LS_PointAboveOnNearPlane(const Vector3& a_point)
{
    Plane plane = GetNearPlane();
    float up;
    if (!IntersectPlane(plane, a_point, Vector3(0.0f, 1.0f, 0.0f), up)) {
        up = 25.0f;
    } else if (up >= 25.0f) {
        up = 25.0f;
    }
    return Vector3(a_point.x, a_point.y + up, a_point.z);
}

// 0x80290D00
void IThink_LS_Manager::AddToBounds(GameObject* a_object)
{
    const RwV3d& position = RwPositionOf(a_object);
    m_minX = m_minX < position.x ? m_minX : position.x;
    m_maxX = m_maxX > position.x ? m_maxX : position.x;
    m_minZ = m_minZ < position.z ? m_minZ : position.z;
    m_maxZ = m_maxZ > position.z ? m_maxZ : position.z;
}

// 0x80290D78
// Turns the cameras and the stationary objects against the ship's lean, so the ship seems to rock,
// and moves the light to match. a_dt isn't used.
void IThink_LS_Manager::UpdateRocking(float)
{
    RwMatrixTag lean = GetShip()->m_frame->modelling;
    lean.pos.x = g_origin.x;
    lean.pos.y = g_origin.y;
    lean.pos.z = g_origin.z;
    RwMatrixTag counterLean = lean;
    MatrixInvert(&counterLean);
    for (unsigned int i = 0; i < m_cameras.m_size; i++) {
        GetAs<Camera>(m_cameras.m_data[i])->SetExtraTransform(&counterLean, false);
    }
    for (unsigned int j = 0; j < m_stationaryObjects.m_size; j++) {
        GameObject* object = GetObject(m_stationaryObjects.m_data[j].m_object);
        Matrix matrix = m_stationaryObjects.m_data[j].m_matrix.m_matrix;
        MatrixAppend(&matrix, &counterLean);
        LS_SetOptimizedFrameMatrix(object, &matrix);
    }
    Vector3 down(0.0f, -1.0f, 0.0f);
    RotateVector(&lean, &down);
    Plane ground;
    ground.m_normal = Vector3(0.0f, 1.0f, 0.0f);
    ground.m_distance = 0.0f;
    Vector3 mast(0.0f, 8.0f, 0.0f);
    float distance;
    if (IntersectPlane(ground, mast, down, distance)) {
        Vector3 hit = mast + down * distance;
        float half = 0.5f * GetLightAnimLength();
        float sway = -hit.x * m_params.m_lightSway;
        float middle = 0.5f * half;
        GetWorldRenderer()->m_materials.SetAnimTime(m_params.m_lightMaterial,
                                                    Clamp(sway + middle, g_lsLightTimeMin, half));
    }
}

// Whether a_y is under a_level, or less than a_margin over it
static inline bool IsBelow(float a_y, float a_level, float a_margin)
{
    return a_y < a_level + a_margin;
}

// 0x80291148
// Flies the thrown ingots into the chest (they're destroyed below it), then moves the dropped ones
void IThink_LS_Manager::UpdateIngots(float a_dt)
{
    RwFrame* chest = GetChest()->m_frame;
    float gravity = 22.0f * a_dt;
    Vector3 center(chest->modelling.pos);
    unsigned int i;
    for (i = 0; i < m_thrownIngots.m_size;) {
        LSThrownIngot& thrown = m_thrownIngots[i];
        GameObject* ingot = LookUpHandle(thrown.m_ingot);
        float age = m_time - thrown.m_startTime;
        float blend = Clamp(age * m_params.m_throwSpeed, g_lsThrowBlendMin, g_lsThrowBlendMax);
        if (RwPositionOf(ingot).y < 0.0f && blend >= 1.0f) {
            CallScriptFunction(ingot, "OnChestBottomCollide");
            // Destroy it (once)
            World* world = g_world;
            GameObjectHandle handle(ingot);
            if (world->m_destroyQueue.Find(handle) == -1) {
                world->m_destroyQueue.Add(handle);
            }
            m_thrownIngots.RemoveAt(i);
            continue;
        }
        float progress = Lerp(0.0f, thrown.m_speed, blend);
        progress = progress < g_lsThrowShareMax ? progress : g_lsThrowShareMax;
        float peak = -thrown.m_curve.m_linear / (2.0f * thrown.m_curve.m_square);
        float ease;
        if (progress < peak) {
            ease = Lerp(0.0f, 0.5f, (float)pow(progress / peak, 4.0));
        } else {
            ease = 1.0f - Lerp(0.0f, 0.5f, (float)pow((1.0f - progress) / (1.0f - peak), 4.0));
        }
        float height = thrown.m_curve.m_constant +
                       (thrown.m_curve.m_square * (ease * ease) + thrown.m_curve.m_linear * ease);
        height += 3.0f * (g_lsThrowLiftMax < blend ? g_lsThrowLiftMax : blend);
        float distance = FlatDistance(thrown.m_start, center);
        Vector3 direction(center.x - thrown.m_start.x, 0.0f, center.z - thrown.m_start.z);
        Normalize(direction);
        Vector3 offset = direction * distance * ease;
        Vector3 position(thrown.m_start.x + offset.x, thrown.m_start.y + offset.y, thrown.m_start.z + offset.z);
        if (ease >= 0.92f) {
            thrown.m_fallSpeed -= gravity;
            position.y = thrown.m_fallSpeed * a_dt + RwPositionOf(ingot).y;
        } else {
            position.y = center.y + height;
            thrown.m_fallSpeed =
                thrown.m_speed * (1.5f * (2.0f * ease * thrown.m_curve.m_square + thrown.m_curve.m_linear));
        }
        Matrix matrix = ingot->m_frame->modelling;
        matrix.pos.x = position.x;
        matrix.pos.y = position.y;
        matrix.pos.z = position.z;
        g_world->MoveObject(ingot, ingot->m_zones[0], &matrix);
        if (!thrown.m_hasEnteredChest && IsBelow(position.y, center.y, 0.75f)) {
            LS_CallScriptWithObject(ingot, "OnEnterChest", thrown.m_player.Get());
            thrown.m_hasEnteredChest = true;
        }
        i++;
    }
    for (i = 0; i < m_droppedIngots.m_size;) {
        if (!UpdateDroppedIngot(m_droppedIngots.m_data[i], a_dt)) {
            m_droppedIngots.RemoveAt(i);
        } else {
            i++;
        }
    }
}

// 0x80291990
// Each moving cannonball knocks over the players it runs into (once while they touch)
void IThink_LS_Manager::UpdateCannonballs(float a_dt)
{
    SBLevel* level = static_cast<SBLevel*>(g_world);
    for (unsigned int i = 0; i < m_cannonballs.m_size; i++) {
        LSCannonball& ball = m_cannonballs[i];
        GameObject* object = LookUpHandle(ball.m_ball);
        Vector3 lastPosition = ball.m_lastPosition;
        float movedDistance = Distance(RwPositionOf(object), lastPosition);
        if (movedDistance < 1e-6f) {
            continue;
        }
        const RwV3d& position = RwPositionOf(object);
        ball.m_lastPosition.x = position.x;
        ball.m_lastPosition.y = position.y;
        ball.m_lastPosition.z = position.z;
        float radius = object->m_collide->m_object->GetExtent()->x;
        for (int j = 0; j < level->m_playerObjects.m_size; j++) {
            GameObject* player = GetAs<GameObject>(level->m_playerObjects[j]);
            CollisionHit hit;
            if (player->m_collide->m_object->CastSphere(
                    &lastPosition, reinterpret_cast<const Vector3*>(&RwPositionOf(object)), &hit, radius)) {
                unsigned int index = ball.m_contacts.Find(player->m_handle);
                if (index == -1) {
                    ball.m_contacts.Add(LSCannonballContact(player->m_handle, 0.2f));
                    static_cast<LSPlayer*>(player)->GetThink()->KnockOver(
                        reinterpret_cast<const Vector3*>(&RwPositionOf(object)), "OnCannonballCollide");
                } else {
                    ball.m_contacts.m_data[index].m_timeLeft = 0.2f;
                }
            } else {
                unsigned int index = ball.m_contacts.Find(player->m_handle);
                if (index != -1) {
                    LSCannonballContact& contact = ball.m_contacts.m_data[index];
                    contact.m_timeLeft -= a_dt;
                    if (contact.m_timeLeft <= 0.0f) {
                        ball.m_contacts.RemoveAt(index);
                    }
                }
            }
        }
    }
}

// Turns a_matrix from a_up towards a_direction by at most a_angle
static inline void TurnTowards(Matrix* a_matrix, Vector3 a_up, Vector3 a_direction,
                               Vector3 a_axis, float a_angle) {
    TurnTowards(a_matrix, &a_up, &a_direction, &a_axis, a_angle);
}

static inline void Subtract(Vector3& a_out, const RwV3d& a_first, const Vector3& a_second)
{
    SetVector(a_out, a_first.x - a_second.x, a_first.y - a_second.y, a_first.z - a_second.z);
}

// 0x80291E04
// A toppled ingot swings out around the pivot while its physics drops it
bool IThink_LS_Manager::UpdateDroppedIngot(LSDroppedIngot& a_dropped, float a_dt)
{
    GameObject* ingot = GetObject(a_dropped.m_ingot);
    if (a_dropped.m_radius > 1e-6f) {
        const RwMatrixTag& frame = ingot->m_frame->modelling;
        Vector3 way;
        Subtract(way, frame.pos, a_dropped.m_pivot);
        Matrix matrix = frame;
        Vector3 up(matrix.up);
        float lowest = 0.17f * -sqrtf(way.x * way.x + way.z * way.z);
        way.y = MaxFloat(way.y, lowest);
        Normalize(way);
        Vector3 direction = way;
        Vector3 position(matrix.pos);
        matrix.pos.x = g_origin.x;
        matrix.pos.y = g_origin.y;
        matrix.pos.z = g_origin.z;
        TurnTowards(&matrix, up, direction, Vector3(0.0f, 0.0f, 1.0f), 6.2831855f * a_dt);
        if (direction.y < 0.0f) {
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
        } else {
            Vector3 target = a_dropped.m_pivot + direction * a_dropped.m_radius;
            matrix.pos.x = target.x;
            matrix.pos.y = target.y;
            matrix.pos.z = target.z;
        }
        LS_SetOptimizedFrameMatrix(ingot, &matrix);
    }
    CollisionWorld* collisions = g_world->m_collisionWorld;
    Vector3 center(RwPositionOf(ingot));
    ICollide* body = ingot->m_collide;
    center += body->m_offset;
    Vector3 extent = *body->m_object->GetExtent();
    if (center.y < 0.0f || collisions->TouchesBox(&center, &extent, GROUP_LEVEL_ONLY, 0)) {
        LS_CallScriptWithFlagPointer(ingot, "OnFloorCollide", &g_lsIsDroppedIngot, a_dropped.m_player.Get());
        // Destroy it (once)
        World* world = g_world;
        GameObjectHandle handle(ingot);
        if (world->m_destroyQueue.Find(handle) == -1) {
            world->m_destroyQueue.Add(handle);
        }
        return false;
    }
    return true;
}

// 0x80292418
float IThink_LS_Manager::GetLightAnimLength()
{
    if (m_lightAnimLength <= 0.0f) {
        m_lightAnimLength = GetWorldRenderer()->m_materials.GetAnimDuration(m_params.m_lightMaterial);
    }
    return m_lightAnimLength;
}

// 0x8029246C
// Looked up by name once
GameObject* IThink_LS_Manager::GetShip()
{
    if (m_ship.m_value == 0) {
        GameObject* object = g_world->FindObject(m_params.m_shipName);
        if (object != 0) {
            m_ship = object->m_handle;
            return object;
        }
    }
    return GetObject(m_ship);
}

// 0x802924F4
void IThink_LS_Manager::DetachIngot(GameObject* a_object, bool a_isDropped)
{
    a_object->GetOrCreateHierarchy()->RemoveChild();
    World* world = g_world;
    Matrix matrix = *RwFrameGetLTM(a_object->m_frame);
    world->MoveObject(a_object, a_object->m_zones[0], &matrix);
    SetThinkUpdating(a_object->m_move, true);
}

// The think part of the thread's object (NULL if it isn't this minigame's manager)
static inline IThink_LS_Manager* GetScriptManager(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_LS_MANAGER) {
        return 0;
    }
    return static_cast<IThink_LS_Manager*>(object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x802925EC
// LSRegisterStationaryObject(object): it stays where it is on the rocking ship
int gmfLSRegisterStationaryObject(gmThread* a_thread) {
    IThink_LS_Manager* manager = GetScriptManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    if (a_thread->ParamType(0) != GM_GAMEOBJECT) {
        return GM_EXCEPTION;
    }
    GameObject* object = (GameObject*)a_thread->ParamUser_NoCheckTypeOrParam(0);
    if (object != 0) {
        LSStationaryObject& entry = manager->m_stationaryObjects.AddNew();
        entry.m_object = object->m_handle;
        entry.m_matrix = GetRenderMatrix(object);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8029279C
// LSActivateDutchman(player): starts an attack if the Dutchman is hidden; the player isn't used
int gmfLSActivateDutchman(gmThread* a_thread) {
    IThink_LS_Manager* manager = GetScriptManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GameObject* dutchman = GetAs<GameObject>(manager->m_dutchman);
    if (LS_GetDutchmanThink(dutchman)->m_state == LS_DUTCHMAN_HIDDEN) {
        LS_GetDutchmanThink(dutchman)->StartAttack();
    }
    return GM_OK;
}

// 0x80292890
// LSRegisterCannonball(ball)
int gmfLSRegisterCannonball(gmThread* a_thread) {
    IThink_LS_Manager* manager = GetScriptManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    if (a_thread->ParamType(0) != GM_GAMEOBJECT) {
        return GM_EXCEPTION;
    }
    GameObject* ball = (GameObject*)a_thread->ParamUser_NoCheckTypeOrParam(0);
    if (ball != 0) {
        manager->m_cannonballs.Add(
            LSCannonball(ball->m_handle, ball->m_frame->modelling.pos));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_LS_ManagerLib[] = {
    {"LSRegisterStationaryObject", gmfLSRegisterStationaryObject},
    {"LSActivateDutchman", gmfLSActivateDutchman},
    {"LSRegisterCannonball", gmfLSRegisterCannonball},
};

// 0x80292A48
void BindLSManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_LS_ManagerLib, ARRAY_SIZE(s_LS_ManagerLib));
}
