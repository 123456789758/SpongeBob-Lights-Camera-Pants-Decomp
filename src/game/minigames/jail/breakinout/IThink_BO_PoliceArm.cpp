// Breakin' Out: the police arm's think part. The watch light sends it after a player it has caught:
// it comes down from the top of the view, grabs them, lifts them over the wall and drops them into
// the containment pen, then leaves and destroys itself.
// The file name and the names are made up.

#include "game/util/RenderMatrix.h"
#include "game/minigames/jail/breakinout/IThink_BO_PoliceArm.h"
#include "game/effects/FxP2P.h"
#include "game/objects/IMoveFly.h"
#include "game/util/Rotation.h"
#include "game/util/MotionUtil.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/IThink_BO_Watchlight.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "game/minigames/jail/breakinout/IThink_BO_Player.h"
#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/camera/Camera.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/Origin.h"
#include "gmMachine.h"
#include "game/minigames/jail/breakinout/BOPoliceArm.h"
#include "game/minigames/jail/breakinout/BO_VectorUtil.h"
#include "engine/objects/parts/MoveHelpers.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

// What a police arm's think part is made from (the rest of its object's data)
struct IThink_BO_PoliceArmData : public BOPoliceArmData {
    /* 0x7C */ float m_appearDelay;
    /* 0x80 */ float m_descendSpeed;
    /* 0x84 */ float m_leaveSpeed;
    /* 0x88 */ float m_dropSpeed;
    /* 0x8C */ float unk8C;  // only copied to unk5C
    /* 0x90 */ float m_liftSpeed;
    /* 0x94 */ float m_carrySpeed;
    /* 0x98 */ float m_carryHeight;
};

extern signed char g_p2pStateFlag;

void BindBOPoliceArmLib(gmMachine* a_machine);

#pragma explicit_zero_data on
static float s_minCatchHeight = 0.8f - 0.000001f;
#pragma explicit_zero_data reset

inline Vector3::Vector3() {}

// The player object of a handle that's known to be one (NULL if it has been freed)
static inline BOPlayer* LookupPlayer(const GameObjectHandle& a_handle) {
    GameObjectHandle handle = a_handle;
    BOPlayer* player = static_cast<BOPlayer*>(GetObject(handle));
    if (player != 0) {
        return player;
    }
    return 0;
}

// The same, for a handle that may be empty
static inline BOPlayer* GetPlayerFrom(const GameObjectHandle& a_handle) {
    if (a_handle.m_value == 0) {
        return 0;
    }
    return LookupPlayer(a_handle);
}

static inline bool IsPlayerHandle(const GameObjectHandle& a_handle) {
    return GetPlayerFrom(a_handle) != 0;
}

// Any object of a handle that may be empty
static inline GameObject* LookupObject(const GameObjectHandle& a_handle) {
    if (a_handle.m_value == 0) {
        return 0;
    }
    return GetObject(a_handle);
}

static inline IMove* GetMoverOf(const GameObjectHandle& a_handle) {
    GameObject* player = GetPlayerFrom(a_handle);
    return player != 0 ? player->m_move : 0;
}

// Where the object is (the origin if it has been freed)
static inline Vector3 GetPositionOf(const GameObjectHandle& a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        return Vector3(object->m_frame->modelling.pos);
    }
    return g_origin;
}

// Where the arm has to be for its hook attach point to be at the player's grab position
static inline Vector3 GetAttachGoal(BOPlayer* a_player, const GameObjectHandle& a_hookAttach) {
    Vector3 goal = a_player->GetThink()->GetGrabPosition();
    goal -= GetPositionOf(a_hookAttach);
    return goal;
}

static inline IThink_BO_Player* GetPlayerThink(const GameObjectHandle& a_handle) {
    BOPlayer* player = GetPlayerFrom(a_handle);
    return player != 0 ? player->GetThink() : 0;
}

// Whether its model was drawn in the last frame
static inline bool IsDrawn(GameObject* a_object) {
    unsigned int frame = a_object->m_world->m_drawFrame;
    return a_object->m_render->m_drawnFrame == frame;
}

// Rotates about x: one row, then the whole matrix
static inline void RotateRowX(RwV3d& a_row, float a_sine, float a_cosine) {
    float y = a_row.y;
    a_row.y = a_row.y * a_cosine + a_row.z * -a_sine;
    a_row.z = y * a_sine + a_row.z * a_cosine;
}

