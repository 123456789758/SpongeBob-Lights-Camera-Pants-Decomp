// Goo-ladiators: the hook's think part. It waits, comes down over its target (a rider or a
// pinball), lifts it, carries a rider back to where it started, sets it down and leaves.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/objects/IMoveFly.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Line.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.h"
#include "game/minigames/boatingschool/gooladiators/GLPlayer.h"
#include "game/minigames/boatingschool/gooladiators/GLLine.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Player.h"
#include "game/minigames/boatingschool/gooladiators/GL_Util.h"
#include "game/effects/FxP2P.h"
#include "game/util/MotionUtil.h"
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/math/Origin.h"
#include "engine/sound/SoundManager.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include <stdlib.h>

// RenderWare
extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);

// FxP2P.cpp: whether drawing sets the render states (0 every time, -1 this time only)
extern signed char g_p2pStateFlag;

inline Vector3::Vector3() {}

// a_vector as RenderWare's vector
static inline const RwV3d* AsRwV3d(const Vector3& a_vector) {
    return reinterpret_cast<const RwV3d*>(&a_vector);
}

// The target as a rider, NULL if it isn't one. The cast to GLLine (not what the object is) puts that
// class's weak GetType in this file, where the original has it.
static inline GLPlayer* GetRiderOf(const GameObjectHandle& a_handle) {
    GameObject* object = GetObjectCopy(a_handle);
#if AVOID_UB
    if (object != 0 && object->GetType() == GOT_GL_PLAYER)
#else
    if (object != 0 && static_cast<GLLine*>(object)->GetType() == GOT_GL_PLAYER)
#endif
    {
        return static_cast<GLPlayer*>(object);
    }
    return 0;
}

inline void IThink_GL_Line::StopSound() {
    if (m_sound != 0) {
        m_sound->SetCallback(0, 0);
        m_sound->Stop(0.0f, false);
        m_sound = 0;
    }
}

// 0x8014DEFC
IThink_GL_Line::IThink_GL_Line() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_hookTip.m_value = 0;
    m_target.m_value = 0;
    m_state = GL_LINE_DONE;
    m_waitTime = 0.0f;
    m_reachSpeed = 0.0f;
    m_leaveSpeed = 0.0f;
    m_lowerSpeed = 0.0f;
    m_lowerAcceleration = 7.0f;
    m_liftSpeed = 0.0f;
    m_carrySpeed = 0.0f;
    m_leaveAcceleration = 0.0f;
    m_carryHeight = 0.0f;
    m_waitElapsed = 0.0f;
    m_carryOffset = Vector3(0.0f, 0.0f, 0.0f);
    unk30 = "";
    unk34 = false;
    m_isStateNew = false;
    m_minLeaveHeight = -3.4028235e38f;
    m_sound = 0;
    switch (rand() % 3) {
    case 0:
        m_downSound = "hook_down01";
        break;
    case 1:
        m_downSound = "hook_down02";
        break;
    case 2:
    default:
        m_downSound = "hook_down03";
        break;
    }
    switch (rand() % 3) {
    case 0:
        m_upSound = "hook_up01";
        break;
    case 1:
        m_upSound = "hook_up02";
        break;
    case 2:
    default:
        m_upSound = "hook_up03";
        break;
    }
}

// 0x8014E0CC
IThink_GL_Line::~IThink_GL_Line() {
}

// 0x8014E144
IThink_GL_Line* CreateIThink_GL_Line(GameObject* a_object, GLLineData* a_data) {
    IThink_GL_Line* line = (IThink_GL_Line*)MemAlloc(sizeof(IThink_GL_Line), 0);
    new (line) IThink_GL_Line;
    line->SetOwner(a_object);
    line->m_waitTime = a_data->m_waitTime;
    line->m_reachSpeed = a_data->m_reachSpeed;
    line->m_leaveSpeed = a_data->m_leaveSpeed;
    line->m_lowerSpeed = a_data->m_lowerSpeed;
    line->m_lowerAcceleration = a_data->m_lowerAcceleration;
    line->m_liftSpeed = a_data->m_liftSpeed;
    line->m_carrySpeed = a_data->m_carrySpeed;
    line->m_carryHeight = a_data->m_carryHeight;
    BindGLLineLib(g_scriptMachine);
    return line;
}

