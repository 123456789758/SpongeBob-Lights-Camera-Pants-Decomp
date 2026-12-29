// Goo-ladiators: the arena's manager. It drops the pinballs (tyres that bump the riders) and their
// shadows, has the hooks lift them away again, keeps the list of power-ups (leftover, never made),
// and checks whether two riders' goo streams meet (only with FIX_BUGS does it get that far, see CountStreamStep).
// Also the script functions for these.
// The file name is made up (the original's isn't known). The names are made up, except the script
// functions'.
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.h"
#include "game/minigames/boatingschool/gooladiators/GLPlayer.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Line.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Player.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Launcher.h"
#include "game/minigames/boatingschool/gooladiators/GLStream.h"
#include "game/minigames/boatingschool/gooladiators/GL_ComputerPlayer.h"
#include "game/minigames/boatingschool/gooladiators/GL_Util.h"
#include "game/util/MotionUtil.h"
#include "game/rendering/Viewport.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/physics/SphereTests.h"
#include "game/system/GameObjectType.h"
#include "engine/scripts/ScriptThis.h"
#include "engine/scripts/ScriptValues.h"
#include "engine/math/VectorSet.h"

// RenderWare
extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);

extern gmType GM_VECTOR3;
// The script variable set once a pinball has landed
static const char s_landStateName[] = "m_internalOnceOffLandState";
inline Vector3::Vector3() {}

static inline float GetHeight(GameObject* a_object) {
    return a_object->m_frame->modelling.pos.y;
}

// The manager's think part, NULL if it isn't the manager's object
static inline IThink_GL_Manager* GetThisManager(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    if ((unsigned int)object->GetType() != GOT_GL_MANAGER) {
        return 0;
    }
    return static_cast<IThink_GL_Manager*>(object->m_think);
}

// 0x8014AAD8
IThink_GL_Manager::IThink_GL_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_isLiftingPinballs = false;
    m_isSettling = false;
    m_liftHeight = -3.4028235e38f;
    m_lineName = 0;
    m_streamClashAngle = 0.7853982f;
    m_streamStepCount = 0;
    m_arenaCentre = Vector3(0.0f, 0.0f, 0.0f);
    m_arenaRadius = 5.5f;
    m_landHeight = 0.05f;
    m_isClearingPowerUps = false;
}

// 0x8014AC78
IThink_GL_Manager::~IThink_GL_Manager() {
}

// 0x8014ADA0
IThink_GL_Manager* CreateIThink_GL_Manager(GameObject* a_object, GLManagerData* a_data) {
    IThink_GL_Manager* manager = static_cast<IThink_GL_Manager*>(MemAlloc(sizeof(IThink_GL_Manager), 0));
    ConstructIThink_GL_Manager(manager);
    manager->SetOwner(a_object);
    manager->m_lineName = a_data->m_lineName;
    manager->m_streamClashAngle = 0.017453292f * a_data->m_streamClashAngle;  // degrees to radians
    manager->m_arenaCentre = a_data->m_arenaCentre;
    manager->m_arenaRadius = a_data->m_arenaRadius;
    manager->m_landHeight = a_data->m_landHeight;
    GL_SetArena(a_data);
    BindGLManagerLib(g_scriptMachine);
    return manager;
}

// 0x8014AE5C
// Only the distance across the arena counts, not the height
bool IThink_GL_Manager::IsInArena(const Vector3* a_position) const {
    float dz = m_arenaCentre.z - a_position->z;
    float dx = m_arenaCentre.x - a_position->x;
    return sqrtf(dx * dx + dz * dz) <= m_arenaRadius;
}

// 0x8014AF74
void IThink_GL_Manager::Release() {
    this->~IThink_GL_Manager();
    MemFree(this);
}

// 0x8014AFB8
GameObject* IThink_GL_Manager::GetRider(int a_index) const {
    GameObjectHandle* handle = m_riders.m_data + a_index;
    return GL_GetObject(*handle);
}

// 0x8014B014
// The stream of the goo the rider is firing, NULL if it isn't
IThink_GL_Stream* IThink_GL_Manager::GetRiderStream(int a_index) const {
    GameObject* rider = GetRider(a_index);
    if (rider != 0) {
        IThink_GL_Launcher* launcher = GL_GetRiderPart(rider)->GetLauncher();
        if (launcher != 0 && launcher->IsFiring()) {
            GameObject* stream = GL_GetObject(launcher->m_firedStream);
            if (stream != 0) {
                return GL_GetStreamPart(stream);
            }
        }
    }
    return 0;
}