static inline void RotateRowsX(RwMatrixTag* a_matrix, float a_degrees) {
    float sine = sin(0.017453292f * a_degrees);
    float cosine = cos(0.017453292f * a_degrees);
    RotateRowX(a_matrix->right, sine, cosine);
    RotateRowX(a_matrix->up, sine, cosine);
    RotateRowX(a_matrix->at, sine, cosine);
    RotateRowX(a_matrix->pos, sine, cosine);
}

static inline void CleanUpMatrix(RwMatrixTag* a_matrix) {
    RwMatrixOptimize(a_matrix, 0);
    a_matrix->flags &= ~MATRIX_IDENTITY;
}

// 0x802267DC
IThink_BO_PoliceArm::IThink_BO_PoliceArm() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_hasDropPoint = false;
    m_dontCatch = false;
    m_hasDropped = false;
    m_hasCaught = false;
    m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    m_distanceLeft = 3.4028235e38f;
    m_angleLeft = 6.2831855f;
    m_hookAttach.m_value = 0;
    m_target.m_value = 0;
    m_state = STATE_IDLE;
    m_appearDelay = 0.0f;
    m_descendSpeed = 0.0f;
    m_leaveSpeed = 0.0f;
    m_dropSpeed = 0.0f;
    unk5C = 7.0f;
    m_liftSpeed = 0.0f;
    m_carrySpeed = 0.0f;
    m_acceleration = 0.0f;
    m_carryHeight = 0.0f;
    m_waitTime = 0.0f;
    m_offset = Vector3(0.0f, 0.0f, 0.0f);
    m_descended = 0.0f;
    m_clawAngle = 0.0f;
    m_isNewState = false;
    m_pausedFlags = 0;
    m_isPaused = false;
}

// 0x802268F4
IThink_BO_PoliceArm::~IThink_BO_PoliceArm() {
    if (m_target.m_value != 0) {
        ReleaseTarget();
    }
}

// 0x80226988
IThink_BO_PoliceArm* CreateIThink_BO_PoliceArm(GameObject* a_owner, IThink_BO_PoliceArmData* a_data) {
    IThink_BO_PoliceArm* arm = (IThink_BO_PoliceArm*)MemAlloc(sizeof(IThink_BO_PoliceArm), 0);
    new (arm) IThink_BO_PoliceArm;
    arm->SetOwner(a_owner);
    arm->m_appearDelay = a_data->m_appearDelay;
    arm->m_descendSpeed = a_data->m_descendSpeed;
    arm->m_leaveSpeed = a_data->m_leaveSpeed;
    arm->m_dropSpeed = a_data->m_dropSpeed;
    arm->unk5C = a_data->unk8C;
    arm->m_liftSpeed = a_data->m_liftSpeed;
    arm->m_carrySpeed = a_data->m_carrySpeed;
    arm->m_carryHeight = a_data->m_carryHeight;
    BindBOPoliceArmLib(g_scriptMachine);
    return arm;
}

// 0x80226A40
void IThink_BO_PoliceArm::Release() {
    this->~IThink_BO_PoliceArm();
    MemFree(this);
}

// 0x80226A84
void IThink_BO_PoliceArm::Update(float a_dt) {
    if (!m_isPaused) {
        if (GetTargetObject() == 0) {
            LoseTarget();
        }
        switch (m_state) {
        case STATE_APPEAR:
            UpdateAppear(a_dt);
            break;
        case STATE_APPROACH:
            UpdateApproach(a_dt);
            break;
        case STATE_LIFT:
            UpdateLift();
            break;
        case STATE_CARRY:
            UpdateCarry(a_dt);
            break;
        case STATE_DROP:
            UpdateDrop(a_dt);
            break;
        case STATE_LEAVE:
            UpdateLeave(a_dt);
            break;
        case STATE_ALIGN:
            UpdateAlign(a_dt);
            break;
        case STATE_DONE:
            break;
        }
        bool isCarrying = false;
        IThink_BO_Player* player = GetTargetPlayer();
        if (player != 0 && player->IsCapturedBy(&GetGameObject()->m_handle)) {
            if (m_state != STATE_APPROACH) {
                isCarrying = true;
            }
        } else if (m_state == STATE_LIFT) {
            isCarrying = true;
        }
        if (isCarrying) {
            Vector3 position = GetGameObject()->m_frame->modelling.pos;
            Vector3 goal = GetGoal();
            Vector3 offset = m_offset;
            RotateVector(&GetGameObject()->m_frame->modelling, &offset);
            Vector3 step = position - goal - offset;
            MoveTarget(step);
        }
        m_isNewState = false;
    }
}