// 0x8014E1FC
void IThink_GL_Line::Release() {
    this->~IThink_GL_Line();
    MemFree(this);
}

// 0x8014E240
void IThink_GL_Line::Update(float a_dt) {
    if (GetTarget() == 0) {
        SetState(GL_LINE_LEAVING);
    }
    switch (m_state) {
    case GL_LINE_DONE:
        break;
    case GL_LINE_WAITING:
        StepWaiting(a_dt);
        break;
    case GL_LINE_REACHING:
        StepReaching();
        break;
    case GL_LINE_LIFTING:
        StepLifting();
        break;
    case GL_LINE_CARRYING:
        StepCarrying();
        break;
    case GL_LINE_LOWERING:
        StepLowering();
        break;
    case GL_LINE_LEAVING:
        StepLeaving();
        break;
    }
    bool isCarrying = false;
    IThink_GL_Player* rider = GetTargetRiderPart();
    if (rider != 0 && rider->m_hook == GetOwnerObject()->m_handle) {
        isCarrying = true;
    } else if (m_state == GL_LINE_LIFTING) {
        isCarrying = true;
    }
    if (isCarrying) {
        Vector3 position = PositionOf(GetOwnerObject());
        Vector3 grabPoint = GetGrabPoint();
        Vector3 delta = position - grabPoint - m_carryOffset;
        MoveTarget(&delta);
    }
    m_isStateNew = false;
    switch (m_state) {
    case GL_LINE_LOWERING:
    case GL_LINE_REACHING:
        m_sound = PlaySoundOnObject(GetOwnerObject(), m_sound, m_downSound);
        if (m_sound != 0) {
            m_sound->SetCallback(ClearSoundCallback, &m_sound);
        }
        break;
    case GL_LINE_LIFTING:
    case GL_LINE_CARRYING:
    case GL_LINE_LEAVING:
        m_sound = PlaySoundOnObject(GetOwnerObject(), m_sound, m_upSound);
        if (m_sound != 0) {
            m_sound->SetCallback(ClearSoundCallback, &m_sound);
        }
        break;
    default:
        StopSound();
        break;
    }
}

// 0x8014E4B8
Vector3 IThink_GL_Line::GetHoldPosition(bool a_isRelative) const {
    GameObject* target = GL_GetObject(m_target);
    if (target == 0) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }
    Vector3 position(0.0f, 0.0f, 0.0f);
    IHierarchy* hierarchy = target->GetOrCreateHierarchy();
    if (hierarchy != 0) {
        int bone = hierarchy->FindBoneId(static_cast<GLPlayer*>(target)->m_hookBoneName);
        if (bone >= 0 && target->m_animate != 0) {
            position = target->m_animate->GetBonePosition(bone, false);
        } else {
            position = PositionOf(target);
        }
    }
    if (a_isRelative) {
        Vector3 offset = GetHookTipOffset();
        position -= offset;
    }
    return position;
}

// 0x8014E638
void GL_DrawLineBeam(IRender* a_render) {
    GameObject* object = a_render->IComponent::m_owner;
    FxP2P* beam = static_cast<GLLine*>(object)->m_beam;
    g_p2pStateFlag = -1;
    Vector3 start = PositionOf(object);
    beam->SetStart(AsRwV3d(start));
    const Vector3& end = GL_GetPointOnViewPlane(start);
    beam->SetEnd(AsRwV3d(end));
    beam->Update(0.01f);
    beam->Draw();
    g_p2pStateFlag = 0;
}

// 0x8014E6E0
bool IThink_GL_Line::Activate() {
    GameObject* object = GetOwnerObject();
    m_hookTip = object->GetOrCreateHierarchy()->GetFirstChild()->GetOwner()->m_handle;
    object->m_move->AddScriptFlags(MOVE_OPT_NO_FACING);
    m_leaveAcceleration = static_cast<IMoveFly*>(object->m_move)->GetAcceleration();
    return true;
}

// 0x8014E76C
void IThink_GL_Line::Deactivate() {
}

// 0x8014E770
void IThink_GL_Line::OnPause() {
    StopSound();
}

// 0x8014E7C8
// The tip object's position in the hook (its frame's, not in the world)
Vector3 IThink_GL_Line::GetHookTipOffset() const {
    GameObject* tip = GetObject(m_hookTip);
    if (tip != 0) {
        Vector3 offset(tip->m_frame->modelling.pos);
        return offset;
    }
    return g_origin;
}

