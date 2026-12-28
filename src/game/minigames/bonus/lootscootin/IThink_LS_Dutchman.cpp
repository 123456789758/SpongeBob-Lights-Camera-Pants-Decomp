// Loot Scootin': The think part of the Flying Dutchman's arm: it patrols over the deck and prods
// it, knocking players down. It also chases a player, lifts them and lets go, which nothing starts.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.
#include "engine/macros.h"
#include "game/system/SBLevel.h"
#include "game/objects/IMoveFly.h"
#include "game/movies/OpeningMoviesScreen.h"
#include "game/minigames/bonus/lootscootin/LSHelpers.h"
#include "game/minigames/bonus/lootscootin/LSManager.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Dutchman.h"
#include "game/minigames/bonus/lootscootin/LSDutchman.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Manager.h"
#include "game/minigames/bonus/lootscootin/LSPlayer.h"
#include "game/minigames/bonus/lootscootin/IThink_LSPlayer.h"
#include "game/system/SBZone.h"
#include "game/system/SBGame.h"
#include "game/util/Rotation.h"
#include "game/util/MotionUtil.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.h"
#include "game/rendering/Viewport.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/Spline.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/world/World.h"
#include "engine/camera/Camera.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "engine/math/MatrixUtil.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "engine/math/VectorSet.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/FlatDistance.h"

// (declared as IThinkPlayer.cpp declares it)
extern "C" int stricmp(const char* a_first, const char* a_second);

inline Vector3::Vector3() {}

// The object a_handle points to, as a T (NULL if it's gone)
template <class T>
static inline T* GetAs(const GameObjectHandle& a_handle)
{
    GameObjectHandle handle(a_handle);
    GameObject* object = GetObject(handle);
    if (object != 0) {
        return static_cast<T*>(object);
    }
    return 0;
}

// Greater, compared the other way round: this code needs it so
static inline float MaxOf(float a_first, float a_second)
{
    return a_second > a_first ? a_second : a_first;
}

static inline float FlatDistanceTo(const Vector3& a_point, const GameObject* a_object)
{
    const Vector3& position = PositionOf(a_object);
    float dx = a_point.x - position.x;
    float dz = a_point.z - position.z;
    return sqrtf(dx * dx + dz * dz);
}

static inline LSPlayer* GetPlayerAt(const GameObjectHandle& a_handle) {
    return GetAs<LSPlayer>(a_handle);
}

static inline bool IsPlayer(const GameObjectHandle& a_handle) { return GetPlayerAt(a_handle) != 0; }

// NULL if the player is gone
static inline IThink_LSPlayer* GetPlayerThinkAt(const GameObjectHandle& a_handle)
{
    LSPlayer* player = GetAs<LSPlayer>(a_handle);
    return player != 0 ? player->GetThink() : 0;
}

static inline IMoveBiPed* GetPlayerMover(const GameObjectHandle& a_handle) {
    LSPlayer* player = GetAs<LSPlayer>(a_handle);
    return player != 0 ? static_cast<IMoveBiPed*>(player->m_move) : 0;
}

// 0x8028BA9C
IThink_LS_Dutchman::IThink_LS_Dutchman() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0)
{
    m_animController.SetBlendTimes(0.25f, 0.25f);
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = SetUpAnimations;
    m_animController.m_eventCallback = OnAnimationEvent;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
    m_prodPoint.x = 0.0f;
    m_prodPoint.y = 0.0f;
    m_prodPoint.z = 0.0f;
    m_prodsLeft = 0;
    m_pathDistance = 0.0f;
    m_heading.x = 0.0f;
    m_heading.y = 0.0f;
    m_heading.z = 0.0f;
    m_frameMove.x = 0.0f;
    m_frameMove.y = 0.0f;
    m_frameMove.z = 0.0f;
    m_velocity.x = 0.0f;
    m_velocity.y = 0.0f;
    m_velocity.z = 0.0f;
    m_closingSpeed = 0.0f;
    m_closestGap = 3.4028235e38f;
    m_turnLeft = 6.2831855f;
    m_stateTime = 0.0f;
    m_onScreenTime = 0.0f;
    m_offScreenTime = 0.0f;
    m_turnDelay = 0.0f;
    m_isRising = false;
    m_isAnimStarted = false;
    m_waitTime = 0.0f;
    m_gripObject.m_value = 0;
    m_target.m_value = 0;
    m_speedScale = 1.0f;
    m_state = LS_DUTCHMAN_HIDDEN;
    m_grabAnim = ANIM_IDLE;
    m_gripOffset.x = 0.0f;
    m_gripOffset.y = 0.0f;
    m_gripOffset.z = 0.0f;
    m_isGrabPending = false;
    m_isStopped = false;
}

