// Breakin' Out: the springpads' think part. A springpad goes to one of the manager's hot spots,
// plays its run animations by how it moves and bounces the inmates over the wall. Scripts could move
// it on with BOShuffleLocation.
// The file name and the names are made up; the gmf function is named after its script function.

#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "game/system/CallScriptFunction.h"
#include "game/system/SBZone.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/animation/AnimClip.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include <math.h>
#include <new>
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/jail/breakinout/IThink_BO_Watchlight.h"
#include "game/minigames/jail/breakinout/BO_VectorUtil.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/macros.h"
#include "engine/math/FlatDistance.h"

inline Vector3::Vector3() {}

class gmMachine;

void BindBOSpringpadLib(gmMachine* a_machine);
void BO_OnSpringpadAnimEvent();

// A rotation about the vertical
static inline void SetRotationY(Matrix* a_matrix, float a_angle) {
    a_matrix->flags = 0;
    a_matrix->right.x = 1.0f;
    a_matrix->up.x = 0.0f;
    a_matrix->at.x = 0.0f;
    a_matrix->pos.x = 0.0f;
    a_matrix->right.y = 0.0f;
    a_matrix->up.y = 1.0f;
    a_matrix->at.y = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->right.z = 0.0f;
    a_matrix->up.z = 0.0f;
    a_matrix->at.z = 1.0f;
    a_matrix->pos.z = 0.0f;
    a_matrix->pad3 = a_matrix->pad2 = a_matrix->pad1 = a_matrix->flags = 0;
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix->at.x = sine;
    a_matrix->right.x = cosine;
    a_matrix->at.z = cosine;
    a_matrix->right.z = -sine;
}

// Whether the mover has stopped or is only turning
static inline bool IsStopped(IMove* a_move) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_move);
    return mover->GetFlags() == 0 || mover->GetFlags() == MOVE_STATE_TURN_TO_TARGET;
}

#if FIX_BUGS
// Whether the stuck check is holding the mover still. The mover's next update clears the flag
// that says so, which leaves it looking stopped
static inline bool IsHeld(const BO_StuckCheck& a_check) {
    return a_check.m_isSet && a_check.m_heldTime > 0.5f;
}

#endif
// The inmate's script event for landing on a springpad; the springpad plays its bounce with it
const char* g_BO_springpadBounceEvent = "OnSpringPadBounce";

// 0x8024256C
IThink_BO_Springpad::IThink_BO_Springpad() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_hasRunAnim(false) {
    m_animController.SetBlendTimes(0.25f, 0.25f);
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = BO_SetUpSpringpadAnims;
    m_animController.m_eventCallback =
        reinterpret_cast<void (*)(void*, AnimControllerEntry*, const char*)>(BO_OnSpringpadAnimEvent);
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
    m_stateTime = 0.0f;
    m_busyTime = 0.0f;
    m_runAnimTime = 0.0f;
    m_state = STATE_READY;
    m_safeSpot = 0;
    m_spot = 0;
    m_nextSpot = 0;
    m_shuffleDelay = 0.0f;
    m_turnSide = 0;
    m_isGoingRound = false;
    m_isFarAlongX = false;
    m_isBouncing = false;
    m_isBounceStarted = false;
    m_nearestDistance = 3.4028235e38f;
    m_stuckTime = 0.0f;
}

// 0x8024270C
IThink_BO_Springpad::~IThink_BO_Springpad() {
    BOManager* manager = GetManager();
    if (manager != 0) {
        GameObjectHandle handle = GetGameObject()->m_handle;
        manager->RegisterSpringpad(handle, false);
    }
}

// What a springpad's think part is made from (the rest of its object's data)
struct IThink_BO_SpringpadData : public BOSpringpadData {
    /* 0x7C */ float m_reach;           // how near its middle a trolley has to be
    /* 0x80 */ float m_hideTime;        // how long it stays at a safe spot
    /* 0x84 */ float m_inmateInterval;  // how long it's busy after an inmate
    /* 0x88 */ const char* m_managerName;
};