// 0x8014B108
void IThink_GL_Manager::Update(float a_dt) {
#if !FIX_BUGS
    m_streamStepCount = 0;
#endif
    for (GL_PowerUpNode* node = m_powerUps.m_first; node != 0;) {
        if (GetObject(node->m_object) == 0) {
            m_powerUps.Erase(node);
        } else {
            StepNode(node);
        }
    }
    if (m_isClearingPowerUps) {
        if (m_powerUps.GetCount() == 0) {
            m_powerUpsClearedSignal.Send("Complete");
            m_isClearingPowerUps = false;
        }
    }
    // -FLT_MAX: no lift height to wait for
    if (m_liftHeight > -3.4028235e38f) {
        bool isLifted = true;
        for (unsigned int i = 0; i < m_pinballs.m_size; i++) {
            GameObject* pinball = GetObject(m_pinballs.m_data[i]);
            if (pinball != 0 && GetHeight(pinball) < m_liftHeight) {
                isLifted = false;
                break;
            }
        }
        if (isLifted) {
            m_liftHeight = -3.4028235e38f;
            m_pinballsLiftedSignal.Send("Clear");
        }
    }
    if (m_isLiftingPinballs) {
        unsigned int i = 0;
        while (i < m_pinballs.m_size) {
            GameObject* pinball = GetObject(m_pinballs.m_data[i]);
            if (pinball == 0 || GetHeight(pinball) > 15.0f) {  // out of sight
                m_pinballs.RemoveAt(i);
                DestroyByHandle(m_shadows.m_data[i]);
                m_shadows.RemoveAt(i);
            } else {
                i++;
            }
        }
        if (m_pinballs.m_size == 0) {
            m_isLiftingPinballs = false;
        }
    }
    UpdateSettling(a_dt);
    unsigned int i = 0;
    while (i < m_pinballShadows.m_size) {
        if (!UpdateShadow(m_pinballShadows.m_data[i].m_pinball, m_pinballShadows.m_data[i].m_shadow)) {
            DestroyByHandle(m_pinballShadows.m_data[i].m_shadow);
            m_pinballShadows.RemoveAt(i);
        } else {
            i++;
        }
    }
}

// 0x8014B4F0
void IThink_GL_Manager::CountStreamStep() {
    //! @bug: each rider steps its stream once a frame and Update() resets the count, so it never gets
    //! to twice the riders: goo streams pass through each other and OnStreamStreamCollide never runs.
#if FIX_BUGS
    // Once every rider's stream has stepped, wherever the manager comes in the update order
    if (++m_streamStepCount == (int)m_riders.m_size) {
        m_streamStepCount = 0;
        CollideStreams();
    }
#else
    if (++m_streamStepCount == (int)(m_riders.m_size * 2)) {
        CollideStreams();
    }
#endif
}

// 0x8014B52C
void IThink_GL_Manager::CollideStreams() {
    for (int i = 0; i < m_riders.m_size; i++) {
        IThink_GL_Stream* streamA = GetRiderStream(i);
        if (streamA == 0 || !streamA->IsOut()) {
            continue;
        }
        for (int j = i + 1; j < m_riders.m_size; j++) {
#if FIX_BUGS
            // An earlier pair may have pulled it back
            if (!streamA->IsOut()) {
                break;
            }
#endif
            IThink_GL_Stream* streamB = GetRiderStream(j);
            if (streamB == 0 || !streamB->IsOut()) {
                continue;
            }
            Vector3Inline startA;
            Vector3Inline moveA;
            Vector3Inline startB;
            Vector3Inline moveB;
            streamA->GetSegment(&startA, &moveA);
            streamB->GetSegment(&startB, &moveB);
            float fractionA;
            float fractionB;
            if (GL_SweepSpheres(&startA, &moveA, &startB, &moveB, &fractionA, &fractionB, streamA->m_radius,
                                streamB->m_radius) != 0) {
                continue;
            }
            // The angle between the two directions
            float dot = Dot(moveA, moveB);
            float lengthA = sqrtf(Dot(moveA, moveA));
            float lengthB = sqrtf(moveB.LengthSquared());
            float cosine = Clamp((dot / lengthA) / lengthB, -1.0f, 1.0f);
            float angle = acos(cosine);
            bool isTipA = streamA->IsNearTip(&moveA, fractionA);
            bool isTipB = streamB->IsNearTip(&moveB, fractionB);
            // The tips meet close enough to head on
            if (3.1415927f - angle <= m_streamClashAngle && isTipA && isTipB) {
                Vector3Inline contact = startA + moveA * fractionA;
                GameObject* riderA = GetRider(i);
                GameObject* riderB = GetRider(j);
                GL_GetRiderPart(riderA)->CollideStreams(streamA, GL_GetRiderPart(riderB), streamB, contact,
                                                        fractionA, fractionB);
            }
            if (isTipA) {
                streamA->Retract(fractionA);
            }
            if (isTipB) {
                streamB->Retract(fractionB);
            }
        }
    }
}