// 0x8028BC48
IThink_LS_Dutchman::~IThink_LS_Dutchman()
{
    if (m_target.m_value != 0) {
        LetGo();
    }
}

// 0x8028BD00
IThink* CreateIThink_LS_Dutchman(GameObject* a_object, LSDutchmanData* a_data)
{
    IThink_LS_Dutchman* part = (IThink_LS_Dutchman*)MemAlloc(sizeof(IThink_LS_Dutchman), 0);
    new (part) IThink_LS_Dutchman();
    part->SetOwner(a_object);
    part->m_params = a_data->m_params;
    BindLSDutchmanLib(g_scriptMachine);
    return part;
}

// 0x8028BDD8
void IThink_LS_Dutchman::Release()
{
    this->~IThink_LS_Dutchman();
    MemFree(this);
}

// 0x8028BE1C
// Does what its state says, keeps a lifted player in the hand and times how long it's on screen
void IThink_LS_Dutchman::Update(float a_dt)
{
    m_frameMove = Vector3(0.0f, 0.0f, 0.0f);
    if (m_isStopped) {
        return;
    }
    if ((m_state == LS_DUTCHMAN_CHASING || m_state == LS_DUTCHMAN_LIFTING) && GetTargetObject() == 0) {
        AbandonTarget();
    }
    switch (m_state) {
    case LS_DUTCHMAN_APPEARING:
        UpdateAppearing(a_dt);
        break;
    case LS_DUTCHMAN_CHASING:
        UpdateChasing(a_dt);
        break;
    case LS_DUTCHMAN_LIFTING:
        UpdateLifting(a_dt);
        break;
    case LS_DUTCHMAN_PATROLLING:
        UpdatePatrolling(a_dt);
        break;
    case LS_DUTCHMAN_MOVING_TO_PROD:
        UpdateMovingToProd(a_dt);
        break;
    case LS_DUTCHMAN_PRODDING:
        UpdateProdding(a_dt);
        break;
    case LS_DUTCHMAN_LEAVING:
        UpdateLeaving(a_dt);
        break;
    }
    bool isMovingTarget = false;
    IThink_LSPlayer* player = GetTargetPlayer();
    if (player != 0 && player->IsHeldBy(GameObject(GetDutchman()->m_handle, 0))) {
        if (m_state != LS_DUTCHMAN_CHASING) {
            isMovingTarget = true;
        }
    } else if (m_state == LS_DUTCHMAN_LIFTING) {
        isMovingTarget = true;
    }
    if (isMovingTarget) {
        Vector3 pos(PositionOf(GetDutchman()));
        Vector3 grip = GetHandsOffset();
        Vector3 hang = m_gripOffset;
        RotateVector(&GetDutchman()->m_frame->modelling, &hang);
        Vector3 delta = pos - grip - hang;
        MoveTarget(&delta);
    }
    m_velocity = m_frameMove * (1.0f / a_dt);
    m_stateTime += a_dt;
    if (IsOnScreen()) {
        if (m_offScreenTime > 0.0f) {
            PickTurnDelay();
        }
        m_onScreenTime += a_dt;
        m_offScreenTime = 0.0f;
    } else {
        if (m_onScreenTime > 0.0f) {
            PickTurnDelay();
        }
        m_offScreenTime += a_dt;
        m_onScreenTime = 0.0f;
    }
    UpdateAnimations(a_dt);
}

// 0x8028C168
// Finds the grip object, the manager and the prod points
bool IThink_LS_Dutchman::Activate()
{
    IAnimate* model = GetDutchman()->m_animate;
    if (model != 0) {
        model->m_controller = &m_animController;
    }
    for (IHierarchy* child = GetDutchman()->m_hierarchy->GetFirstChild(); child != 0; child = child->GetNextSibling()) {
        if (child->GetOwner()->m_render == 0) {
            m_gripObject = child->GetOwner()->m_handle;
        }
    }
    if (GetDutchman()->m_render != 0) {
        GetDutchman()->SetRenderEnabled(false);
    }
    GetDutchman()->m_move->AddScriptFlags(MOVE_OPT_NO_FACING);
    m_startPosition = PositionOf(GetDutchman());
    SetState(LS_DUTCHMAN_HIDDEN, true);
    LSManager* manager = static_cast<LSManager*>(GetManagerObject());
    GameObjectHandle owner = GetDutchman()->m_handle;
    manager->GetThink()->m_dutchman = owner;
    PickTurnDelay();
    Array<GameObject*> points;
    FindNumberedObjects(&points, m_params.m_prodPointPrefix, 1, 2, true);
    m_prodPoints.Resize(points.m_size);
    m_prodPoints.Resize(0);
    for (unsigned int i = 0; i < points.m_size; i++) {
        m_prodPoints.Add(points.m_data[i]->m_handle);
    }
    return true;
}

