// Order Up: The customer: walks the waypoints to a free table, sits, waits to order and for the food
// (dozing off if it takes long), eats and leaves, telling its object's script.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions; the other names are made up; unknown things keep their address names.
#include "game/minigames/krustykrab/orderup/IThink_FF_Customer.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_Manager.h"
#include "game/UnlockIds.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/WaypointGraph.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

inline IThink_FF_Customer::IThink_FF_Customer() {
    m_state = STATE_WAIT_FOR_MANAGER;
    m_pendingState = STATE_IDLE;
    m_table = -1;
    m_eatingTime = 10.0f;
    m_tray = 0;
    m_waitTimer = 0.0f;
#if AVOID_UB
    m_waypoint = -1;
#endif
}

extern gmFunctionEntry s_FF_CustomerLib[5];

// 0x80172180
IThink_FF_Customer::~IThink_FF_Customer() {
}

// 0x80172204
IThink_FF_Customer* CreateIThink_FF_Customer(GameObject* a_object, ObjectData* a_data) {
    IThink_FF_Customer* customer = (IThink_FF_Customer*)MemAlloc(sizeof(IThink_FF_Customer), 0);
    new (customer) IThink_FF_Customer;
    IThink_FF_CustomerData* data = static_cast<IThink_FF_CustomerData*>(a_data);
    customer->SetOwner(a_object);
    customer->SetUpFromData(data);
    customer->m_managerName = data->m_managerName;
    for (int i = 0; i < ARRAY_SIZE(customer->m_seats); i++) {
        customer->m_seats[i] = new FF_Place(data->m_seatNames[i]);
    }
    customer->m_exitWaypointName = data->m_exitWaypointName;
    customer->unk3AC = data->unkD8;
    customer->m_sleepyTime = data->m_sleepyTime;
    BindFFCustomerLib(g_scriptMachine);
    return customer;
}

// 0x80172390
void IThink_FF_Customer::SetUpFromData(IThink_FF_CustomerData* a_data) {
    SetUpAnimations();
    if (GetPlayerObject()->m_move != 0 && GetPlayerObject()->m_move->GetType() == 3) {
        GetPlayerObject()->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED);
        m_topSpeed = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move)->GetTopSpeed();
        static_cast<IMoveBiPed*>(GetPlayerObject()->m_move)->SetTopSpeed(0.0f);
    }
    memcpy(&m_animSetName, &a_data->m_animSetName, sizeof(m_animSetName));
    m_soundPrefix = a_data->m_soundPrefix;
    m_steer.m_probeRange = a_data->m_probeRange;
    m_steer.m_probeRadius = a_data->m_probeRadius;
}

// 0x80172470
void IThink_FF_Customer::Release() {
    for (int i = 0; i < ARRAY_SIZE(m_seats); i++) {
        delete m_seats[i];
    }
    this->~IThink_FF_Customer();
    MemFree(this);
}

// 0x801724E8
bool IThink_FF_Customer::Activate() {
    bool result = IThinkPlayer::Activate();
    for (int i = 0; i < ARRAY_SIZE(m_seats); i++) {
        FF_FindPlace(m_seats[i]);
    }
    return result;
}