// 0x8014E844
GLPlayer* IThink_GL_Line::GetTargetRider() const {
    if (m_target.m_value == 0) {
        return 0;
    }
    return GetRiderOf(m_target);
}

// 0x8014E8E0
GameObject* IThink_GL_Line::GetTarget() const {
    if (m_target.m_value == 0) {
        return 0;
    }
    return GetObject(m_target);
}

// 0x8014E92C
IThink_GL_Player* IThink_GL_Line::GetTargetRiderPart() {
    GameObject* rider = GetTargetRider();
    if (rider == 0) {
        return 0;
    }
    return GL_GetRiderPart(rider);
}

// GetTargetRiderPart() as one expression, the form SetState() needs to match
inline IThink_GL_Player* IThink_GL_Line::FindTargetRiderPart() {
    GLPlayer* rider = GetTargetRider();
    return rider != 0 ? GL_GetRiderPart(rider) : 0;
}

// 0x8014E9DC
void IThink_GL_Line::SetTarget(const GameObjectHandle* a_target) {
    m_target = *a_target;
    if (GetOwnerObject()->m_render != 0) {
        GetOwnerObject()->m_render->Enable(false);
    }
    SetState(GL_LINE_WAITING);
}

// 0x8014EA28
void IThink_GL_Line::SetState(int a_state) {
    m_isStateNew = true;
    int oldState = m_state;
    if (oldState != a_state) {
        m_state = a_state;
        switch (oldState) {
        case GL_LINE_LOWERING: {
            IThink_GL_Player* rider = FindTargetRiderPart();
            if (rider != 0) {
                rider->SetHook(0, m_lowerSpeed);
            }
            break;
        }
        }
        switch (a_state) {
        case GL_LINE_WAITING:
            StepWaiting(0.0f);
            break;
        case GL_LINE_LIFTING:
            EnterLifting();
            break;
        case GL_LINE_CARRYING:
            EnterCarrying();
            break;
        case GL_LINE_LOWERING:
            EnterLowering();
            break;
        case GL_LINE_LEAVING:
            EnterLeaving();
            break;
        }
    }
}

// 0x8014EB98
void IThink_GL_Line::MoveTarget(const Vector3* a_delta) {
    if (GetTargetRider() != 0) {
        GLPlayer* rider = GetTargetRider();
        IMoveBiPed* mover = rider != 0 ? static_cast<IMoveBiPed*>(rider->m_move) : 0;
        if (mover != 0) {
            mover->MoveBy(a_delta, 0);
        }
    } else {
        GameObject* target = GetTarget();
        if (target != 0 && target->m_world != 0 && target->m_zones[0] != 0) {
            Matrix matrix = target->m_frame->modelling;
            Vector3 position(matrix.pos.x + a_delta->x, matrix.pos.y + a_delta->y, matrix.pos.z + a_delta->z);
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            target->m_world->MoveObject(target, target->m_zones[0], &matrix);
        }
    }
}

// 0x8014EE30
// After the wait it appears above its target and shows itself
void IThink_GL_Line::StepWaiting(float a_dt) {
    if (m_waitElapsed < m_waitTime) {
        m_waitElapsed += a_dt;
        return;
    }
    IRenderSphere sphere;
    if (GetOwnerObject()->m_render->GetBoundingSphere(&sphere)) {
        Vector3 grabPoint = GetGrabPoint();
        Vector3 onViewPlane = GL_GetPointOnViewPlane(grabPoint);
        Matrix matrix = GetOwnerObject()->GetMatrix();
        Vector3 position = onViewPlane;
        position.y += 2.0f * sphere.m_radius;
        matrix.pos.x = position.x;
        matrix.pos.y = position.y;
        matrix.pos.z = position.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(GetOwnerObject()->m_frame, &matrix, 0);
        if (GetOwnerObject()->m_render != 0) {
            GetOwnerObject()->m_render->Enable(true);
        }
        SetState(GL_LINE_REACHING);
    }
}