// 0x8028C388
void IThink_LS_Dutchman::Deactivate()
{
}

// 0x8028C38C
GameObject* IThink_LS_Dutchman::GetTargetObject()
{
    return GetObject(m_target);
}

// 0x8028C3C4
void IThink_LS_Dutchman::PickTurnDelay()
{
    m_turnDelay = RandRange(0.3f, 0.7f);
}

// 0x8028C424
IThink_LSPlayer* IThink_LS_Dutchman::GetTargetPlayer()
{
    LSPlayer* player = GetAs<LSPlayer>(m_target);
    if (player == 0) {
        return 0;
    }
    return player->GetThink();
}

// 0x8028C49C
void IThink_LS_Dutchman::StartAttack()
{
    m_prodsLeft = 3;
    if (!GetDutchman()->m_render->m_enabled) {
        SetState(LS_DUTCHMAN_APPEARING, false);
    } else {
        SetState(LS_DUTCHMAN_PATROLLING, false);
    }
}

// Which side of the plane the point is on (1 in front, 2 behind, 0 on it)
static inline int SideOfPlane(const Plane& a_plane, const Vector3& a_point)
{
    float distance = a_plane.m_normal.x * a_point.x + a_plane.m_normal.y * a_point.y +
                     a_plane.m_normal.z * a_point.z - a_plane.m_distance;
    if (distance > 1e-6f) {
        return 1;
    }
    if (distance < -1e-6f) {
        return 2;
    }
    return 0;
}

// 0x8028C4F8
// Whether it was drawn and a point above it isn't behind the near plane
bool IThink_LS_Dutchman::IsOnScreen()
{
    const Vector3& position = PositionOf(GetDutchman());
    Vector3 offset(0.0f, 3.2f, 0.0f);
    Vector3 point(position.x + offset.x, position.y + offset.y, position.z + offset.z);
    Plane plane = GetViewportSidePlane(g_viewportManager->GetFirstViewport());
    bool isVisible = GetDutchman()->m_render->m_drawnFrame == GetDutchman()->m_world->m_drawFrame;
    if (isVisible) {
        isVisible = SideOfPlane(plane, point) != 2;
    }
    return isVisible;
}

// 0x8028C630
void IThink_LS_Dutchman::SetUpAnimations(void* a_data)
{
    IThink_LS_Dutchman* dutchman = static_cast<IThink_LS_Dutchman*>(a_data);
    dutchman->m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    dutchman->m_anims[ANIM_IDLE].m_name = "Idle";
    dutchman->m_anims[ANIM_GRAB_SPONGEBOB].m_flags = ANIM_BLEND_OUT_AFTER;
    dutchman->m_anims[ANIM_GRAB_SPONGEBOB].m_blendOutTime = 0.25f;
    dutchman->m_anims[ANIM_GRAB_SPONGEBOB].m_name = "GrabSpongeBob";
    dutchman->m_anims[ANIM_GRAB_SANDY].m_flags = ANIM_BLEND_OUT_AFTER;
    dutchman->m_anims[ANIM_GRAB_SANDY].m_blendOutTime = 0.25f;
    dutchman->m_anims[ANIM_GRAB_SANDY].m_name = "GrabSandy";
    dutchman->m_anims[ANIM_GRAB_SQUIDWARD].m_flags = ANIM_BLEND_OUT_AFTER;
    dutchman->m_anims[ANIM_GRAB_SQUIDWARD].m_blendOutTime = 0.25f;
    dutchman->m_anims[ANIM_GRAB_SQUIDWARD].m_name = "GrabSquidward";
    dutchman->m_anims[ANIM_GRAB_PLANKTON].m_flags = ANIM_BLEND_OUT_AFTER;
    dutchman->m_anims[ANIM_GRAB_PLANKTON].m_blendOutTime = 0.25f;
    dutchman->m_anims[ANIM_GRAB_PLANKTON].m_name = "GrabPlankton";
    dutchman->m_anims[ANIM_GRAB_PATRICK].m_flags = ANIM_BLEND_OUT_AFTER;
    dutchman->m_anims[ANIM_GRAB_PATRICK].m_blendOutTime = 0.25f;
    dutchman->m_anims[ANIM_GRAB_PATRICK].m_name = "GrabPatrick";
    dutchman->m_anims[ANIM_GRAB_KRABS].m_flags = ANIM_BLEND_OUT_AFTER;
    dutchman->m_anims[ANIM_GRAB_KRABS].m_blendOutTime = 0.25f;
    dutchman->m_anims[ANIM_GRAB_KRABS].m_name = "GrabKrabs";
    dutchman->m_anims[ANIM_PROD_DECK].m_flags = ANIM_BLEND_OUT_AFTER;
    dutchman->m_anims[ANIM_PROD_DECK].m_blendOutTime = 0.25f;
    dutchman->m_anims[ANIM_PROD_DECK].m_name = "ProdDeck";
}