// Sets the rotation about z of an identity matrix
static inline void TurnZ(RwMatrixTag* a_matrix, float a_angle) {
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    a_matrix->right.x = cosine;
    a_matrix->right.y = sine;
    a_matrix->up.y = cosine;
    a_matrix->up.x = -sine;
}

// 0x80226CC0
void IThink_BO_PoliceArm::TurnClaw(int a_index, float a_angle) {
    GameObject* claw = GetObject(m_claws[a_index]);
    if (claw != 0) {
        Vector3 position = claw->m_frame->modelling.pos;
        RenderMatrix frame;
        SetIdentity(&frame.m_matrix);
        TurnZ(&frame.m_matrix, a_angle);
        RotateRowsX(&frame.m_matrix, -30.0f);
        frame.m_matrix.pos.x = position.x;
        frame.m_matrix.pos.y = position.y;
        frame.m_matrix.pos.z = position.z;
        CleanUpMatrix(&frame.m_matrix);
        RwFrameTransform(claw->m_frame, &frame.m_matrix, 0);
    }
}

// 0x80226EE4
// The two claws turn opposite ways
void IThink_BO_PoliceArm::SetClawAngle(float a_angle) {
    m_clawAngle = a_angle;
    TurnClaw(0, a_angle);
    TurnClaw(1, -a_angle);
}

// The length along the ground. Not FlatDistance.h's: the code needs one that isn't inline.
static float FlatLength(const Vector3& a_vector) {
    return sqrtf(a_vector.x * a_vector.x + a_vector.z * a_vector.z);
}

static inline float FlatDistance(const RwV3d& a_first, const RwV3d& a_second) {
    return FlatLength(Vector3(a_first.x - a_second.x, 0.0f, a_first.z - a_second.z));
}

// 0x80226F34
// The model's pre-draw callback (set by BOPoliceArm): draws the arm's effect from the object up to the
// view plane
extern "C" void BO_DrawPoliceArmEffect(IRender* a_model) {
    BOPoliceArm* arm = static_cast<BOPoliceArm*>(a_model->IComponent::m_owner);
    FxP2P* effect = arm->m_armEffect;
    g_p2pStateFlag = -1;
    Vector3 start = arm->m_frame->modelling.pos;
    effect->SetStart((RwV3d*)&start);
    const Vector3& end = BO_ProjectUp(start);
    effect->SetEnd((RwV3d*)&end);
    effect->Update(0.01f);
    effect->Draw();
    g_p2pStateFlag = 0;
}

// 0x80226FDC
// Finds the children of its object: the hook attach point (the one with no model, TMP_hookattach)
// and the two claws
bool IThink_BO_PoliceArm::Activate() {
    GameObject* object = GetGameObject();
    for (IHierarchy* node = object->m_hierarchy->GetFirstChild(); node != 0; node = node->GetNextSibling()) {
        GameObject* child = node->GetOwner();
        if (child->m_render == 0) {
            m_hookAttach = child->m_handle;
        } else if (child->m_frame->modelling.up.x < 0.0f) {
            m_claws[0] = child->m_handle;
        } else {
            m_claws[1] = child->m_handle;
        }
    }
    object->m_move->AddScriptFlags(MOVE_OPT_NO_FACING);
    m_acceleration = static_cast<IMoveFly*>(object->m_move)->GetAcceleration();
    if (GetGameObject()->m_render != 0) {
        GetGameObject()->SetRenderEnabled(false);
    }
    SetClawAngle(0.5235988f);  // open (30 degrees)
    return true;
}

// 0x802270E4
void IThink_BO_PoliceArm::Deactivate() {
}

// 0x802270E8
GameObject* IThink_BO_PoliceArm::GetTargetObject() {
    if (m_target.m_value == 0) {
        return 0;
    }
    return GetObject(m_target);
}

// 0x80227134
IThink_BO_Player* IThink_BO_PoliceArm::GetTargetPlayer() {
    BOPlayer* target = GetPlayerFrom(m_target);
    if (target == 0) {
        return 0;
    }
    return target->GetThink();
}