// 0x8014F014
// A rider's hook bone; else the top part of the target's collision box
Vector3 IThink_GL_Line::GetGrabPoint() const {
    if (GetTargetRider() != 0) {
        return GetHoldPosition(true);
    }
    GameObject* target = GetTarget();
    Vector3 grabPoint(0.0f, 0.0f, 0.0f);
    if (target != 0 && target->m_collide != 0 && target->m_collide->m_object != 0) {
        CollisionObject* box = target->m_collide->m_object;
        grabPoint = box->m_center;
        grabPoint.y += 0.8f * box->m_extent.y;
    }
    return grabPoint;
}

// 0x8014F178
void IThink_GL_Line::StepReaching() {
    if (GetTargetRider() != 0) {
        StepReachingRider();
        return;
    }
    if (GetTarget() == 0 || GetOwnerObject()->m_move == 0 ||
        static_cast<IMoveFly*>(GetOwnerObject()->m_move)->GetType() != 5) {
        return;
    }
    IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
    if (mover != 0) {
        if (m_isStateNew) {
            Vector3 goal = GetGrabPoint();
            float speed = m_reachSpeed;
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
            mover->SetTarget(&goal);
            mover->SetTopSpeed(speed);
            return;
        }
        if (mover->GetFlags() != MOVE_STATE_TO_TARGET) {
            SetState(GL_LINE_LIFTING);
        }
    }
}

// 0x8014F38C
// Like StepReaching, and has the rider hang from the hook once the line is nearly down
void IThink_GL_Line::StepReachingRider() {
    if (GetOwnerObject()->m_move == 0 || GetOwnerObject()->m_move->GetType() != 5) {
        return;
    }
    IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
    if (mover == 0) {
        return;
    }
    Vector3 position = PositionOf(GetOwnerObject());
    float goalHeight = mover->GetTarget()->y;
    if (mover->GetFlags() == MOVE_STATE_TO_TARGET && position.y - goalHeight < 1.0f) {
        GameObject* rider = GL_GetObject(m_target);
        if (rider != 0) {
            GL_GetRiderPart(rider)->SetState(GL_RIDER_HOOKED, false);
        }
    }
    if (!mover->HasFlags(MOVE_STATE_TO_TARGET)) {
        Vector3 goal = GetHoldPosition(true);
        float speed = m_reachSpeed;
        if (position.y - goal.y > 1.0f) {
            goal.y += 0.5f;
        } else {
            speed = 5.0f;
        }
        if (IsNear(goal, position, 0.05f) || position.y < goal.y) {
            SetState(GL_LINE_LIFTING);
            return;
        }
        mover->SetFlags(MOVE_STATE_TO_TARGET);
        mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        mover->SetTarget(&goal);
        mover->SetTopSpeed(speed);
    }
}

// 0x8014F648
// Puts the target on the hook, stops it, and goes up
void IThink_GL_Line::EnterLifting() {
    IThink_GL_Player* riderPart = FindTargetRiderPart();
    RwMatrixTag* hookMatrix = &GetOwnerObject()->m_frame->modelling;
    float hookX = hookMatrix->pos.x;
    float hookY = hookMatrix->pos.y;
    float hookZ = hookMatrix->pos.z;
    if (riderPart != 0) {
        riderPart->SetHook(&GetOwnerObject()->m_handle, 0.0f);
        GameObject* rider = GetTargetRider();
        if (rider != 0) {
            Matrix matrix = rider->m_frame->modelling;
            Vector3 hold = GetHoldPosition(true);
            Vector3 position(matrix.pos.x + (hookX - hold.x), matrix.pos.y + (hookY - hold.y),
                             matrix.pos.z + (hookZ - hold.z));
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            RwMatrixOptimize(&matrix, 0);
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(rider->m_frame, &matrix, 0);
        }
    } else {
        GameObject* target = GetTarget();
        if (target != 0) {
            IMovePhysics* mover = static_cast<IMovePhysics*>(target->m_move);
            if (mover != 0) {
                mover->SetAcceleration(&g_origin);
                mover->SetVelocity(0.0f, &g_origin);
            }
        }
    }
    Vector3 grabPoint = GetGrabPoint();
    m_carryOffset = Vector3(hookX - grabPoint.x, hookY - grabPoint.y, hookZ - grabPoint.z);
    IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
    if (mover != 0) {
        Vector3 goal = *mover->GetTarget();
        if (HasRider()) {
            goal.y = m_carryHeight;
        } else {
            goal.y = 100.0f;  // out of sight
        }
        mover->SetFlags(MOVE_STATE_TO_TARGET);
        mover->SetTarget(&goal);
        mover->SetTopSpeed(m_liftSpeed);
    }
}