// 0x8014BB70
bool IThink_GL_Manager::Activate() {
    return true;
}

// 0x8014BB78
void IThink_GL_Manager::Deactivate() {
}

// Updates a_nearest and a_best with a power-up of a_list closer to a_position than a_best (squared)
static inline void FindNearestIn(const GL_PowerUpList& a_list, const Vector3& a_position,
                                 GameObject*& a_nearest, float& a_best) {
    for (GL_PowerUpNode* node = a_list.m_first; node != 0; StepNode(node)) {
        GameObject* object = GetObject(node->m_object);
        float distanceSq = (a_position - PositionOf(object)).LengthSquared();
        if (distanceSq < a_best) {
            a_nearest = object;
            a_best = distanceSq;
        }
    }
}

// 0x8014BB7C
GameObject* IThink_GL_Manager::FindNearestPowerUp(const Vector3* a_position) const {
    GameObject* nearest = 0;
    float best = 3.4028235e38f;
    FindNearestIn(m_powerUps, *a_position, nearest, best);
    return nearest;
}

// 0x8014BC34
// The nearest (or farthest) rider that can be targeted and that no computer player has claimed
GameObject* IThink_GL_Manager::FindRider(const Vector3* a_position, GameObjectHandle a_exclude,
                                         bool a_isFarthest) const {
    float best = a_isFarthest ? 0.0f : 3.4028235e38f;
    GameObject* found = 0;
    for (int i = 0; i < m_riders.m_size; i++) {
        GameObjectHandle* handle = m_riders.m_data + i;
        if (handle->m_value != a_exclude.m_value) {
            if (!GL_IsTargetClaimed(this, m_riders.m_data[i], 0)) {
                GameObject* rider = GetRider(i);
                if (GL_IsTargetable(rider)) {
                    float distanceSq = (*a_position - PositionOf(rider)).LengthSquared();
                    if (a_isFarthest ? distanceSq >= best : distanceSq <= best) {
                        found = rider;
                        best = distanceSq;
                    }
                }
            }
        }
    }
    return found;
}

// 0x8014BDCC
// The collision objects of the riders that can be hit, without a_exclude's
void IThink_GL_Manager::CollectRiderColliders(Array<CollisionObject*>* a_colliders,
                                              GameObjectHandle a_exclude) const {
    a_colliders->Resize(4);
    a_colliders->Resize(0);
    for (unsigned int i = 0; i < m_riders.m_size; i++) {
        GameObjectHandle* handle = m_riders.m_data + i;
        if (handle->m_value != a_exclude.m_value) {
            GameObject* rider = GL_GetObject(m_riders.m_data[i]);
            if (GL_GetRiderPart(rider)->CanBeHit()) {
                CollisionObject* collision = rider->m_collide->m_object;
                a_colliders->Add(collision);
            }
        }
    }
}

// 0x8014BF10
void IThink_GL_Manager::AddRider(GameObject* a_rider) {
    if (a_rider != 0) {
        m_riders.Add(a_rider->m_handle);
        if (GL_GetRiderPart(a_rider) != 0) {
            GL_GetRiderPart(a_rider)->FindFloorHeight(&m_arenaCentre);
        }
    }
}