// 0x802427E0
IThink_BO_Springpad* CreateIThink_BO_Springpad(GameObject* a_owner, ObjectData* a_data) {
    IThink_BO_Springpad* springpad = (IThink_BO_Springpad*)MemAlloc(sizeof(IThink_BO_Springpad), 0);
    new (springpad) IThink_BO_Springpad;
    springpad->SetOwner(a_owner);
    const IThink_BO_SpringpadData* data = static_cast<const IThink_BO_SpringpadData*>(a_data);
    springpad->m_reach = data->m_reach;
    springpad->m_hideTime = data->m_hideTime;
    springpad->m_inmateInterval = data->m_inmateInterval;
    springpad->m_managerName = data->m_managerName;
    BindBOSpringpadLib(g_scriptMachine);
    return springpad;
}

// Frees the manager's spot and forgets it
static inline void LeaveSpot(BOManager* a_manager, Vector3*& a_spot, int a_set) {
    Vector3* spot = a_spot;
    if (spot != 0) {
        a_manager->GetThink()->FreeSpot(spot, a_set);
        a_spot = 0;
    }
}

// 0x80242878
void IThink_BO_Springpad::SetState(int a_state, bool a_force) {
    if (m_state != a_state || a_force) {
        BOManager* manager = GetManager();
        switch (m_state) {
        case STATE_SPOOKED: {
            LeaveSpot(manager, m_safeSpot, IThink_BO_Manager::SPOTS_SAFE);
            break;
        }
        case STATE_READY: {
            LeaveSpot(manager, m_nextSpot, IThink_BO_Manager::SPOTS_HOT);
            break;
        }
        case STATE_MOVING:
            break;
        }
        switch (a_state) {
        case STATE_SPOOKED: {
            CallScriptFunction(GetGameObject(), "OnSpooked");
            LeaveSpot(manager, m_spot, IThink_BO_Manager::SPOTS_HOT);
            break;
        }
        }
        m_turnSide = 0;
        m_stateTime = 0.0f;
        m_state = a_state;
        m_nearestDistance = 3.4028235e38f;
        m_stuckTime = 0.0f;
    }
}

// 0x802429B4
void IThink_BO_Springpad::UpdateMovement(float a_dt) {
    GetManager();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetGameObject()->m_move);
    Vector3 position(GetGameObject()->m_frame->modelling.pos);
    switch (m_state) {
    case STATE_READY:
        UpdateReady(a_dt);
        break;
    case STATE_MOVING:
        UpdateMoving(a_dt);
        break;
    case STATE_SPOOKED:
        if (IsStopped(mover) && m_safeSpot != 0) {
            Vector3 spot = *m_safeSpot;
#if FIX_BUGS
            if ((!m_isGoingRound && !IsHeld(m_stuckCheck) && IsSameVector(*mover->GetTarget(), spot)) ||
                FlatDistance(spot, position) < 0.3f)
#else
            if ((!m_isGoingRound && IsSameVector(*mover->GetTarget(), spot)) ||
                FlatDistance(spot, position) < 0.3f)
#endif
            {
                SetState(STATE_HIDING, false);
            } else {
                mover->SetFlags(MOVE_STATE_TO_TARGET);
                mover->SetTarget(m_safeSpot);
            }
        }
        break;
    case STATE_HIDING:
        if (m_stateTime > m_hideTime) {
            SetState(STATE_MOVING, false);
        }
        break;
    }
    Vector3* spot = m_safeSpot != 0 ? m_safeSpot : m_spot;
    if (spot != 0) {
        m_isFarAlongX = fabsf(spot->x - position.x) > (m_isFarAlongX ? 2.5f : 3.0f);
    } else {
        m_isFarAlongX = false;
    }
    if (m_state != STATE_READY) {
        if (spot != 0 && FlatDistance(*spot, position) > 0.5f && !m_isFarAlongX) {
            m_isGoingRound = BO_UpdateGoRound(GetGameObject(), m_turnSide, &m_goRound, a_dt);
        } else {
            m_isGoingRound = false;
        }
        BO_UpdateStuckCheck(GetGameObject(), &m_stuckCheck, a_dt);
        if (mover->GetFlags() != 0) {
            mover->AddScriptFlags(MOVE_OPT_STOP_AT_TARGET);
        }
    }
    if (mover->GetFlags() != 0) {
        RwMatrixTag& frame = GetGameObject()->m_frame->modelling;
        Vector3* target = mover->GetTarget();
        Vector3 toTarget(target->x - frame.pos.x, 0.0f, target->z - frame.pos.z);
        const RwV3d& forward = GetGameObject()->GetMatrix().at;
        Vector3 direction(forward);
        direction.y = 0.0f;
        Normalize(direction);
        if (!IsZero(toTarget) && !IsZero(direction)) {
            Matrix heading;
            float angle = GetTurnAngle2D(direction.x, direction.z, toTarget.x, toTarget.z);
            SetRotationY(&heading, -angle);
            mover->SetHeadingOffset(&heading);
        }
    }
}