// 0x8028C770
// "grab" grabs the lifted player, or hits the deck
void IThink_LS_Dutchman::OnAnimationEvent(void* a_data, AnimControllerEntry* a_anim,
                                          const char* a_event)
{
    IThink_LS_Dutchman* dutchman = static_cast<IThink_LS_Dutchman*>(a_data);
    if (stricmp(a_event, "grab") == 0) {
        if (dutchman->m_state == LS_DUTCHMAN_PRODDING) {
            dutchman->ProdDeck();
        } else if (dutchman->m_isGrabPending) {
            LSPlayer* player = GetAs<LSPlayer>(dutchman->m_target);
            if (player != 0) {
                player->GetThink()->OnGrabbed();
                dutchman->m_isGrabPending = false;
            }
        }
    }
}

// 0x8028C838
void IThink_LS_Dutchman::LoadAnimations()
{
    m_animController.LoadSet(m_params.m_animSetName);
}

// 0x8028C860
Vector3 IThink_LS_Dutchman::GetVelocity()
{
    return m_velocity;
}

// 0x8028C87C
// Lets go of the target and leaves
void IThink_LS_Dutchman::AbandonTarget()
{
    LetGo();
    if (m_target.m_value == 0) {
        SetState(LS_DUTCHMAN_LEAVING, false);
    }
}

// 0x8028C8C4
void IThink_LS_Dutchman::LetGo()
{
    LSPlayer* player = GetAs<LSPlayer>(m_target);
    if (player != 0) {
        player->GetThink()->SetHolder(0);
        if (!player->GetThink()->IsHeldBy(GameObject(GetDutchman()->m_handle, 0))) {
            m_target.m_value = 0;
        }
    }
}

// 0x8028C998
// Knocks down the players near where it hits the deck
void IThink_LS_Dutchman::ProdDeck()
{
    CallScriptFunction(GetDutchman(), "OnProdDeck");
    SBLevel* level = static_cast<SBLevel*>(g_world);
    float radiusSq = m_params.m_prodRadius * m_params.m_prodRadius;
    Array<GameObjectHandle>& players = level->m_playerObjects;
    for (int i = 0; i < players.m_size; i++) {
        LSPlayer* player = GetAs<LSPlayer>(players[i]);
        if (player != 0) {
            GameObject* dutchman = GetDutchman();
            if (FlatDistanceSquared(PositionOf(dutchman), PositionOf(player)) < radiusSq) {
                player->GetThink()->OnDutchmanStun(dutchman);
            }
        }
    }
}

// 0x8028CAA8
void IThink_LS_Dutchman::SetState(int a_state, bool a_isForced)
{
    if (m_state == a_state && !a_isForced) {
        return;
    }
    int& stateRef = m_state;
    int previous = stateRef;
    stateRef = a_state;
    switch (previous) {
    case LS_DUTCHMAN_HIDDEN:
        GetDutchman()->m_render->Enable(true);
        break;
    }
    switch (a_state) {
    case LS_DUTCHMAN_HIDDEN:
        GetDutchman()->m_render->Enable(false);
        break;
    case LS_DUTCHMAN_CHASING:
        GetDutchman()->m_move->SetFlags(0);
        m_heading = Vector3(0.0f, 0.0f, 0.0f);
        m_grabTarget.m_value = 0;
        m_closingSpeed = 0.0f;
        m_isRising = false;
        m_waitTime = RandRange(m_params.m_waitTimeMin, m_params.m_waitTimeMax);
        break;
    case LS_DUTCHMAN_APPEARING:
        UpdateAppearing(0.0f);
        CallScriptFunction(GetDutchman(), "OnActivated");
        break;
    case LS_DUTCHMAN_LIFTING:
        EnterLifting();
        CallScriptFunction(GetDutchman(), "OnLiftPlayer");
        break;
    case LS_DUTCHMAN_LEAVING:
        EnterLeaving();
        CallScriptFunction(GetDutchman(), "OnEnterStateLeaveScreen");
        break;
    case LS_DUTCHMAN_PATROLLING:
        EnterPatrolling();
        break;
    case LS_DUTCHMAN_MOVING_TO_PROD:
        PickProdPoint();
        break;
    case LS_DUTCHMAN_PRODDING:
        CallScriptFunction(GetDutchman(), "OnEnterStateProdGround");
        break;
    }
    m_closestGap = 3.4028235e38f;
    m_turnLeft = 6.2831855f;
    m_stateTime = 0.0f;
    m_isAnimStarted = false;
}