// 0x8014FAC8
void IThink_GL_Line::StepLifting() {
    IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
    if (mover != 0) {
        if (GetTargetRider() == 0) {
            FinishWhenOutOfSight();
            return;
        }
        if (!mover->HasFlags(MOVE_STATE_TO_TARGET)) {
            SetState(GL_LINE_CARRYING);
        }
    }
}

// 0x8014FBC4
void IThink_GL_Line::EnterCarrying() {
    GLPlayer* rider = GetTargetRider();
    if (rider != 0) {
        IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
        if (mover != 0) {
            Vector3 goal = rider->m_startPosition;
            goal.y = m_carryHeight;
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
            mover->SetTarget(&goal);
            mover->SetTopSpeed(m_carrySpeed);
        }
    }
}

// 0x8014FD08
void IThink_GL_Line::StepCarrying() {
    if (GetTargetRider() != 0) {
        IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
        if (mover != 0 && !mover->HasFlags(MOVE_STATE_TO_TARGET)) {
            SetState(GL_LINE_LOWERING);
        }
    }
}

// 0x8014FDEC
void IThink_GL_Line::EnterLowering() {
    GLPlayer* rider = GetTargetRider();
    if (rider != 0) {
        IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
        if (mover != 0) {
            Vector3 goal = rider->m_startPosition;
            goal.y += rider->m_dropHeight;
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->SetTarget(&goal);
            mover->SetAcceleration(m_lowerAcceleration);
            mover->SetTopSpeed(m_lowerSpeed);
        }
    }
}

// 0x8014FF34
void IThink_GL_Line::StepLowering() {
    if (GetTargetRider() != 0) {
        IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
        if (mover != 0 && !mover->HasFlags(MOVE_STATE_TO_TARGET)) {
            SetState(GL_LINE_LEAVING);
        }
    }
}

// 0x80150018
void IThink_GL_Line::EnterLeaving() {
    IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
    Vector3 goal = *mover->GetTarget();
    goal.y = 100.0f;
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    mover->SetTarget(&goal);
    mover->SetTopSpeed(m_leaveSpeed);
    mover->SetAcceleration(m_leaveAcceleration);
}

// 0x801500E4
void IThink_GL_Line::StepLeaving() {
    FinishWhenOutOfSight();
}

// 0x80150104
void IThink_GL_Line::FinishWhenOutOfSight() {
    IMoveFly* mover = static_cast<IMoveFly*>(GetOwnerObject()->m_move);
    if (mover == 0 || GetOwnerObject()->m_render == 0) {
        return;
    }
    bool isStopped = !mover->HasFlags(MOVE_STATE_TO_TARGET);
    GameObject* owner = GetOwnerObject();
    bool isSeen = owner->m_render->m_drawnFrame == owner->m_world->m_drawFrame;
    if (owner->m_frame->modelling.pos.y < m_minLeaveHeight) {
        isSeen = true;
    }
    if (GetTargetRider() == 0) {
        GameObject* target = GetTarget();
        if (target != 0 && target->m_render != 0 &&
            target->m_render->m_drawnFrame == target->m_world->m_drawFrame) {
            isSeen = true;
        }
    }
    if (isStopped || !isSeen) {
        SetState(GL_LINE_DONE);
        QueueDestroy();
    }
}

// 0x801502D0
void IThink_GL_Line::QueueDestroy() {
    GameObject* owner = GetOwnerObject();
    GameObject* target = m_target.m_value == 0 ? 0 : GetObject(m_target);
    GLPlayer* rider = GetTargetRider();
    if (rider == 0 && target != 0) {
        World* world = owner->m_world;
        GameObjectHandle handle(target);
        if (world->m_destroyQueue.Find(handle) == (unsigned int)-1) {
            world->m_destroyQueue.Add(handle);
        }
    }
    World* world = owner->m_world;
    GameObjectHandle handle(owner);
    if (world->m_destroyQueue.Find(handle) == (unsigned int)-1) {
        world->m_destroyQueue.Add(handle);
    }
}

// 0x80150510
void BindGLLineLib(gmMachine* a_machine) {
}