// 0x80243128
// Goes on to the next spot once a script has asked for it (none does)
void IThink_BO_Springpad::UpdateReady(float a_dt) {
    if (m_nextSpot != 0) {
        m_shuffleDelay -= a_dt;
        if (m_shuffleDelay < 0.0f) {
            if (m_spot != 0) {
                IThink_BO_Manager* manager = GetManager()->GetThink();
                manager->FreeSpot(m_spot, IThink_BO_Manager::SPOTS_HOT);
                m_spot = 0;
            }
            Vector3* next = m_spot;
            m_spot = m_nextSpot;
            m_nextSpot = next;
            SetState(STATE_MOVING, false);
            PickTurnSide(m_spot);
        }
    }
}

// 0x802431CC
// Takes a hot spot if it has none, and goes there
void IThink_BO_Springpad::UpdateMoving(float a_dt) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetGameObject()->m_move);
    BOManager* manager = GetManager();
    Vector3 position(GetGameObject()->m_frame->modelling.pos);
    if (m_spot == 0) {
        m_spot = manager->GetThink()->TakeSpot(&position, IThink_BO_Manager::SPOTS_HOT);
        if (m_spot != 0) {
            PickTurnSide(m_spot);
        }
        return;
    }
    if (m_spot == 0) {
        return;
    }
    Vector3 spot = *m_spot;
    float distance = FlatDistance(spot, position);
    bool isThere = distance < 0.5f;
    if (distance < m_nearestDistance - 0.2f) {
        m_nearestDistance = distance;
        m_stuckTime = 0.0f;
    } else {
        m_stuckTime += a_dt;
        if (m_stuckTime > 2.0f && fabsf(spot.x - position.x) < 0.2f && fabsf(spot.z - position.z) < 0.6f) {
            isThere = true;
            if (m_isGoingRound) {
                mover->SetFlags(0);
            }
        }
    }
    if (IsStopped(GetGameObject()->m_move)) {
#if FIX_BUGS
        if ((!m_isGoingRound && !IsHeld(m_stuckCheck) && IsSameVector(*mover->GetTarget(), spot)) || isThere)
#else
        if ((!m_isGoingRound && IsSameVector(*mover->GetTarget(), spot)) || isThere)
#endif
        {
            SetState(STATE_READY, false);
        } else {
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->SetTarget(m_spot);
        }
    }
}

static inline IMove* GetMovePart(GameObject* a_object) {
    return a_object->m_move;
}

static inline IMoveBiPed* AsBiPed(IMove* a_move) {
    return static_cast<IMoveBiPed*>(a_move);
}