// 0x802271BC
// Goes after the player, unless it has caught one, is busy, or another arm is after this one
bool IThink_BO_PoliceArm::SetTarget(const GameObjectHandle& a_player) {
    if (m_hasCaught || (m_state > STATE_APPROACH && m_state != STATE_LEAVE)) {
        return false;
    }
    if (m_clawAngle < 0.5235988f) {
        return false;
    }
    if (m_state == STATE_LEAVE && m_hasDropped && GetGameObject()->m_frame->modelling.pos.y < 4.0f) {
        return false;
    }
    m_hasDropped = false;
    BOPlayer* player = LookupPlayer(a_player);
    if (player != 0) {
        if (player->GetThink()->m_isTargeted) {
            ReleaseTarget();
            return false;
        }
        IThink_BO_Player* think = player->GetThink();
        think->m_isTargeted = true;
    }
    m_distanceLeft = 3.4028235e38f;
    m_angleLeft = 6.2831855f;
    ReleaseTarget();
    m_target = a_player;
    if (!GetGameObject()->m_render->m_enabled) {
        SetState(STATE_APPEAR);
    } else {
        SetState(STATE_ALIGN);
    }
    return true;
}

// 0x8022734C
void IThink_BO_PoliceArm::SetPaused(bool a_isPaused) {
    m_isPaused = a_isPaused;
    IMove* mover = GetGameObject()->m_move;
    if (a_isPaused) {
        m_pausedFlags = mover->GetFlags();
        mover->SetFlags(0);
    } else {
        mover->SetFlags(m_pausedFlags);
    }
}

// 0x802273DC
void IThink_BO_PoliceArm::LoseTarget() {
    ReleaseTarget();
    if (m_target.m_value == 0) {
        SetState(STATE_LEAVE);
    }
}

// 0x80227420
// The player stays the target while this arm still holds them
void IThink_BO_PoliceArm::ReleaseTarget() {
    BOPlayer* player = LookupPlayer(m_target);
    if (player != 0) {
        IThink_BO_Player* think = player->GetThink();
        think->m_isTargeted = false;
        if (!player->GetThink()->IsCapturedBy(&GetGameObject()->m_handle)) {
            m_target.m_value = 0;
        }
    }
    m_hasDropPoint = false;
}

// 0x802274DC
void IThink_BO_PoliceArm::SetState(int a_state) {
    m_isNewState = true;
    if (m_state != a_state) {
        int previous = m_state;
        m_state = a_state;
        switch (previous) {
        case STATE_APPROACH:
            m_velocity = Vector3(0.0f, 0.0f, 0.0f);
            m_descended = 0.0f;
            break;
        case STATE_DROP: {
            BOPlayer* player = GetPlayerFrom(m_target);
            IThink_BO_Player* think = player != 0 ? player->GetThink() : 0;
            if (think != 0) {
                think->SetCaptor(0, m_dropSpeed);
                think->m_isTargeted = false;
            }
            break;
        }
        }
        switch (a_state) {
        case STATE_ALIGN:
            GetGameObject()->m_move->SetFlags(0);
            break;
        case STATE_APPEAR:
            UpdateAppear(0.0f);
            break;
        case STATE_LIFT:
            EnterLift();
            break;
        case STATE_CARRY:
            EnterCarry();
            break;
        case STATE_DROP:
            EnterDrop();
            break;
        case STATE_LEAVE:
            EnterLeave();
            break;
        default:
            break;
        }
        m_distanceLeft = 3.4028235e38f;
        m_angleLeft = 6.2831855f;
    }
}

// 0x8022767C
// Moves what it holds, facing it the arm's way
void IThink_BO_PoliceArm::MoveTarget(const Vector3& a_delta) {
    if (IsPlayerHandle(m_target)) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetMoverOf(m_target));
        mover->MoveBy(&a_delta, false);
        BOPlayer* player = GetPlayerFrom(m_target);
        const RwV3d& at = GetGameObject()->m_frame->modelling.at;
        Vector3 facing(at);
        facing.y = 0.0f;
        Normalize(facing);
        LookAlong(player, facing, Vector3(0.0f, 1.0f, 0.0f));
    } else {
        GameObject* object = LookupObject(m_target);
        if (object != 0 && object->m_world != 0 && object->m_zones[0] != 0) {
            Matrix frame = object->m_frame->modelling;
            Vector3 position(frame.pos.x + a_delta.x, frame.pos.y + a_delta.y, frame.pos.z + a_delta.z);
            frame.pos.x = position.x;
            frame.pos.y = position.y;
            frame.pos.z = position.z;
            object->m_world->MoveObject(object, object->m_zones[0], &frame);
        }
    }
}