// 0x8014BFA4
// Makes a hook (from the m_lineName object) that picks a_object up: a rider or a pinball
bool IThink_GL_Manager::RequestLinePickup(GameObjectHandle a_object) {
    if (m_lineName == 0) {
        return false;
    }
    GameObject* object = IComponent::m_owner->m_world->CreateObject(
        m_lineName, 0, IComponent::m_owner->m_zones[0]->m_data->m_name, true);
    if (object == 0) {
        return false;
    }
    IThink_GL_Line* line = static_cast<IThink_GL_Line*>(object->m_think);
    line->SetTarget(&a_object);
    line->m_minLeaveHeight = 15.0f + GetHeight(object);
    return true;
}

// 0x8014C058
bool IThink_GL_Manager::CreatePowerUp(const Vector3* a_position, int a_type) {
    ICollide* collision;
    GameObject* powerUp = 0;
    GameObject* owner = IComponent::m_owner;
    const char* layer = owner->m_zones[0]->m_data->m_name;
    switch (a_type) {
    case GL_POWERUP_FORCE:
        powerUp = owner->m_world->CreateObject("PowerUpForce", 0, layer, true);
        break;
    case GL_POWERUP_LENGTH:
        powerUp = owner->m_world->CreateObject("PowerUpLength", 0, layer, true);
        break;
    }
    if (powerUp != 0) {
        IMove* mover = powerUp->m_move;
        collision = powerUp->m_collide;
        Vector3 onViewPlane = GL_GetPointOnViewPlane(*a_position);  // not used
        if (collision != 0 && mover != 0 && mover->GetType() == 1) {
            Matrix matrix = powerUp->GetMatrix();
            matrix.pos.x = a_position->x;
            matrix.pos.y = a_position->y;
            matrix.pos.z = a_position->z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(powerUp->m_frame, &matrix, 0);
            collision->Enable(false);
            collision->m_object->MoveTo(a_position);
            collision->Enable(true);
            m_powerUps.Add(powerUp->m_handle);
            return true;
        }
    }
    return false;
}

// 0x8014C2D4
// Sweeps two spheres along their moves and gets how far along each they touch (0 to 1). Returns 0
// if that is within both moves, 1 if it isn't, 2 if they never touch.
int GL_SweepSpheres(const Vector3Inline* a_start0, const Vector3Inline* a_move0, const Vector3Inline* a_start1,
                    const Vector3Inline* a_move1, float* a_fraction0, float* a_fraction1, float a_radius0,
                    float a_radius1) {
    Vector3Inline end0 = *a_start0 + *a_move0;
    Vector3Inline end1 = *a_start1 + *a_move1;
    float fraction;
    Vector3Inline hit;
    if (SweepSphereSegment(a_radius0, a_start0, &end0, a_start1, &end1, &fraction, &hit)) {
        *a_fraction0 = fraction;
        Vector3Inline direction = *a_move1;
        float length = sqrtf(direction.LengthSquared());
        if (length == 0.0f) {
            direction.x = direction.y = direction.z = 0.0f;
        } else {
            float scale = 1.0f / length;
            direction.x *= scale;
            direction.y *= scale;
            direction.z *= scale;
        }
        hit -= direction * a_radius1;
        Vector3Inline move = end1 - *a_start1;
        Vector3Inline toHit = hit - *a_start1;
        *a_fraction1 = Dot(move, toHit) / move.LengthSquared();
        if (*a_fraction0 >= 0.0 && *a_fraction0 <= 1.0 && *a_fraction1 >= 0.0 && *a_fraction1 <= 1.0) {
            return 0;
        }
        return 1;
    }
    return 2;
}

// 0x8014C5AC
// Sends each one the script's OnClearPowerup
void IThink_GL_Manager::ClearAllPowerUps() {
    m_isClearingPowerUps = true;
    for (GL_PowerUpNode* node = m_powerUps.m_first; node != 0; StepNode(node)) {
        GameObject* object = GetObject(node->m_object);
        if (object != 0) {
            CallScriptFunction(object, "OnClearPowerup");
        }
    }
}

// 0x8014C650
void IThink_GL_Manager::DestroyByHandle(GameObjectHandle a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        object->Destroy();
    }
}