// 0x80243530
void IThink_BO_Springpad::UpdateAnimations(float a_dt) {
    IMove* move = GetMovePart(GetGameObject());
    IMoveBiPed* mover = AsBiPed(move);
    IAnimate* animate = GetGameObject()->m_animate;
    m_animController.BeginUpdate(animate);
    bool isRunning = true;
    if (m_isBouncing) {
        if (!StepAnimToEnd(&m_anims[ANIM_BOUNCE], &m_isBounceStarted, 0)) {
            isRunning = false;
        } else {
            m_isBouncing = false;
        }
    }
    if (isRunning) {
        int run = ANIM_RUN_SIDEWAYS;
        Vector3* velocity = mover->GetActualVelocity();
        float x = velocity->x;
        float z = velocity->z;
        float speed = sqrtf(x * x + z * z);
        if (fabsf(z) > fabsf(x) && speed > 0.1f) {
            run = z > 0.0f ? ANIM_RUN_BACKWARD : ANIM_RUN_FORWARD;
        }
        if (!IsRunAnim(run) && (!m_hasRunAnim || m_runAnimTime > 0.5f)) {
            m_runAnim = run;
            m_hasRunAnim = true;
            m_runAnimTime = 0.0f;
        }
        m_runAnimTime += a_dt;
        run = m_runAnim;
        if ((move->GetFlags() & MOVE_STATE_STOP_TO_TURN) != 0) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
        } else {
            AnimControllerEntry* entry = &m_anims[run];
            if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], entry)) {
                if (speed > 0.001f) {
                    entry->m_weight = 1.0f;
                    m_anims[ANIM_IDLE].m_weight = -1.0f;
                    animate->SetMotionSpeed(speed, BONE_SET_WALK);
                }
            } else if (m_animController.BlendBySpeed(speed, entry, 0)) {
                animate->SetMotionSpeed(speed, BONE_SET_WALK);
            }
        }
    }
    m_animController.EndUpdate();
}

// 0x80243858
void IThink_BO_Springpad::PickTurnSide(const Vector3* a_spot) {
    m_turnSide = a_spot->z < GetGameObject()->m_frame->modelling.pos.z ? 1 : 2;
}

// 0x80243884
BOManager* IThink_BO_Springpad::GetManager() {
    if (m_manager.m_value == 0) {
        GameObject* object = g_world->FindObject(m_managerName);
        if (object != 0) {
            m_manager = object->m_handle;
        } else {
            return 0;
        }
    }
    return Deref<BOManager>(m_manager);
}

// 0x80243928
void IThink_BO_Springpad::Release() {
    this->~IThink_BO_Springpad();
    MemFree(this);
}

// 0x8024396C
void IThink_BO_Springpad::Update(float a_dt) {
    if (m_busyTime > 0.0f) {
        m_busyTime -= a_dt;
    }
    m_stateTime += a_dt;
    UpdateMovement(a_dt);
    UpdateAnimations(a_dt);
}

// 0x802439E4
// It joins the manager's list and sets off for a hot spot
bool IThink_BO_Springpad::Activate() {
    if (GetGameObject() != 0 && GetGameObject()->m_animate != 0) {
        GetGameObject()->m_animate->m_controller = &m_animController;
    }
    BOManager* manager = GetManager();
    if (manager != 0) {
        GameObjectHandle handle = GetGameObject()->m_handle;
        manager->RegisterSpringpad(handle, true);
    }
    SetState(STATE_MOVING, true);
    return true;
}

// 0x80243ADC
// Empty, so a light never frightens a springpad
void IThink_BO_Springpad::OnLit(IThink_BO_Watchlight* a_light) {
}

// 0x80243AE0
bool IThink_BO_Springpad::IsReady() {
    return m_state == STATE_READY && m_busyTime <= 0.0f;
}

// 0x80243B10
void IThink_BO_Springpad::SetBusy(float a_time) {
    float busyTime = m_inmateInterval + a_time;
    m_busyTime = m_busyTime > busyTime ? m_busyTime : busyTime;
}