// 0x80227A60
// After the delay, appears above its goal, on the view plane
void IThink_BO_PoliceArm::UpdateAppear(float a_dt) {
    if (m_waitTime < m_appearDelay) {
        m_waitTime += a_dt;
    } else {
        IRenderSphere sphere;
        if (GetGameObject()->m_render->GetBoundingSphere(&sphere)) {
            Vector3 goal = GetGoal();
            Vector3 above = BO_ProjectUp(goal);
            Matrix frame = GetGameObject()->GetMatrix();
            above.y += 0.05f;
            frame.pos.x = above.x;
            frame.pos.y = above.y;
            frame.pos.z = above.z;
            frame.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(GetGameObject()->m_frame, &frame, 0);
            if (GetGameObject()->m_render != 0) {
                GetGameObject()->SetRenderEnabled(true);
            }
            SetState(STATE_APPROACH);
        }
    }
}

// 0x80227BEC
// Where to go: by the player's grab position, or else over the object's collision box
Vector3 IThink_BO_PoliceArm::GetGoal() {
    if (IsPlayerHandle(m_target)) {
        Vector3 goal = LookupPlayer(m_target)->GetThink()->GetGrabPosition();
        goal -= GetPositionOf(m_hookAttach);
        return goal;
    } else {
        GameObject* object = LookupObject(m_target);
        Vector3 position(0.0f, 0.0f, 0.0f);
        if (object != 0 && object->m_collide != 0) {
            CollisionObject* body = object->m_collide->m_object;
            if (body != 0) {
                position = body->m_center;
                position.y += 0.8f * body->m_extent.y;
            }
        }
        return position;
    }
}

// 0x80227DF0
void IThink_BO_PoliceArm::UpdateApproach(float a_dt) {
    if (GetPlayerFrom(m_target) != 0) {
        UpdateCatch(a_dt);
    } else {
        GameObject* object = LookupObject(m_target);
        if (object != 0) {
            IMoveFly* mover = GetMover();
            if (mover != 0) {
                switch (mover->GetType()) {
                case 5:  // a flying mover
                    mover = GetMover();
                    if (mover != 0) {
                        if (m_isNewState) {
                            Vector3 goal = GetGoal();
                            float speed = m_descendSpeed;
                            mover->SetFlags(MOVE_STATE_TO_TARGET);
                            mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
                            mover->SetTarget(&goal);
                            mover->SetTopSpeed(speed);
                        } else if (mover->GetFlags() != MOVE_STATE_TO_TARGET) {
                            SetState(STATE_LIFT);
                        }
                    }
                    break;
                }
            }
        }
    }
}

// 0x80227FE4
// Turns the player's way and comes over them
void IThink_BO_PoliceArm::UpdateAlign(float a_dt) {
    bool isFacing = TurnToTarget(a_dt);
    bool isThere = MoveToTarget(a_dt, false);
    if (isThere && isFacing) {
        SetState(STATE_APPROACH);
    }
}