// 0x8028CC98
// Moves the target along, by its mover if it's a player
void IThink_LS_Dutchman::MoveTarget(const Vector3* a_delta)
{
    if (GetAs<LSPlayer>(m_target) != 0) {
        GetPlayerMover(m_target)->MoveBy(a_delta, false);
    } else {
        GameObject* target = GetObject(m_target);
        if (target != 0 && target->m_world != 0 && target->m_zones[0] != 0) {
            Matrix matrix = target->m_frame->modelling;
            Vector3 pos(matrix.pos.x + a_delta->x, matrix.pos.y + a_delta->y, matrix.pos.z + a_delta->z);
            matrix.pos.x = pos.x;
            matrix.pos.y = pos.y;
            matrix.pos.z = pos.z;
            target->m_world->MoveObject(target, target->m_zones[0], &matrix);
        }
    }
}

// 0x8028CE88
// Once its bounds are known, shows it above its starting point, over the near plane
void IThink_LS_Dutchman::UpdateAppearing(float a_dt)
{
    IRenderSphere sphere;
    if (GetDutchman()->m_render->GetBoundingSphere(&sphere)) {
        m_startPosition = LS_PointAboveOnNearPlane(m_startPosition);
        m_startPosition.y += 0.2f;
        m_startPosition.y += 5.0f;
        Matrix matrix = GetDutchman()->GetMatrix();
        matrix.pos.x = m_startPosition.x;
        matrix.pos.y = m_startPosition.y;
        matrix.pos.z = m_startPosition.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(GetDutchman()->m_frame, &matrix, 0);
        if (GetDutchman()->m_render != 0) {
            GetDutchman()->SetRenderEnabled(true);
        }
        SetState(LS_DUTCHMAN_PATROLLING, false);
    }
}

// 0x8028D008
// For a target that isn't a player, the top of its collision object
Vector3 IThink_LS_Dutchman::GetHandsOffset()
{
    if (IsPlayer(m_target)) {
        Vector3 hands = GetAs<LSPlayer>(m_target)->GetThink()->GetPosition();
        hands -= PositionOf(GetObject(m_gripObject));
        return hands;
    }
    GameObject* target = GetObject(m_target);
    Vector3 top(0.0f, 0.0f, 0.0f);
    if (target != 0) {
        if (target->m_collide != 0) {
            CollisionObject* collision = target->m_collide->m_object;
            if (collision != 0) {
                top = *collision->GetCenter();
                top.y += 0.8f * collision->GetExtent()->y;
            }
        }
    }
    return top;
}

static inline float GetScaledSpeed(const IThink_LS_Dutchman* a_dutchman) {
    return a_dutchman->m_params.m_patrolSpeed * a_dutchman->m_speedScale;
}

// The target player's position from the grip
static inline Vector3 GetHandsFromGrip(IThink_LS_Dutchman* a_dutchman)
{
    Vector3 hands = Deref<LSPlayer>(a_dutchman->m_target)->GetThink()->GetPosition();
    hands -= PositionOf(GetObject(a_dutchman->m_gripObject));
    return hands;
}

// The best player to grab, giving its score
static inline GameObjectHandle FindGrabTarget(IThink_LS_Dutchman* a_dutchman, float* a_score)
{
    SBLevel* level = static_cast<SBLevel*>(g_world);
    return FindBest(level->m_playerObjects, a_dutchman, LS_GrabDistance, IsSmaller, LS_CanGrab,
                    a_dutchman, a_score);
}

// NULL if there's none
static inline LSPlayer* FindNearestPlayer(IThink_LS_Dutchman* a_dutchman)
{
    SBLevel* level = static_cast<SBLevel*>(g_world);
    const GameObjectHandle& nearest =
        FindBest(level->m_playerObjects, &PositionOf(a_dutchman->GetDutchman()), FlatDistanceSqToObject,
                 IsSmaller, LS_CanGrab, a_dutchman, 0);
    return Deref<LSPlayer>(nearest);
}