// 0x8017266C
void IThink_FF_Customer::ScriptStateEnable(int a_state, bool a_force) {
    if (a_state == STATE_WAIT_FOR_MANAGER) {
        a_state = STATE_IDLE;
    }
    if (!a_force && m_state == STATE_WAIT_FOR_MANAGER) {
        m_pendingState = a_state;
        return;
    }
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    if (a_state != m_state) {
        switch (a_state) {
        case STATE_SCRIPTED:
            m_stateBeforeScript = m_state;
            mover->SetScriptFlags(0);
            mover->SetFlags(0);
            break;
        case STATE_WALK_IN:
            m_step = 0;
            mover->SetFlags(0);
            mover->SetTopSpeed(m_topSpeed * m_animController.m_playSpeed);
            mover->SetScriptFlags(MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            break;
        case STATE_WALK_OUT:
            m_step = 0;
            mover->SetFlags(0);
            mover->SetTopSpeed(m_topSpeed * m_animController.m_playSpeed);
            mover->SetScriptFlags(MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            break;
        case STATE_WAIT:
            m_step = 0;
            m_eatingTimer = 0.0f;
            m_waitTimer = 0.0f;
            m_waitAnim = ANIM_WAIT_ORDER;
            mover->SetScriptFlags(0);
            mover->SetFlags(0);
            GetPlayerObject()->m_collide->Enable(false);
            // m_table is -1 for a customer that never claimed a table
#if AVOID_UB
            if (m_table >= 0) {
                SetObjectTransform(GetPlayerObject(), m_seats[m_table]->m_transform);
            }
#else
            SetObjectTransform(GetPlayerObject(), m_seats[m_table]->m_transform);
#endif
            break;
        default:
            m_step = 0;
            m_eatingTimer = 0.0f;
            m_waitTimer = 0.0f;
            m_waitAnim = ANIM_WAIT_ORDER;
            mover->SetScriptFlags(0);
            mover->SetFlags(0);
            break;
        }
        m_state = a_state;
    }
}

// 0x801728F0
void IThink_FF_Customer::Update(float a_dt) {
    switch (m_state) {
    case STATE_IDLE:
        StepIdle();
        break;
    case STATE_SCRIPTED:
        StepScripted();
        break;
    case STATE_WAIT_FOR_MANAGER: {
        m_animController.BeginUpdate(GetPlayerObject()->m_animate);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        GameObject* object = GetPlayerObject()->m_world->FindObject(m_managerName);
        if (object != 0 && object->GetType() == GOT_FF_MANAGER) {
            IThink_FF_Manager* manager = static_cast<IThink_FF_Manager*>(object->m_think);
            if (manager != 0 && manager->m_isActive && m_anims[ANIM_WALK].m_anim != 0) {
                m_manager = object->GetHandle();
                ScriptStateEnable(m_pendingState, true);
            }
        }
        break;
    }
    case STATE_WALK_IN:
        StepWalkIn(a_dt);
        break;
    case STATE_WAIT:
        StepWait(a_dt);
        break;
    case STATE_EAT:
        StepEat(a_dt);
        break;
    case STATE_WALK_OUT:
        StepWalkOut(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x80172A2C
void IThink_FF_Customer::StepIdle() {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80172A74
void IThink_FF_Customer::StepScripted() {
    GameObject* object = GetPlayerObject();
    BlendWalk(static_cast<IMoveBiPed*>(object->m_move), object->m_animate);
}

// 0x80172AA0
// Walks to its table, sits down and takes a seat there (OnSit)
void IThink_FF_Customer::StepWalkIn(float a_dt) {
    if (m_step == 0) {
        if (FollowWaypoints(a_dt)) {
            m_step++;
        }
    } else {
        m_animController.BeginUpdate(GetPlayerObject()->m_animate);
        if (m_anims[ANIM_SIT].GetPhase() > 0.9f) {
            m_anims[ANIM_WAIT_ORDER].m_weight = 1.0f;
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                GameObjectHandle self = GetPlayerObject()->GetHandle();
                manager->SeatCustomer(m_table, &self);
            }
            m_isOrderTaken = false;
            ScriptStateEnable(STATE_WAIT, false);
            GameObject* object = GetPlayerObject();
            IScript* script = object->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnSit", &script->m_table,
                                                          script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(m_table);
                gmCallScript::End();
            }
        }
        m_anims[ANIM_SIT].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
}

// 0x80172DB8
void IThink_FF_Customer::StepWait(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    m_waitTimer += a_dt;
    if (m_waitAnim == ANIM_NO || m_waitAnim == ANIM_ORDER) {
        if (m_anims[m_waitAnim].GetPhase() > 0.9f) {
            m_waitTimer = 0.0f;
            if (m_isOrderTaken) {
                m_waitAnim = ANIM_WAIT_FOOD;
            } else {
                m_waitAnim = ANIM_WAIT_ORDER;
            }
        }
    } else if (m_waitAnim == ANIM_WAIT_ORDER || m_waitAnim == ANIM_WAIT_FOOD) {
        if (m_waitTimer > m_sleepyTime) {
            m_waitAnim++;
            IScript* script = object->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnWaitingSleepy", &script->m_table,
                                                          script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                //! @bug: always 1: m_waitAnim has already moved on to a sleepy animation, so it's never
                //! ANIM_WAIT_ORDER. The script ignores the argument (a_ordering)
#if FIX_BUGS
                gmCallScript::AddParamInt(m_waitAnim - 1 != ANIM_WAIT_ORDER);
#else
                gmCallScript::AddParamInt(m_waitAnim != ANIM_WAIT_ORDER);
#endif
                gmCallScript::End();
            }
        }
    }
    m_animController.BeginUpdate(animate);
    m_anims[m_waitAnim].SetWeight(1.0f);
    m_animController.EndUpdate();
}

// 0x801730FC
// Eats the tray's food one at a time, then frees the table and leaves
void IThink_FF_Customer::StepEat(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    m_eatingTimer += a_dt;
    if (m_eatingTimer > m_eatingTime / (float)m_itemCount) {
        m_eatingTimer = 0.0f;
        m_itemsEaten++;
        int food = 0;
        GameObject* item = LookUpHandle(m_tray->RemoveFood(&food));
        IScript* script = object->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnEatItem", &script->m_table,
                                                      script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(m_table);
            gmCallScript::AddParamInt(food);
            gmCallScript::End();
        }
        item->Destroy();
        if (m_itemsEaten == m_itemCount) {
            m_tray = 0;
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                manager->ClearTable(m_table, true);
            }
            StartWalking(false);
            IScript* script = object->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnFinishedEating", &script->m_table,
                                                          script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(m_table);
                gmCallScript::End();
            }
        } else {
            IScript* script = object->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnStartEating", &script->m_table,
                                                          script->GetUserObject(), true)) {
                const FF_TrayItem& next =
                    m_tray->m_items.m_data[m_tray->m_counts[FF_BURGER] + m_tray->m_counts[FF_FRIES] +
                                           m_tray->m_counts[FF_DRINK] - 1];
                int nextFood = next.m_kind;
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(m_table);
                gmCallScript::AddParamInt(nextFood);
                gmCallScript::End();
            }
        }
    }
    m_animController.BeginUpdate(animate);
    m_anims[ANIM_EATING].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x8017396C