// 0x80228054
// Flies down to the player and grabs them within 0.8, then closes the claws
void IThink_BO_PoliceArm::UpdateCatch(float a_dt) {
    IMoveFly* mover = GetMover();
    Vector3 position = GetGameObject()->m_frame->modelling.pos;
    mover->GetTarget();
    m_waitTime += a_dt;
    Vector3 goal = GetAttachGoal(LookupPlayer(m_target), m_hookAttach);
    bool isThere = false;
    bool isClosed = false;
    if (m_hasCaught) {
        isThere = MoveToTarget(5.0f * a_dt, true);
        isClosed = MoveTowards(&m_clawAngle, 0.0f, 3.1415927f * a_dt);
        SetClawAngle(m_clawAngle);
    } else {
        BO_SteerTowards(&m_velocity, &position, &goal, 55.0f, 10.0f, 6.0f, a_dt);
        MoveAvoidingWalls(m_velocity * a_dt);
        if (m_distanceLeft >= 0.8f) {
            float height = fabsf(position.y - goal.y);
            if (height < m_distanceLeft) {
                m_distanceLeft = height;
            }
            float drop = a_dt * m_descendSpeed;
            if (!IsDrawn(GetGameObject())) {
                Plane plane = BO_GetViewPlane();
                float room;
                if (BO_HitPlane(position, Vector3(0.0f, -1.0f, 0.0f), plane, &room)) {
                    room -= 0.05f;
                    if (room > 0.0f) {
                        drop = drop > room ? drop : room;
                    }
                }
            }
            if (m_descended < 0.5f) {
                drop += 5.0f * a_dt;
            }
            m_descended += drop;
            float left = m_distanceLeft - drop;
            m_distanceLeft = s_minCatchHeight > left ? s_minCatchHeight : left;
        }
        if (m_distanceLeft < 0.8f) {
            BOPlayer* player = LookupPlayer(m_target);
            if (player != 0 && !m_dontCatch) {
                if (player->GetThink()->CanBeGrabbed() && !m_hasCaught) {
                    player->GetThink()->SetState(IThink_BO_Player::STATE_CAPTURED, false);
                    m_hasCaught = true;
                    m_distanceLeft = 3.4028235e38f;
                }
            }
        } else {
            mover->MoveBy(Vector3(0.0f, goal.y + m_distanceLeft - position.y, 0.0f));
        }
    }
    bool isFacing = TurnToTarget(a_dt);
    if (isThere && isFacing && isClosed) {
        SetState(STATE_LIFT);
    }
}

// 0x802284F8
// Turns to face the player's way (true once it does)
bool IThink_BO_PoliceArm::TurnToTarget(float a_dt) {
    GameObject* player = LookupPlayer(m_target);
    const RwV3d& theirAt = player->m_frame->modelling.at;
    Vector3 theirs(theirAt);
    Normalize(theirs);
    const RwV3d& myAt = GetGameObject()->m_frame->modelling.at;
    Vector3 mine(myAt);
    Normalize(mine);
    float step = 6.2831855f * a_dt;
    float angle = GetTurnAngle2D(theirs.x, theirs.z, mine.x, mine.z);
    if (angle < fabsf(m_angleLeft)) {
        m_angleLeft = angle;
    }
    Matrix frame = GetGameObject()->m_frame->modelling;
    Vector3 direction = theirs;
    bool isFacing = TurnTowardsAboutY(&frame, &direction, step);
    MoveTowards(&m_angleLeft, 0.0f, step);
    RwMatrixOptimize(&frame, 0);
    PlaceObject(GetGameObject(), &frame);
    return isFacing;
}

// 0x80228918
// Closes in on the player at m_carrySpeed (a_isFull: in height too); true once there
bool IThink_BO_PoliceArm::MoveToTarget(float a_dt, bool a_isFull) {
    BOPlayer* player = LookupPlayer(m_target);
    Vector3 goal = GetAttachGoal(player, m_hookAttach);
    float step = m_carrySpeed * a_dt;
    Vector3 position = GetGameObject()->m_frame->modelling.pos;
    float distance;
    if (a_isFull) {
        distance = sqrtf((goal - position).LengthSquared());
    } else {
        float dx = goal.x - position.x;
        float dz = goal.z - position.z;
        distance = sqrtf(dx * dx + dz * dz);
    }
    if (distance < m_distanceLeft) {
        m_distanceLeft = distance;
    }
    bool isThere = false;
    float left = m_distanceLeft - step;
    if (left < 0.0f) {
        isThere = true;
        left = 0.0f;
    }
    m_distanceLeft = left;
    Vector3 away(position.x - goal.x, position.y - goal.y, position.z - goal.z);
    if (!a_isFull) {
        away.y = 0.0f;
    }
    Normalize(away);
    Vector3 next = goal + away * left;
    Vector3 delta = next - position;
    if (!a_isFull) {
        delta.y = 0.0f;
    }
    MoveAvoidingWalls(delta);
    return isThere;
}