// 0x8014C6B4
// The lower the pinball, the bigger and darker its shadow. False once either is gone.
bool IThink_GL_Manager::UpdateShadow(GameObjectHandle a_pinball, GameObjectHandle a_shadow) {
    GameObject* pinball = LookUpHandle(a_pinball);
    GameObject* shadow = LookUpHandle(a_shadow);
    if (pinball == 0 || shadow == 0) {
        return false;
    }
    float drop = pinball->m_frame->modelling.pos.y - shadow->m_frame->modelling.pos.y;
    float scale = RemapClamped(drop, 0.0f, 15.0f, 1.0f, 0.3f);
    Matrix matrix = shadow->m_frame->modelling;
    Vector3 position(matrix.pos.x, matrix.pos.y, matrix.pos.z);
    TransformRemoveScale((Transform*)&matrix, 0);
    // Scales the whole matrix, a column at a time
    matrix.up.x *= scale;
    matrix.right.x *= scale;
    matrix.at.x *= scale;
    matrix.pos.x *= scale;
    matrix.right.y *= scale;
    matrix.up.y *= scale;
    matrix.at.y *= scale;
    matrix.pos.y *= scale;
    matrix.right.z *= scale;
    matrix.up.z *= scale;
    matrix.at.z *= scale;
    matrix.pos.z *= scale;
    matrix.pos.x = position.x;
    matrix.pos.y = position.y;
    matrix.pos.z = position.z;
    RwMatrixOptimize(&matrix, 0);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(shadow->m_frame, &matrix, 0);
    float fade = 1.0f - Clamp(drop / 15.0f, 0.0f, 1.0f);
    unsigned char rgba[4] = {255, 255, 255, 0};
    rgba[3] = (unsigned char)(255.0f * fade);
    shadow->m_render->SetTint(true, rgba);
    return true;
}

// 0x8014C9B0
// While the pinballs drop: sends each one OnLand once, and signals when none moves any more
void IThink_GL_Manager::UpdateSettling(float a_dt) {
    if (m_isSettling) {
        bool isMoving = false;
        for (unsigned int i = 0; i < m_pinballs.m_size; i++) {
            GameObject* pinball = GetObject(m_pinballs.m_data[i]);
            if (pinball != 0) {
                RwFrame* frame = pinball->m_frame;
                IMovePos next = pinball->m_move->GetPosition();
                float dx, dy, dz;
                dz = next.z - frame->modelling.pos.z;
                dy = next.y - frame->modelling.pos.y;
                dx = next.x - frame->modelling.pos.x;
                if (GetHeight(pinball) < m_landHeight + g_glFloorHeight &&
                    GetScriptInt(pinball, s_landStateName, 0) == 0) {
                    pinball->m_script->SetInt(s_landStateName, 1);
                    CallScriptFunction(pinball, "OnLand");
                }
                float distance = sqrtf(dx * dx + dy * dy + dz * dz);
                if (distance > 0.000001f || GetHeight(pinball) > m_landHeight + g_glFloorHeight) {
                    isMoving = true;
                }
            }
        }
        if (!isMoving) {
            m_isSettling = false;
            m_pinballsSettledSignal.Send("Done");
        }
    }
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "OnCollect";
}

// 0x8014CC50
static Plane GL_GetViewPlane() {
    return GetViewportSidePlane(g_viewportManager->GetFirstViewport());
}

// 0x8014CC98
// Straight above a_position, on the plane of the view or at most 25 up
Vector3 GL_GetPointOnViewPlane(const Vector3& a_position) {
    Plane plane = GL_GetViewPlane();
    float height;
    if (!IntersectPlane(plane, a_position, Vector3(0.0f, 1.0f, 0.0f), height)) {
        height = 25.0f;
    } else if (height >= 25.0f) {
        height = 25.0f;
    }
    return Vector3(a_position.x, a_position.y + height, a_position.z);
}