// 0x8028D1BC
// Heads for the target, picks the best player to grab and closes on them
void IThink_LS_Dutchman::UpdateChasing(float a_dt)
{
    LSPlayer* player = Deref<LSPlayer>(m_target);
    Vector3 pos(PositionOf(GetDutchman()));
    float speed = GetScaledSpeed(this);
    Vector3 hands = GetHandsFromGrip(this);
    float leadTime = m_params.m_leadTime;
    Vector3 lead = player->GetThink()->GetMoveVelocity();
    lead = lead * leadTime;
    Vector3 goal(hands.x + lead.x, 0.0f, hands.z + lead.z);
    goal.y = hands.y + 0.2f;
    if (player->GetThink()->IsBusy()) {
        if (m_grabTarget.m_value != 0) {
            SetState(LS_DUTCHMAN_LEAVING, false);
        } else {
            LSPlayer* nearest = FindNearestPlayer(this);
            float range = m_params.m_chaseSpeed;
            float timeLeft = m_waitTime - m_stateTime;
            if (timeLeft > 0.0f) {
                range += timeLeft * (m_params.m_chaseSpeed * m_speedScale);
            }
            if (nearest == 0 || FlatDistance(PositionOf(nearest), pos) > 1.0f + range) {
                SetState(LS_DUTCHMAN_LEAVING, false);
            } else {
                const GameObjectHandle& handle = nearest->m_handle;
                if (m_grabTarget.m_value == 0) {  // known here; written this way to match
                    m_closestGap = 3.4028235e38f;
                    m_turnLeft = 6.2831855f;
                    TakeHold(handle);
                    if (!GetDutchman()->m_render->m_enabled) {
                        SetState(LS_DUTCHMAN_APPEARING, false);
                    } else {
                        SetState(LS_DUTCHMAN_CHASING, false);
                    }
                }
            }
        }
    } else if (m_grabTarget.m_value != 0) {
        bool arrived = CloseOnTarget(a_dt, m_params.m_grabSpeed * m_speedScale);
        bool turned = TurnToTarget(a_dt);
        if (arrived && turned) {
            SetState(LS_DUTCHMAN_LIFTING, false);
        }
    } else if (m_stateTime > m_waitTime + m_params.m_leadTime) {
        CallScriptFunction(GetDutchman(), "OnPlayerMissed");
        SetState(LS_DUTCHMAN_LEAVING, false);
    } else if (m_stateTime > m_waitTime) {
        float best = 3.4028235e38f;
        GameObjectHandle found = FindGrabTarget(this, &best);
        if (found.m_value != 0 && best < 1.0f) {
            m_grabTarget = found;
            TakeHold(found);
        } else {
            Vector3 step = m_heading;
            Normalize(step);
            step *= m_closingSpeed * a_dt;
            step.y = -speed * a_dt;
            Move(step);
        }
    } else {
        Vector3 step = goal - pos;
        m_closingSpeed = MaxOf(m_params.m_grabSpeed * m_speedScale, sqrtf(step.LengthSquared()) / leadTime);
        Normalize(step);
        MovePointTowards(&m_heading, &step, 5.0f * a_dt);
        step *= a_dt * (m_params.m_chaseSpeed * m_speedScale);
        if (m_onScreenTime > m_turnDelay) {
            m_isRising = true;
        } else if (m_offScreenTime > m_turnDelay) {
            m_isRising = false;
        }
        if (m_isRising) {
            step.y = speed * a_dt;
        } else {
            step.y = -speed * a_dt;
        }
        Move(step);
    }
}

// 0x8028DBFC
void IThink_LS_Dutchman::TakeHold(const GameObjectHandle& a_target)
{
    LetGo();
    // The cast drops const, so a_target is read again below
    m_target.m_value = const_cast<GameObjectHandle&>(a_target).m_value;
    LSPlayer* player = GetAs<LSPlayer>(a_target);
    if (player != 0) {
        player->GetThink()->SetHolder(GetDutchman());
        m_speedScale = Lerp(0.9f, 1.1f, player->GetThink()->GetSkill());
    } else {
        m_speedScale = 1.0f;
    }
}

// 0x8028DD6C
bool IThink_LS_Dutchman::TurnToTarget(float a_dt)
{
    Vector3 facing = GetAs<LSPlayer>(m_target)->m_frame->modelling.at;
    float step = 12.566371f * a_dt;
    const RwV3d& ownFacing = GetDutchman()->m_frame->modelling.at;
    float angle = GetTurnAngle2D(facing.x, facing.z, ownFacing.x, ownFacing.z);
    if (angle < fabsf(m_turnLeft)) {
        m_turnLeft = angle;
    }
    Matrix matrix = GetDutchman()->m_frame->modelling;
    Vector3 direction = facing;
    bool done = TurnTowardsAboutY(&matrix, &direction, step);
    MoveTowards(&m_turnLeft, 0.0f, step);
    RwMatrixOptimize(&matrix, 0);
    PlaceObject(GetDutchman(), &matrix);
    return done;
}

// 0x8028DF68
bool IThink_LS_Dutchman::CloseOnTarget(float a_dt, float a_speed)
{
    Vector3 move;
    Vector3 gap;
    Vector3 target = GetAs<LSPlayer>(m_target)->GetThink()->GetPosition();
    target -= PositionOf(GetObject(m_gripObject));
    Vector3 pos(PositionOf(GetDutchman()));
    float step = a_speed * a_dt;
    float distance = sqrtf((gap = target - pos).LengthSquared());
    if (distance < m_closestGap) {
        m_closestGap = distance;
    }
    bool isThere = false;
    float remaining = m_closestGap - step;
    if (remaining < 0.0f) {
        isThere = true;
        remaining = 0.0f;
    }
    m_closestGap = remaining;
    Vector3 back = Normalized(pos - target);
    Vector3 to = target + back * remaining;
    move = to - pos;
    Move(move);
    return isThere;
}