// Stands up if it was seated, then walks to the exit (OnFinishMoveOut)
void IThink_FF_Customer::StepWalkOut(float a_dt) {
    if (m_step == 0 && m_table >= 0) {
        m_animController.BeginUpdate(GetPlayerObject()->m_animate);
        m_anims[ANIM_STAND].m_weight = 1.0f;
        if (m_anims[ANIM_STAND].GetPhase() > 0.9f) {
            m_anims[ANIM_STAND].m_weight = 0.0f;
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            m_step++;
            GetPlayerObject()->m_collide->Enable(true);
        }
        m_animController.EndUpdate();
        return;
    }
    if (FollowWaypoints(a_dt)) {
        ScriptStateEnable(STATE_IDLE, false);
        GameObject* object = GetPlayerObject();
        IScript* script = object->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnFinishMoveOut", &script->m_table,
                                                      script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(m_table);
            gmCallScript::End();
        }
    }
}

// 0x80173C88
// Starts from the nearest waypoint going in, or makes for the exit waypoint
void IThink_FF_Customer::StartWalking(bool a_in) {
    m_isWalkingIn = a_in;
    GameObject* object = GetPlayerObject();
    WaypointGraph* waypoints = object->m_world->m_waypoints;
    if (waypoints != 0) {
        if (a_in) {
            Vector3 position = object->m_frame->modelling.pos;
            m_waypoint = waypoints->FindNearestWaypoint(&position, 0, -1, true);
        } else {
            m_waypoint = waypoints->FindWaypoint(m_exitWaypointName);
        }
    }
    if (m_isWalkingIn) {
        ScriptStateEnable(STATE_WALK_IN, false);
    } else {
        ScriptStateEnable(STATE_WALK_OUT, false);
    }
}