// Named after their script functions (real); the gmf prefix is made up
// 0x8014CD9C
// GL_ClearAllPowerUps(): returns the signal for when they're gone. A leftover, no script calls it
int gmfGL_ClearAllPowerUps(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_GL_Manager* manager = GetThisManager(a_thread);
    if (manager != 0) {
        manager->ClearAllPowerUps();
        a_thread->PushUser(manager->m_powerUpsClearedSignal.GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014CE98
int gmfGL_GetPinballCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_GL_Manager* manager = GetThisManager(a_thread);
    if (manager != 0) {
        a_thread->PushInt(manager->m_pinballs.m_size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014CF78
// GL_RegisterPowerUp(object): a leftover, no script calls it
int gmfGL_RegisterPowerUp(gmThread* a_thread) {
    IThink_GL_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    if (object != 0) {
        manager->m_powerUps.Add(object->m_handle);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014D0CC
// GL_CreatePowerUp(position, type): a leftover, no script calls it
int gmfGL_CreatePowerUp(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, position, 0);
    GM_CHECK_INT_PARAM(type, 1);
    IThink_GL_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    if (!manager->CreatePowerUp(position, type)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// Takes off a_parent its children that have a group (a pinball's shadow) and returns the last
// one's handle, an empty one if there are none
#if AVOID_UB
static inline GameObjectHandle TakeGroupedChild(GameObject* a_parent)
#else
static inline const GameObjectHandle& TakeGroupedChild(GameObject* a_parent)
#endif
{
    GameObjectHandle taken;
    for (IHierarchy* child = a_parent->GetOrCreateHierarchy()->GetFirstChild(); child != 0;
         child = child->GetNextSibling()) {
        if (child->GetOwner()->m_group != 0) {
            child->RemoveChild();
            taken = child->GetOwner()->m_handle;
        }
    }
    // A reference to a local (undefined behaviour). Harmless as inlined here: nothing reuses the slot
    // while the caller reads it. Returning by value or an out parameter compiles differently.
    return taken;
}

// 0x8014D1D4
// GL_RegisterPinball(object): splits off its shadow and drops it onto the arena from above
int gmfGL_RegisterPinball(gmThread* a_thread) {
    IThink_GL_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    if (object != 0) {
        GameObjectHandle pinball = object->m_handle;
        manager->m_pinballs.Add(pinball);
        GameObject* parent = GetObject(pinball);
        const GameObjectHandle& shadow = TakeGroupedChild(parent);
        manager->m_shadows.Add(shadow);
        GL_PinballShadow pair;
        pair.m_pinball = pinball;
        pair.m_shadow = shadow;
        manager->m_pinballShadows.Add(pair);
        Vector3 start;
        AssignVector(start, GL_GetPointOnViewPlane(reinterpret_cast<const Vector3&>(object->m_frame->modelling.pos)));
        start.y += 5.0f;
        static const float minHeight = 15.0f;
        start.y = Greater(minHeight, start.y);
        Matrix matrix = object->GetMatrix();
        matrix.pos.x = start.x;
        matrix.pos.y = start.y;
        matrix.pos.z = start.z;
        g_world->MoveObject(object, object->m_zones[0], &matrix);
        object->m_script->SetInt(s_landStateName, 0);
        manager->UpdateShadow(object->m_handle, shadow);
        manager->m_isSettling = true;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014D60C
// GL_WaitForPinballsToSettle(): returns the signal for when they have
int gmfGL_WaitForPinballsToSettle(gmThread* a_thread) {
    IThink_GL_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    manager->m_isSettling = true;
    a_thread->PushUser(manager->m_pinballsSettledSignal.GetUserObject());
    return GM_OK;
}

// 0x8014D708
// GL_DestroyRegisteredPinballs(height): has hooks lift them away; returns the signal for when they're
// all above the height
int gmfGL_DestroyRegisteredPinballs(gmThread* a_thread) {
    IThink_GL_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(height, 0);
    manager->m_isLiftingPinballs = true;
    manager->m_liftHeight = height;
    for (unsigned int i = 0; i < manager->m_pinballs.m_size; i++) {
        GameObject* pinball = GetObject(manager->m_pinballs.m_data[i]);
        if (pinball != 0) {
            manager->RequestLinePickup(pinball->m_handle);
        }
    }
    a_thread->PushUser(manager->m_pinballsLiftedSignal.GetUserObject());
    return GM_OK;
}

gmFunctionEntry s_GL_ManagerLib[] = {
    {"GL_CreatePowerUp", gmfGL_CreatePowerUp},
    {"GL_RegisterPowerUp", gmfGL_RegisterPowerUp},
    {"GL_RegisterPinball", gmfGL_RegisterPinball},
    {"GL_WaitForPinballsToSettle", gmfGL_WaitForPinballsToSettle},
    {"GL_DestroyRegisteredPinballs", gmfGL_DestroyRegisteredPinballs},
    {"GL_ClearAllPowerUps", gmfGL_ClearAllPowerUps},
    {"GL_GetPinballCount", gmfGL_GetPinballCount},
};

// 0x8014D930
void BindGLManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_GL_ManagerLib, ARRAY_SIZE(s_GL_ManagerLib));
}