static inline void CopyVector(Vector3& a_to, Vector3& a_from)
{
    a_to.x = a_from.x;
    a_to.y = a_from.y;
    a_to.z = a_from.z;
}

// 0x8028E320
void IThink_LS_Dutchman::Move(const Vector3& a_delta)
{
    if (!IsZero(a_delta)) {
        IMoveFly* mover = static_cast<IMoveFly*>(GetDutchman()->m_move);
        mover->MoveBy(a_delta);
        // The cast drops const, so a_delta is read again here
        CopyVector(m_frameMove, const_cast<Vector3&>(a_delta));
    }
}

// 0x8028E3B4
// Moves the player's hands to the grip and picks the character's animation
void IThink_LS_Dutchman::EnterLifting()
{
    IThink_LSPlayer* player = GetPlayerThinkAt(m_target);
    LSPlayer* target = GetAs<LSPlayer>(m_target);
    Vector3 pos(PositionOf(GetDutchman()));
    player->SetCarried(&GetDutchman()->m_handle, 0.0f);
    Matrix matrix = target->m_frame->modelling;
    Vector3 hands = GetHandsFromGrip(this);
    Vector3 move = pos - hands;
    Vector3 position(matrix.pos.x + move.x, matrix.pos.y + move.y, matrix.pos.z + move.z);
    matrix.pos.x = position.x;
    matrix.pos.y = position.y;
    matrix.pos.z = position.z;
    LS_SetOptimizedFrameMatrix(target, &matrix);
    Vector3 grip = GetHandsOffset();
    Matrix inverse = GetDutchman()->m_frame->modelling;
    MatrixInvert(&inverse);
    m_gripOffset = pos - grip;
    RotateVector(&inverse, &m_gripOffset);
    m_isGrabPending = true;
    m_grabAnim = ANIM_IDLE;
    for (unsigned int i = 0; i < 6; i++) {
        if (stricmp(GetCharacter(i)->m_name, target->m_name.m_chars) == 0) {
            m_grabAnim = i + 1;
            break;
        }
    }
    if (m_grabAnim == ANIM_IDLE) {
        m_grabAnim = ANIM_GRAB_SPONGEBOB;
    }
}

// 0x8028E7D4
void IThink_LS_Dutchman::UpdateLifting(float a_dt)
{
}

// 0x8028E7D8
// Picks where on the path it starts and how long it patrols
void IThink_LS_Dutchman::EnterPatrolling()
{
    Spline* path = GetPath();
    float length = path->m_length;
    m_pathDistance = RandRange(0.0f, length);
    m_waitTime = RandRange(m_params.m_waitTimeMin, m_params.m_waitTimeMax);
}

// 0x8028E89C
void IThink_LS_Dutchman::UpdatePatrolling(float a_dt)
{
    Spline* path = GetPath();
    float step = a_dt * m_params.m_patrolSpeed;
    m_pathDistance += step;
    if (m_pathDistance > path->m_length) {
        m_pathDistance = 0.0f;
    }
    Vector3 next;
    path->GetPosition(path->GetPlaceAt(m_pathDistance), &next);
    const Vector3& position = PositionOf(GetDutchman());
    Vector3 way(next.x - position.x, next.y - position.y, next.z - position.z);
    bool isLevel = fabsf(way.y) < 0.05f;
    if (step < Length(way)) {
        Normalize(way);
        way *= step;
    }
    Move(way);
    if (m_stateTime > m_waitTime && isLevel) {
        SetState(LS_DUTCHMAN_MOVING_TO_PROD, false);
    }
}

// 0x8028EC0C
// A random one, but not the one it's at
void IThink_LS_Dutchman::PickProdPoint()
{
    unsigned int count = m_prodPoints.m_size;
    unsigned int index = rand() % count;
    unsigned int first = index;
    GameObject* point = GetObject(m_prodPoints.m_data[index]);
    while (FlatDistanceTo(m_prodPoint, point) < 0.5f) {
        if (++index >= m_prodPoints.m_size) {
            index = 0;
        }
        if (index == first) {
            break;
        }
        point = GetObject(m_prodPoints.m_data[index]);
    }
    m_prodPoint = PositionOf(point);
    m_prodPoint.y = 0.0f;
}