// 0x80173D44
// Where the way splits, going in, it claims a free table and heads for its seat
bool IThink_FF_Customer::FollowWaypoints(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate;
    WaypointGraph* waypoints;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    bool arrived = false;
    animate = object->m_animate;
    if (mover != 0) {
        RestoreTarget(mover);
        if (mover->GetFlags() == 0) {
            waypoints = GetPlayerObject()->m_world->m_waypoints;
            // -1 (no waypoint found, or none set) would read past m_points
#if AVOID_UB
            if (waypoints != 0 && m_waypoint != -1)
#else
            if (waypoints != 0)
#endif
            {
                Waypoint* point = &waypoints->m_points[(unsigned short)m_waypoint];
                const RwV3d& position = object->m_frame->modelling.pos;
                if (sqrtf(Vector3(point->x - position.x, point->y - position.y, point->z - position.z)
                              .LengthSquared()) < 0.3f) {
                    point = &waypoints->m_points[(unsigned short)m_waypoint];
                    int links = point->m_linkCount;
                    if (links > 0) {
                        unsigned int next = waypoints->m_links[point->m_firstLink];
                        if (m_isWalkingIn && links > 1) {
                            int table = -1;
                            IThink_FF_Manager* manager = GetManager();
                            if (manager != 0) {
                                table = manager->ClaimFreeTable();
                            }
                            if (table >= 0 && table < FF_TABLE_COUNT) {
                                m_table = table;
                                Vector3 seatPosition(m_seats[table]->m_transform.m_matrix.pos);
                                next = waypoints->FindNearestWaypoint(&seatPosition, 0, -1, true);
                            } else {
                                IScript* script = object->m_script;
                                if (script != 0 && gmCallScript::BeginObject("OnNoFreeSeat", &script->m_table,
                                                                              script->GetUserObject(), true)) {
                                    gmCallScript::Thread()->m_user = (int)object;
                                    gmCallScript::End();
                                }
                                next = waypoints->FindWaypoint(m_exitWaypointName);
                                m_isWalkingIn = false;
                                ScriptStateEnable(STATE_WALK_OUT, false);
                            }
                        }
                        if (next != 0xFFFFFFFF) {
                            m_waypoint = next;
                            mover->SetTarget(
                                reinterpret_cast<const Vector3*>(&waypoints->m_points[(unsigned short)next]));
                            mover->SetFlags(MOVE_STATE_TO_TARGET);
                        }
                    } else {
                        arrived = true;
                        // without a fork in the path no table was claimed (m_table -1)
#if AVOID_UB
                        if (m_isWalkingIn && m_table >= 0)
#else
                        if (m_isWalkingIn)
#endif
                        {
                            SetObjectTransform(object, m_seats[m_table]->m_transform);
                        }
                    }
                } else {
                    mover->SetTarget(
                        reinterpret_cast<const Vector3*>(&waypoints->m_points[(unsigned short)m_waypoint]));
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                }
            }
        } else if (!m_isWalkingIn) {
            waypoints = GetPlayerObject()->m_world->m_waypoints;
#if AVOID_UB
            if (waypoints != 0 && m_waypoint != -1)
#else
            if (waypoints != 0)
#endif
            {
                Waypoint* point = &waypoints->m_points[(unsigned short)m_waypoint];
                const RwV3d& position = object->m_frame->modelling.pos;
                if (sqrtf(Vector3(point->x - position.x, point->y - position.y, point->z - position.z)
                              .LengthSquared()) < 0.5f) {
                    mover->SetFlags(0);
                }
            }
        }
        SteerAroundWalls(mover, false, a_dt);
    }
    BlendWalk(mover, animate);
    return arrived;
}

// 0x80174450
void IThink_FF_Customer::StartEating(FF_Tray* a_tray) {
    int food;  // the one it starts with: the last on the tray
    if (a_tray != 0) {
        m_tray = a_tray;
        m_itemCount = a_tray->m_counts[FF_BURGER] + a_tray->m_counts[FF_FRIES] + a_tray->m_counts[FF_DRINK];
        const FF_TrayItem& item = m_tray->m_items.m_data[m_itemCount - 1];
        food = item.m_kind;
    } else {
        food = 0;
        m_itemCount = 1;
    }
    m_itemsEaten = 0;
    IThinkPlayerObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 && gmCallScript::BeginObject("OnStartEating", &script->m_table,
                                                  script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)object;
        gmCallScript::AddParamInt(m_table);
        gmCallScript::AddParamInt(food);
        gmCallScript::End();
    }
    ScriptStateEnable(STATE_EAT, false);
}