// 0x80228E00
// Moves, without going further through the watch light's walls (except while dropping)
void IThink_BO_PoliceArm::MoveAvoidingWalls(const Vector3& a_delta) {
    bool isStill = false;
    if (a_delta.x == 0.0f && a_delta.y == 0.0f && a_delta.z == 0.0f) {
        isStill = true;
    }
    if (!isStill) {
        IMoveFly* mover = GetMover();
        if (m_state == STATE_DROP) {
            mover->MoveBy(a_delta);
            return;
        }
        Vector3 move = a_delta;
        Vector3 position = GetGameObject()->m_frame->modelling.pos;
        for (int i = 0; i < m_walls.m_size; i++) {
            const Plane& wall = m_walls.m_data[i];
            float distance = Dot(wall.m_normal, position) - wall.m_distance;
            int side;
            if (distance > 0.2f) {
                side = 1;
            } else if (distance < -0.2f) {
                side = 2;
            } else {
                side = 0;
            }
            if (side != 1) {
                float approach = Dot(wall.m_normal, move);
                if (approach < 0.0f) {
                    move -= wall.m_normal * (approach - 0.000001f);
                }
            }
        }
        mover->MoveBy(move);
    }
}

inline bool IThink_BO_PoliceArm::HasTarget() {
    return IsPlayerHandle(m_target);
}

// 0x80228F80
// Puts the player in the claws and rises to the carrying height
void IThink_BO_PoliceArm::EnterLift() {
    Vector3 target;
    IThink_BO_Player* think = GetPlayerThink(m_target);
    Vector3 position = GetGameObject()->m_frame->modelling.pos;
    if (think != 0) {
        think->SetCaptor(&GetGameObject()->m_handle, 0.0f);
        GameObject* player = GetPlayerFrom(m_target);
        if (player != 0) {
            Matrix frame = player->m_frame->modelling;
            Vector3 attachGoal = GetAttachGoal(LookupPlayer(m_target), m_hookAttach);
            Vector3 placed(frame.pos.x + (position.x - attachGoal.x), frame.pos.y + (position.y - attachGoal.y),
                           frame.pos.z + (position.z - attachGoal.z));
            frame.pos.x = placed.x;
            frame.pos.y = placed.y;
            frame.pos.z = placed.z;
            CleanUpMatrix(&frame);
            RwFrameTransform(player->m_frame, &frame, 0);
        }
    } else {
        GameObject* object = LookupObject(m_target);
        if (object != 0 && object->m_move != 0) {
            Vector3 zero(0.0f, 0.0f, 0.0f);
            static_cast<IMovePhysics*>(object->m_move)->SetAcceleration(&zero);
        }
    }
    Vector3 goal = GetGoal();
    Matrix frame = GetGameObject()->m_frame->modelling;
    MatrixInvert(&frame);
    m_offset = position - goal;
    RotateVector(&frame, &m_offset);
    IMoveFly* mover = GetMover();
    target = position;
    if (HasTarget()) {
        target.y = m_carryHeight;
    } else {
        target.y = 100.0f;
    }
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    mover->SetTarget(&target);
    mover->SetTopSpeed(m_liftSpeed);
}

// 0x802294E0
void IThink_BO_PoliceArm::UpdateLift() {
    IMoveFly* mover = GetMover();
    if (mover != 0) {
        GameObject* player = GetPlayerFrom(m_target);
        if (player == 0) {
            CheckGone();
        } else if (!mover->HasFlags(MOVE_STATE_TO_TARGET)) {
            SetState(STATE_CARRY);
        }
    }
}

// 0x802295AC
// Takes a place in the containment pen and flies to above it
void IThink_BO_PoliceArm::EnterCarry() {
    BOPlayer* player = GetPlayerFrom(m_target);
    IMoveFly* mover = GetMover();
    if (mover != 0) {
        if (!m_hasDropPoint) {
            Vector3 place = player->GetThink()->TakeContainmentPlace();
            const RwV3d& myPosition = GetGameObject()->m_frame->modelling.pos;
            const RwV3d& theirPosition = player->m_frame->modelling.pos;
            float distance = FlatDistance(theirPosition, myPosition);
            place.z -= distance;
            m_dropPoint = place;
            m_hasDropPoint = true;
        }
        float x = m_dropPoint.x;
        float y = m_dropPoint.y;
        float z = m_dropPoint.z;
        Vector3 above(x, y, z);
        above.y = m_carryHeight;
        mover->SetFlags(MOVE_STATE_TO_TARGET);
        mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        mover->SetTarget(&above);
        mover->SetTopSpeed(m_carrySpeed);
        player->GetThink()->SetWallCollision(false);
    }
}