// 0x80243B34
void BO_SetUpSpringpadAnims(void* a_part) {
    IThink_BO_Springpad* springpad = static_cast<IThink_BO_Springpad*>(a_part);
    springpad->m_anims[IThink_BO_Springpad::ANIM_IDLE].m_flags = ANIM_CYCLE;
    springpad->m_anims[IThink_BO_Springpad::ANIM_IDLE].m_name = "Idle";
    springpad->m_anims[IThink_BO_Springpad::ANIM_RUN_SIDEWAYS].m_flags = ANIM_CYCLE;
    springpad->m_anims[IThink_BO_Springpad::ANIM_RUN_SIDEWAYS].m_name = "RunSideways";
    springpad->m_anims[IThink_BO_Springpad::ANIM_RUN_FORWARD].m_flags = ANIM_CYCLE;
    springpad->m_anims[IThink_BO_Springpad::ANIM_RUN_FORWARD].m_name = "RunForward";
    springpad->m_anims[IThink_BO_Springpad::ANIM_RUN_BACKWARD].m_flags = ANIM_CYCLE;
    springpad->m_anims[IThink_BO_Springpad::ANIM_RUN_BACKWARD].m_name = "RunBackward";
    springpad->m_anims[IThink_BO_Springpad::ANIM_BOUNCE].m_flags = ANIM_BLEND_OUT_AFTER;
    springpad->m_anims[IThink_BO_Springpad::ANIM_BOUNCE].m_blendOutTime = 0.25f;
    springpad->m_anims[IThink_BO_Springpad::ANIM_BOUNCE].m_name = "Bounce";
}

// 0x80243BF0
bool IThink_BO_Springpad::IsInReach(const Vector3* a_position) {
    RwMatrixTag& frame = GetGameObject()->m_frame->modelling;
    float z = frame.pos.z;
    float x = frame.pos.x;
    z -= a_position->z;
    x -= a_position->x;
    return x * x + z * z <= m_reach * m_reach;
}

// 0x80243C34
void IThink_BO_Springpad::PlayBounce() {
    m_isBouncing = true;
    m_isBounceStarted = false;
}

// 0x80243C48
void IThink_BO_Springpad::SetUpMover() {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetGameObject()->m_move);
    mover->SetTurnSpeed(0.0f);
    mover->SetHardBrakeSpeed(-1.0f);
}

// The think part of the object if it's a springpad, or NULL
static inline IThink_BO_Springpad* GetSpringpadThink(GameObject* a_object) {
    if (a_object != 0 && a_object->GetType() == GOT_BO_SPRINGPAD) {
        return static_cast<IThink_BO_Springpad*>(a_object->m_think);
    }
    return 0;
}

// Takes a hot spot to go to after a_delay (false if it isn't ready or has one already)
static inline bool BeginShuffle(IThink_BO_Springpad* a_springpad, float a_delay) {
    if (a_springpad->m_nextSpot != 0) {
        return false;
    }
    if (a_springpad->m_state != IThink_BO_Springpad::STATE_READY || a_springpad->m_spot == 0) {
        return false;
    }
    BOManager* manager = a_springpad->GetManager();
    Vector3 position = a_springpad->GetGameObject()->m_frame->modelling.pos;
    a_springpad->m_nextSpot = manager->GetThink()->TakeSpot(&position, IThink_BO_Manager::SPOTS_HOT);
    if (a_springpad->m_nextSpot == 0) {
        return false;
    }
    a_springpad->m_shuffleDelay = a_delay;
    return true;
}

// Named after its script function (real); the gmf prefix is made up. No script calls it.
// 0x80243CA4
int gmfBOShuffleLocation(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    IThink_BO_Springpad* springpad = GetSpringpadThink(object);
    if (springpad == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(delay, 0);
    a_thread->PushInt(BeginShuffle(springpad, delay));
    return GM_OK;
}

static gmFunctionEntry s_BO_SpringpadLib[] = {
    { "BOShuffleLocation", gmfBOShuffleLocation },
};

// 0x80243EEC
void BindBOSpringpadLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_BO_SpringpadLib, ARRAY_SIZE(s_BO_SpringpadLib));
}

// The animation event callback: does nothing
// 0x80243F18
void BO_OnSpringpadAnimEvent() {
}