// 0x8017474C
void IThink_FF_Customer::TakeOrder() {
    m_isOrderTaken = true;
    GameObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 && gmCallScript::BeginObject("OnGiveOrder", &script->m_table,
                                                  script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)object;
        gmCallScript::AddParamInt(m_table);
        gmCallScript::End();
    }
    m_waitAnim = ANIM_ORDER;
}

// 0x801749B4
void IThink_FF_Customer::RefuseTray() {
    m_waitAnim = ANIM_NO;
    GameObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 && gmCallScript::BeginObject("OnGiveOrderIncorrect", &script->m_table,
                                                  script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)object;
        gmCallScript::AddParamInt(0);
        gmCallScript::End();
    }
}

// 0x80174C28
bool IThink_FF_Customer::ForceSeated() {
    IAnimate* animate;
    int table = -1;
    IThink_FF_Manager* manager = GetManager();
    if (manager != 0) {
        table = manager->ClaimFreeTable();
    }
    if (table >= 0 && table < FF_TABLE_COUNT) {
        GameObject* object = GetPlayerObject();
        animate = object->m_animate;
        m_table = table;
        object->m_world->MoveObject(object, object->m_zones[0], &m_seats[m_table]->m_transform.m_matrix);
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_WAIT_ORDER].m_weight = 1.0f;
        m_animController.EndUpdate();
        GameObjectHandle self = GetPlayerObject()->GetHandle();
        manager->SeatCustomer(m_table, &self);
        m_isOrderTaken = false;
        ScriptStateEnable(STATE_WAIT, false);
        IScript* script = object->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnSit", &script->m_table,
                                                      script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(m_table);
            gmCallScript::End();
        }
        return true;
    }
    return false;
}

// 0x80174F30
void IThink_FF_Customer::BlendWalk(IMoveBiPed* a_mover, IAnimate* a_animate) {
    UpdateTopSpeed(&m_anims[ANIM_WALK]);
    m_animController.BeginUpdate(a_animate);
    const Vector3* velocity = a_mover->GetActualVelocity();
    float speed = sqrtf(velocity->x * velocity->x + velocity->y * velocity->y + velocity->z * velocity->z);
    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[ANIM_IDLE].m_weight = 1.0f;
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
        if (speed > 0.001f) {
            m_anims[ANIM_WALK].m_weight = 1.0f;
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], 0)) {
        a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
    }
    m_animController.EndUpdate();
}

// 0x80175160
void IThink_FF_Customer::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_SIT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_SIT].m_name = "Sit";
    m_anims[ANIM_SIT].m_fadeOutTime = 0.25f;
    m_anims[ANIM_ORDER].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_ORDER].m_name = "Order";
    m_anims[ANIM_ORDER].m_fadeOutTime = 0.25f;
    m_anims[ANIM_WAIT_ORDER].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WAIT_ORDER].m_name = "WaitOrder";
    m_anims[ANIM_WAIT_ORDER_SLEEPY].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WAIT_ORDER_SLEEPY].m_name = "WaitOrderSleepy";
    m_anims[ANIM_WAIT_FOOD].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WAIT_FOOD].m_name = "WaitFood";
    m_anims[ANIM_WAIT_FOOD_SLEEPY].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WAIT_FOOD_SLEEPY].m_name = "WaitFoodSleepy";
    m_anims[ANIM_NO].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_NO].m_name = "No";
    m_anims[ANIM_NO].m_fadeOutTime = 0.25f;
    m_anims[ANIM_EATING].m_flags = ANIM_CYCLE;
    m_anims[ANIM_EATING].m_name = "Eating";
    m_anims[ANIM_STAND].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_STAND].m_name = "Stand";
    m_anims[ANIM_STAND].m_fadeOutTime = 0.25f;
}

// The think part of an object (NULL if it isn't a customer)
static inline IThink_FF_Customer* ToCustomer(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_FF_CUSTOMER) {
        return 0;
    }
    return static_cast<IThink_FF_Customer*>(a_object->m_think);
}