// 0x80229824
// Turns to face +z on the way there
void IThink_BO_PoliceArm::UpdateCarry(float a_dt) {
    GameObject* player = GetPlayerFrom(m_target);
    if (player != 0) {
        IMoveFly* mover = GetMover();
        Matrix frame = GetGameObject()->m_frame->modelling;
        Vector3 forward(0.0f, 0.0f, 1.0f);
        bool isFacing = TurnTowardsAboutY(&frame, &forward, 0.5f * (3.1415927f * a_dt));
        RwMatrixOptimize(&frame, 0);
        PlaceObject(GetGameObject(), &frame);
        if (isFacing && !mover->HasFlags(MOVE_STATE_TO_TARGET)) {
            SetState(STATE_DROP);
        }
    }
}

// 0x802299EC
void IThink_BO_PoliceArm::EnterDrop() {
    GetMover()->SetSpeed(0.0f);
}

// 0x80229A24
// Lowers to height 3 over the place and lets go
void IThink_BO_PoliceArm::UpdateDrop(float a_dt) {
    if (IsPlayerHandle(m_target)) {
        BOPlayer* player = GetPlayerFrom(m_target);
        if (!m_hasDropPoint) {
            Vector3 place = player->GetThink()->TakeContainmentPlace();
            const RwV3d& myPosition = GetGameObject()->m_frame->modelling.pos;
            const RwV3d& theirPosition = player->m_frame->modelling.pos;
            float distance = FlatDistance(theirPosition, myPosition);
            place.z -= distance;
            m_dropPoint = place;
            m_hasDropPoint = true;
        }
        bool isThere = false;
        const RwV3d& position = GetGameObject()->m_frame->modelling.pos;
        float y = position.y;
        Vector3 delta(m_dropPoint.x - position.x, 3.0f - y, m_dropPoint.z - position.z);
        float fall = -m_dropSpeed * a_dt;
        if (delta.y < fall) {
            delta.y = fall;
        } else if (FlatLength(delta) < 0.01f) {
            isThere = true;
        }
        MoveAvoidingWalls(delta);
        if (y <= 3.0f || isThere) {
            m_hasDropped = true;
            SetState(STATE_LEAVE);
            ReleaseTarget();
        }
    }
}

// 0x80229E84
void IThink_BO_PoliceArm::EnterLeave() {
    IMoveFly* mover = GetMover();
    Vector3* goal = mover->GetTarget();
    Vector3 away(*goal);
    away.y = 100.0f;
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    mover->SetTarget(&away);
    mover->SetTopSpeed(m_leaveSpeed);
    mover->SetAcceleration(m_acceleration);
    m_hasCaught = false;
}

// 0x80229F58
// Opens the claws again as it goes
void IThink_BO_PoliceArm::UpdateLeave(float a_dt) {
    if (m_clawAngle < 0.5235988f) {
        MoveTowards(&m_clawAngle, 0.5235988f, 3.1415927f * a_dt);
        SetClawAngle(m_clawAngle);
    }
    CheckGone();
}

// 0x80229FBC
// Destroys itself once it has arrived, or neither it nor what it holds is drawn any more
void IThink_BO_PoliceArm::CheckGone() {
    IMove* mover = GetGameObject()->m_move;
    if (mover == 0 || GetGameObject()->m_render == 0) {
        return;
    }
    bool isThere = !mover->HasFlags(MOVE_STATE_TO_TARGET);
    bool isDrawn = IsDrawn(GetGameObject());
    if (GetPlayerFrom(m_target) == 0) {
        GameObject* object = LookupObject(m_target);
        if (object != 0 && object->m_render != 0 && IsDrawn(object)) {
            isDrawn = true;
        }
    }
    if (isThere || !isDrawn) {
        SetState(STATE_DONE);
        QueueDestroy();
    }
}

// 0x8022A138
void IThink_BO_PoliceArm::QueueDestroy() {
    World* world = GetGameObject()->m_world;
    GameObjectHandle handle(GetGameObject());
    if (world->m_destroyQueue.Find(handle) == -1) {
        world->m_destroyQueue.Add(handle);
    }
}

// 0x8022A1FC
void BindBOPoliceArmLib(gmMachine* a_machine) {
}