// 0x8028EE18
void IThink_LS_Dutchman::UpdateMovingToProd(float a_dt)
{
    float step = a_dt * m_params.m_chaseSpeed;
    const Vector3& position = PositionOf(GetDutchman());
    Vector3 way(m_prodPoint.x - position.x, m_prodPoint.y - position.y, m_prodPoint.z - position.z);
    if (step < Length(way)) {
        Normalize(way);
        way *= step;
    } else {
        SetState(LS_DUTCHMAN_PRODDING, false);
    }
    if (m_stateTime > 10.0f) {
        SetState(LS_DUTCHMAN_PRODDING, false);
    }
    Move(way);
}

// 0x8028F14C
void IThink_LS_Dutchman::UpdateProdding(float a_dt)
{
}

// 0x8028F150
void IThink_LS_Dutchman::EnterLeaving()
{
    IThink_LSPlayer* player = GetPlayerThinkAt(m_target);
    if (player != 0) {
        player->SetCarried(0, 0.0f);
    }
    m_grabTarget.m_value = 0;
}

// 0x8028F1F0
// Rises off the screen
void IThink_LS_Dutchman::UpdateLeaving(float a_dt)
{
    Move(Vector3(0.0f, 1.0f, 0.0f) * a_dt * m_params.m_leaveSpeed);
    HideWhenGone();
}

// 0x8028F2AC
// Hides it once it's above where it started
void IThink_LS_Dutchman::HideWhenGone()
{
    if (PositionOf(GetDutchman()).y > m_startPosition.y) {
        SetState(LS_DUTCHMAN_HIDDEN, false);
    }
}

// 0x8028F2EC
void IThink_LS_Dutchman::UpdateAnimations(float a_dt)
{
    m_animController.BeginUpdate(GetDutchman()->m_animate);
    switch (m_state) {
    case LS_DUTCHMAN_PRODDING:
        if (StepAnimToEnd(&m_anims[ANIM_PROD_DECK], &m_isAnimStarted, 0)) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            if (m_prodsLeft != 0) {
                m_prodsLeft--;
                SetState(LS_DUTCHMAN_MOVING_TO_PROD, false);
            } else {
                SetState(LS_DUTCHMAN_LEAVING, false);
            }
        }
        break;
    case LS_DUTCHMAN_LIFTING: {
        float phase = 0.0f;
        if (StepAnimToEnd(&m_anims[m_grabAnim], &m_isAnimStarted, &phase)) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            SetState(LS_DUTCHMAN_LEAVING, false);
        }
        if (m_isGrabPending && phase > 0.5f) {
            LSPlayer* player = GetAs<LSPlayer>(m_target);
            if (player != 0) {
                player->GetThink()->OnGrabbed();
                m_isGrabPending = false;
            }
        }
        break;
    }
    default:
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        break;
    }
    m_animController.EndUpdate();
}

// 0x8028F470
// Looked up by name once
GameObject* IThink_LS_Dutchman::GetManagerObject()
{
    if (m_manager.m_value == 0) {
        GameObject* object = g_world->FindObject(m_params.m_managerName);
        if (object != 0) {
            m_manager = object->m_handle;
        } else {
            return 0;
        }
    }
    return GetAs<GameObject>(m_manager);
}

// 0x8028F514
// The patrol path, looked up by name once
Spline* IThink_LS_Dutchman::GetPath()
{
    if (m_path.m_value == 0) {
        GameObject* object = g_world->FindObject(m_params.m_pathName);
        if (object != 0) {
            m_path = object->m_handle;
        } else {
            return 0;
        }
    }
    return GetAs<Spline>(m_path);
}

// 0x8028F5B8
bool LS_CanGrab(const GameObjectHandle* a_player, IThink_LS_Dutchman* a_dutchman)
{
    return !GetAs<LSPlayer>(*a_player)->GetThink()->IsBusy();
}

static inline void GetWay(Vector3& a_way, const Vector3& a_to, const Vector3& a_from)
{
    SetDifference(a_way, a_to, a_from);
}

// 0x8028F630
float LS_GrabDistance(const GameObjectHandle* a_player, IThink_LS_Dutchman* a_dutchman)
{
    GameObject* player = GetAs<GameObject>(*a_player);
    Vector3 way;
    GetWay(way, PositionOf(player), PositionOf(a_dutchman->GetDutchman()));
    float flat = sqrtf(way.x * way.x + way.z * way.z);
    if (flat > 1e-6f) {
        Vector3 facing = a_dutchman->GetDutchman()->m_frame->modelling.at;
        float ahead = Dot(facing, way) / Length(way);
        float behind = 0.5f * (1.0f - ahead);
        return flat * (1.0f + behind);
    }
    return flat;
}

// 0x8028F8C0
void BindLSDutchmanLib(gmMachine* a_machine)
{
}