// 0x801752DC
// FF_Customer_ScriptStateEnable(enable): hands the customer to the script, or back; no script calls it
int gmfFF_Customer_ScriptStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_FF_Customer* customer = ToCustomer(object);
    if (customer == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    if (enable == 0) {
        if (customer->m_state == IThink_FF_Customer::STATE_SCRIPTED) {
            customer->ScriptStateEnable(customer->m_stateBeforeScript, false);
        }
    } else {
        customer->ScriptStateEnable(IThink_FF_Customer::STATE_SCRIPTED, false);
    }
    return GM_OK;
}

// 0x801753E0
int gmfFF_Customer_GetManagerName(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_FF_Customer* customer = ToCustomer(object);
    if (customer == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushNewString(customer->m_managerName);
    return GM_OK;
}

// 0x801754CC
int gmfFF_Customer_SetEatingTime(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_FF_Customer* customer = ToCustomer(object);
    if (customer == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    customer->m_eatingTime = time;
    return GM_OK;
}

// The same as StartWalking
static inline void MoveCustomer(IThink_FF_Customer* a_customer, bool a_in) {
    a_customer->m_isWalkingIn = a_in;
    GameObject* object = a_customer->GetPlayerObject();
    WaypointGraph* waypoints = object->m_world->m_waypoints;
    if (waypoints != 0) {
        if (a_in) {
            Vector3 position = object->m_frame->modelling.pos;
            a_customer->m_waypoint = waypoints->FindNearestWaypoint(&position, 0, -1, true);
        } else {
            a_customer->m_waypoint = waypoints->FindWaypoint(a_customer->m_exitWaypointName);
        }
    }
    if (a_customer->m_isWalkingIn) {
        a_customer->ScriptStateEnable(IThink_FF_Customer::STATE_WALK_IN, false);
    } else {
        a_customer->ScriptStateEnable(IThink_FF_Customer::STATE_WALK_OUT, false);
    }
}

// 0x801755DC
// FF_Customer_StartMove(in): sends it in, or out (which frees its table). Returns -1 if not ready
int gmfFF_Customer_StartMove(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_FF_Customer* customer = ToCustomer(object);
    if (customer == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(in, 0);
    if (customer->m_state == IThink_FF_Customer::STATE_WAIT_FOR_MANAGER) {
        a_thread->PushInt(-1);
    } else {
        if (in == 1) {
            MoveCustomer(customer, true);
        } else {
            IThink_FF_Manager* manager = customer->GetManager();
            if (manager != 0) {
                manager->ClearTable(customer->m_table, false);
            }
            MoveCustomer(customer, false);
        }
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x80175824
// FF_Customer_ForceSeated(): returns -1 if not ready, -2 if there's no free table
int gmfFF_Customer_ForceSeated(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_FF_Customer* customer = ToCustomer(object);
    if (customer == 0) {
        return GM_EXCEPTION;
    }
    if (customer->m_state == IThink_FF_Customer::STATE_WAIT_FOR_MANAGER) {
        a_thread->PushInt(-1);
    } else if (customer->ForceSeated()) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(-2);
    }
    return GM_OK;
}

// 0x8017598C
void BindFFCustomerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FF_CustomerLib, ARRAY_SIZE(s_FF_CustomerLib));
}

// 0x801759BC
IThink_FF_Manager* IThink_FF_Customer::GetManager() {
    GameObject* object = LookUpHandle(m_manager);
    if (object != 0) {
        return reinterpret_cast<IThink_FF_Manager*>(object->m_think);
    }
    return 0;
}

gmFunctionEntry s_FF_CustomerLib[] = {
    {"FF_Customer_ScriptStateEnable", gmfFF_Customer_ScriptStateEnable},
    {"FF_Customer_GetManagerName", gmfFF_Customer_GetManagerName},
    {"FF_Customer_SetEatingTime", gmfFF_Customer_SetEatingTime},
    {"FF_Customer_StartMove", gmfFF_Customer_StartMove},
    {"FF_Customer_ForceSeated", gmfFF_Customer_ForceSeated},
};
