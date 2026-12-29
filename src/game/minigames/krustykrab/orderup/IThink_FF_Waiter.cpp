// Order Up: The waiter: steered with the pad or playing by itself, moves between the counter and the
// three tables, takes orders, enters them with a button combo and delivers the trays.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions; the other names are made up.
#include "game/minigames/krustykrab/orderup/IThink_FF_Waiter.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/Module.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmArrayLib.h"
#include "engine/scripts/ScriptThis.h"
#include <math.h>
#include <new>
#include <stdlib.h>

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);
}

// The pad's cursor speed (0: the cursor jumps)
#pragma explicit_zero_data on
float g_ffWaiterCursorSpeed = 0.0f;
float lbl_804E5A24 = 0.0f;
#pragma explicit_zero_data off

static inline IScript* GetScript(GameObject* a_object) {
    return a_object->m_script;
}

// 0x80165F14
IThink_FF_Waiter::~IThink_FF_Waiter() {
}

// 0x80165F98
IThink* CreateIThink_FF_Waiter(GameObject* a_object, IThink_FF_WaiterData* a_data) {
    IThink_FF_Waiter* waiter = (IThink_FF_Waiter*)MemAlloc(sizeof(IThink_FF_Waiter), 0);
    new (waiter) IThink_FF_Waiter;
    waiter->SetOwner(a_object);
    waiter->SetUp(&a_data->m_player, true);
    waiter->m_managerName = a_data->m_managerName;
    waiter->unk3D0 = a_data->unkC8;
    for (int i = 0; i < ARRAY_SIZE(waiter->m_spots); i++) {
        waiter->m_spots[i] = new FF_Place(a_data->m_spotNames[i]);
    }
    waiter->m_trays->m_spacing = a_data->m_traySpacing;
    waiter->m_comboLength = a_data->m_comboLength;
    waiter->m_pressDelay = a_data->m_pressDelay;
    waiter->m_trayBone = a_data->m_trayBone;

    // The tray's offset from the bone: turned about each axis in turn, and moved
    RwMatrixTag& matrix = waiter->m_trayOffset.m_matrix;
    float angleX = 0.017453292f * a_data->m_trayRotationX;
    waiter->m_trayOffset.SetIdentity();
    float sine = sin(angleX);
    float cosine = cos(angleX);
    matrix.up.y = cosine;
    matrix.at.z = cosine;
    matrix.up.z = sine;
    matrix.at.y = -sine;
    float angleY = 0.017453292f * a_data->m_trayRotationY;
    sine = sin(angleY);
    FF_TurnAxes(matrix.right, matrix.at, cos(angleY), sine);
    float angleZ = 0.017453292f * a_data->m_trayRotationZ;
    sine = sin(angleZ);
    FF_TurnAxes(matrix.right, matrix.up, cos(angleZ), -sine);
    matrix.pos.x = a_data->m_trayOffsetX;
    matrix.pos.y = a_data->m_trayOffsetY;
    matrix.pos.z = a_data->m_trayOffsetZ;
    waiter->m_moveDuration = a_data->m_moveDuration;
    waiter->m_moveEase = a_data->m_moveEase;
    waiter->m_moveStretch = a_data->m_moveStretch;
    BindFFWaiterLib(g_scriptMachine);
    return waiter;
}

// 0x80166380
void IThink_FF_Waiter::Release() {
    for (int i = 0; i < ARRAY_SIZE(m_spots); i++) {
        delete m_spots[i];
    }
    if (m_trays != 0) {
        m_trays->DestroyAll();
        delete m_trays;
    }
    if (m_order != 0) {
        delete m_order;
    }
    this->~IThink_FF_Waiter();
    MemFree(this);
}

// 0x80166444
bool IThink_FF_Waiter::Activate() {
    bool result = IThinkPlayer::Activate();
    for (int i = 0; i < ARRAY_SIZE(m_spots); i++) {
        FF_FindPlace(m_spots[i]);
    }
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            pad->m_cursorSpeed = g_ffWaiterCursorSpeed > -1.0f ? g_ffWaiterCursorSpeed : -1.0f;
        }
    }
    return result;
}

inline void IThink_FF_Waiter::StandUp(IMove* a_mover) {
    a_mover->SetScriptFlags(0);
    a_mover->SetFlags(0);
    RenderMatrix matrix = GetRenderMatrix(GetPlayerObject());
    TransformRemoveScale(reinterpret_cast<Transform*>(&matrix.m_matrix), 0);
    RwMatrixOptimize(&matrix.m_matrix, 0);
    SetObjectTransform(GetPlayerObject(), matrix);
}

inline void IThink_FF_Waiter::EnterState(int a_state) {
    IMove* mover = GetPlayerObject()->m_move;
    if (a_state != m_state) {
        switch (a_state) {
        case STATE_IDLE:
            break;
        case STATE_SCRIPTED_MOVE:
            StandUp(mover);
            break;
        case STATE_MOVE:
            mover->SetScriptFlags(MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            break;
        case STATE_ENTER_ORDER:
            m_step = 0;
            m_pressTime = 0.0f;
            break;
        default:
            m_step = 0;
            break;
        }
        m_state = a_state;
    }
}

inline void IThink_FF_Waiter::ChangeState(int a_state) {
    if (a_state == STATE_WAIT_FOR_MANAGER) {
        a_state = STATE_IDLE;
    }
    if (m_state == STATE_WAIT_FOR_MANAGER) {
        m_pendingState = a_state;
        return;
    }
    EnterState(a_state);
}

// 0x801665F8
void IThink_FF_Waiter::Update(float a_dt) {
    switch (m_state) {
    case STATE_IDLE:
        StepIdle(a_dt);
        break;
    case STATE_SCRIPTED_MOVE:
        StepScriptedMove(a_dt);
        break;
    case STATE_WAIT_FOR_MANAGER: {
        m_animController.BeginUpdate(GetPlayerObject()->m_animate);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        GameObject* target = GetPlayerObject()->m_world->FindObject(m_managerName);
        if (target != 0 && target->GetType() == GOT_FF_MANAGER) {
            IThink_FF_Manager* manager = static_cast<IThink_FF_Manager*>(target->m_think);
            if (manager != 0 && manager->m_isActive) {
                m_manager = target->m_handle;
                GameObjectHandle self = GetPlayerObject()->m_handle;
                manager->SetWaiter(&self);
                m_trays->m_maxShown = 3;
                // The difficulty curves: combo length, press delay, error rate
                int extra = (int)(2.0f * GetCurveValue(0, false, m_difficulty));
                m_comboLength += extra;
                // the level's length isn't checked against the size of m_combo and m_pressed
#if AVOID_UB
                if (m_comboLength > MAX_COMBO) {
                    m_comboLength = MAX_COMBO;
                }
#endif
                m_pressDelay = m_pressDelay * (1.0f + GetCurveValue(1, false, m_difficulty));
                m_errorRate = GetCurveValue(2, true, m_difficulty);
                int state = m_pendingState;
                if (state == STATE_WAIT_FOR_MANAGER) {
                    state = STATE_IDLE;
                }
                EnterState(state);
            }
        }
        break;
    }
    case STATE_MOVE:
        StepMove(a_dt);
        break;
    case STATE_GIVE_TRAY:
        StepGiveTray(a_dt);
        break;
    case STATE_GET_DIRTY_TRAY:
        StepGetDirtyTray(a_dt);
        break;
    case STATE_GET_FOOD_TRAY:
        StepGetFoodTray(a_dt);
        break;
    case STATE_ENTER_ORDER:
        StepEnterOrder(a_dt);
        break;
    case STATE_TAKE_ORDER:
        StepTakeOrder(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x80166958
// The stick moves to the next spot, the action button uses it; at the counter with an order taken,
// the three order buttons start the combo
void IThink_FF_Waiter::StepIdle(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    IMove* mover = object->m_move;
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stick = pad->GetAxis(0) / 127.0f;
            float direction;
            if (fabsf(stick) > 0.5f) {
                if (!m_isStickHeld) {
                    m_isStickHeld = true;
                    direction = stick < 0.0f ? -1.0f : 1.0f;
                } else {
                    direction = 0.0f;
                }
            } else {
                direction = 0.0f;
                m_isStickHeld = false;
            }
            if (fabsf(direction) > 0.5f) {
                if (direction > 0.0f) {
                    MoveToNextSpot(false);
                } else {
                    MoveToNextSpot(true);
                }
            }
            //! @bug: a button pressed in the same frame as the stick acts on the spot just headed
            //! for: the action starts at once, and the move is dropped partway
#if FIX_BUGS
            // No button counts in the frame the stick starts a move
            if (m_state == STATE_MOVE) {
                return;
            }
#endif
            if (m_spot == SPOT_COUNTER && m_order != 0) {
                ClearPresses();
                bool pressed = false;
                if (pad->JustPressed(FF_BUTTON_ORDER_1)) {
                    pressed = true;
                    m_pressed[m_pressCount] = FF_BUTTON_ORDER_1;
                }
                if (pad->JustPressed(FF_BUTTON_ORDER_2)) {
                    pressed = true;
                    m_pressed[m_pressCount] = FF_BUTTON_ORDER_2;
                }
                if (pad->JustPressed(FF_BUTTON_ORDER_3)) {
                    pressed = true;
                    m_pressed[m_pressCount] = FF_BUTTON_ORDER_3;
                }
                if (pressed) {
                    IScript* script = object->m_script;
                    if (script != 0 && gmCallScript::BeginObject("OnOrderKeyPress", &script->m_table,
                                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        gmCallScript::AddParamInt(GetButtonNumber(m_pressed[m_pressCount]));
                        gmCallScript::End();
                    }
                    m_pressCount++;
                    UseSpot(m_spot);
                }
            } else {
                if (pad->JustPressed(FF_BUTTON_ACTION)) {
                    UseSpot(m_spot);
                }
            }
        } else {
            mover->SetFlags(0);
        }
    } else {
        StepComputerPlayer();
    }
    int trayCount = m_trays->m_trays.m_size;
    m_animController.BeginUpdate(animate);
    m_anims[trayCount != 0].m_weight = 1.0f;  // ANIM_IDLE or ANIM_TRAY_IDLE
    m_animController.EndUpdate();
}

// 0x80166EE0
void IThink_FF_Waiter::StepComputerPlayer() {
    if (m_targetSpot >= 0) {
        if (m_targetSpot == m_spot) {
            if (m_spot == SPOT_COUNTER && m_order != 0) {
                ClearPresses();
            }
            UseSpot(m_spot);
            m_targetSpot = -1;
            return;
        }
        if (m_targetSpot < m_spot) {
            MoveToNextSpot(true);
            return;
        }
        MoveToNextSpot(false);
        return;
    }
    if (m_order != 0) {
        m_targetSpot = SPOT_COUNTER;
        return;
    }
    if (m_trays->m_trays.m_size != 0) {
        IThink_FF_Manager* manager = GetManager();
        if (manager != 0) {
            int table = manager->FindTable(m_trays->m_trays.m_data[0]->m_table);
            if (m_trays->m_trays.m_data[0]->Compare(manager->PeekOrder(table)) != -1) {
                m_targetSpot = table + 1;
            }
        }
    } else {
        IThink_FF_Manager* manager = GetManager();
        if (manager != 0) {
            int table = manager->FindTableToOrder();
            if (table >= 0) {
                m_targetSpot = table + 1;
                return;
            }
            if (manager->m_counter->m_trays.m_size != 0) {
                m_targetSpot = SPOT_COUNTER;
            }
        }
    }
}

// 0x80167038
// Walks to table A, the start spot, and reports OnScriptStateMoveDone
void IThink_FF_Waiter::StepScriptedMove(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    if (m_step == 0) {
        if (m_mustWalkToStart) {
            m_mustWalkToStart = false;
            if (m_spot == SPOT_START) {
                m_step++;
                IScript* script = object->m_script;
                if (script != 0 && gmCallScript::BeginObject("OnScriptStateMoveDone", &script->m_table,
                                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            } else {
                Vector3 from(object->m_frame->modelling.pos);
                Vector3 to(m_spots[SPOT_START]->m_transform.m_matrix.pos);
                StartMove(&from, &to, m_moveDuration, m_moveStretch, m_moveEase);
            }
        } else if (UpdateMove(a_dt)) {
            //! @bug: m_spot isn't set to SPOT_START. No visible effect: the scripts only walk the
            //! players back at half time, and then make new ones
#if FIX_BUGS
            m_spot = SPOT_START;
#endif
            FF_Place* spot = m_spots[SPOT_START];
            SetObjectTransform(object, spot->m_transform);
            m_step++;
            IScript* script = object->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnScriptStateMoveDone", &script->m_table,
                                                          script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::End();
            }
        }
    }
    m_animController.BeginUpdate(animate);
    m_anims[ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80167524
void IThink_FF_Waiter::StepMove(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    if (UpdateMove(a_dt)) {
        FF_Place* spot = m_spots[m_spot];
        SetObjectTransform(object, spot->m_transform);
        IScript* script = object->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnFinishMove", &script->m_table,
                                                      script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(m_spot);
            gmCallScript::End();
        }
        if (m_state != STATE_SCRIPTED_MOVE) {
            ChangeState(STATE_IDLE);
        }
    }
    m_animController.BeginUpdate(animate);
    m_anims[m_trays->m_trays.m_size != 0].m_weight = 1.0f;  // ANIM_IDLE or ANIM_TRAY_IDLE
    m_animController.EndUpdate();
}

// 0x80167820
// Halfway through the animation the tray goes on the table
void IThink_FF_Waiter::StepGiveTray(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    if (m_step == 0) {
        if (m_anims[ANIM_TRAY_DELIVER].GetPhase() > 0.5f) {
            m_step++;
            FF_Tray* tray = m_trays->m_trays.m_data[0];
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                const FF_Order* order = manager->GetOrder(m_table, false);
                if (tray->Compare(order) == 0) {
                    FF_Tray* given = m_trays->Pop();
                    GameObject* trayObject = LookUpHandle(given->m_object);
                    if (trayObject != 0) {
                        trayObject->m_hierarchy->RemoveChild();
                        manager->PutTrayOnTable(given, m_table);
                        GameObject* object = GetPlayerObject();
                        IScript* script = object->m_script;
                        if (script != 0 && gmCallScript::BeginObject("OnGiveTray", &script->m_table,
                                                                      script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)object;
                            gmCallScript::AddParamInt(m_table + 1);
                            gmCallScript::End();
                        }
                    }
                } else {
                    ChangeState(STATE_IDLE);
                }
            }
        }
    } else {
        if (m_anims[ANIM_TRAY_DELIVER].GetPhase() > 0.9f) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            ChangeState(STATE_IDLE);
        }
    }
    m_anims[ANIM_TRAY_DELIVER].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80167C10
// Takes the tray off a table; leftover (see STATE_GET_DIRTY_TRAY)
void IThink_FF_Waiter::StepGetDirtyTray(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    if (m_step == 0) {
        if (m_anims[ANIM_TRAY_COLLECT].GetPhase() > 0.5f) {
            m_step++;
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                FF_Tray* tray = manager->TakeTableTray(m_table);
                if (tray != 0) {
                    m_trays->Push(tray);
                    GameObject* trayObject = LookUpHandle(tray->m_object);
                    if (trayObject != 0) {
                        GameObject* object = GetPlayerObject();
                        RenderMatrix matrix = m_trayOffset;
                        object->GetOrCreateHierarchy()->GetBoneMatrix(m_trayBone, &matrix.m_matrix);
                        SetObjectTransform(trayObject, matrix);
                        object->GetOrCreateHierarchy()->AddChild(trayObject->GetOrCreateHierarchy(), m_trayBone);
                        IScript* script = object->m_script;
                        if (script != 0 && gmCallScript::BeginObject("OnGetDirtyTray", &script->m_table,
                                                                      script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)object;
                            gmCallScript::AddParamInt(m_table + 1);
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
    } else {
        if (m_anims[ANIM_TRAY_COLLECT].GetPhase() > 0.9f) {
            m_anims[ANIM_TRAY_IDLE].m_weight = 1.0f;
            ChangeState(STATE_IDLE);
        }
    }
    m_anims[ANIM_TRAY_COLLECT].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80168080
// Takes the top tray of the counter's stack
void IThink_FF_Waiter::StepGetFoodTray(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    if (m_step == 0) {
        if (m_anims[ANIM_ORDER_COLLECT].GetPhase() > 0.5f) {
            m_step++;
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                FF_Tray* tray = manager->TakeCounterTray();
                if (tray != 0) {
                    m_trays->Push(tray);
                    GameObject* trayObject = LookUpHandle(tray->m_object);
                    if (trayObject != 0) {
                        GameObject* object = GetPlayerObject();
                        RenderMatrix matrix = m_trayOffset;
                        object->GetOrCreateHierarchy()->GetBoneMatrix(m_trayBone, &matrix.m_matrix);
                        SetObjectTransform(trayObject, matrix);
                        object->GetOrCreateHierarchy()->AddChild(trayObject->GetOrCreateHierarchy(), m_trayBone);
                        IScript* script = object->m_script;
                        if (script != 0 && gmCallScript::BeginObject("OnGetFoodTray", &script->m_table,
                                                                      script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)object;
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
    } else {
        if (m_anims[ANIM_ORDER_COLLECT].GetPhase() > 0.9f) {
            m_anims[ANIM_TRAY_IDLE].m_weight = 1.0f;
            ChangeState(STATE_IDLE);
        }
    }
    m_anims[ANIM_ORDER_COLLECT].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x801684A8
// The combo at the counter: if right the order goes to the cook, if wrong it has to be taken again
void IThink_FF_Waiter::StepEnterOrder(float a_dt) {
    GameObject* object = GetPlayerObject();
    IScript* script = GetScript(object);
    if (m_step == 0) {
        bool pressed = false;
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                //! @bug: no return: an order button in the same frame as cancel still counts. If it
                //! completes the combo, the script is told it was right but the order isn't added
                if (pad->JustPressed(FF_BUTTON_CANCEL)) {
                    ChangeState(STATE_IDLE);
                    if (script != 0 && gmCallScript::BeginObject("OnCancelKey", &script->m_table,
                                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        gmCallScript::End();
                    }
#if FIX_BUGS
                    return;
#endif
                }
                if (pad->JustPressed(FF_BUTTON_ORDER_1)) {
                    pressed = true;
                    m_pressed[m_pressCount] = FF_BUTTON_ORDER_1;
                }
                if (pad->JustPressed(FF_BUTTON_ORDER_2)) {
                    pressed = true;
                    m_pressed[m_pressCount] = FF_BUTTON_ORDER_2;
                }
                if (pad->JustPressed(FF_BUTTON_ORDER_3)) {
                    pressed = true;
                    m_pressed[m_pressCount] = FF_BUTTON_ORDER_3;
                }
            }
        } else {
            m_pressTime += a_dt;
            if (m_pressTime >= m_pressDelay) {
                pressed = true;
                m_pressTime = 0.0f;
                if (m_pressCount == 0) {
                    if ((RandRange(0.0f, 1.0f)) < m_errorRate) {
                        if (m_combo[m_pressCount] == FF_BUTTON_ORDER_1) {
                            m_pressed[m_pressCount] = FF_BUTTON_ORDER_2;
                        } else {
                            m_pressed[m_pressCount] = FF_BUTTON_ORDER_1;
                        }
                    } else {
                        m_pressed[m_pressCount] = m_combo[m_pressCount];
                    }
                } else {
                    m_pressed[m_pressCount] = m_combo[m_pressCount];
                }
            }
        }
        if (pressed) {
            if (script != 0 && gmCallScript::BeginObject("OnOrderKeyPress", &script->m_table,
                                                          script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(GetButtonNumber(m_pressed[m_pressCount]));
                gmCallScript::End();
            }
            m_pressCount++;
        }
        if (m_pressCount == m_comboLength) {
            int isRight = 1;
            if (!IsComboRight()) {
                isRight = 0;
                delete m_order;
                m_order = 0;
                ChangeState(STATE_IDLE);
            } else {
                m_step++;
            }
            if (script != 0 && gmCallScript::BeginObject("OnOrderFinish", &script->m_table,
                                                          script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(isRight);
                gmCallScript::End();
            }
        }
        m_animController.BeginUpdate(GetPlayerObject()->m_animate);
        m_anims[ANIM_ORDER_TAKE_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        return;
    }
    m_animController.BeginUpdate(object->m_animate);
    if (m_step == 1) {
        if (m_anims[ANIM_ORDER_ADD].GetPhase() > 0.5f) {
            m_step++;
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                manager->AddOrder(m_order);
            } else {
                delete m_order;
            }
            m_order = 0;
        }
    } else {
        if (m_anims[ANIM_ORDER_ADD].GetPhase() > 0.9f) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            ChangeState(STATE_IDLE);
        }
    }
    m_anims[ANIM_ORDER_ADD].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80168F64
// Gets the table's order and makes up its combo, which the script shows
void IThink_FF_Waiter::StepTakeOrder(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    if (m_step == 0) {
        if (m_trays != 0 && m_trays->m_trays.m_size == 0) {
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                FF_Order* order = manager->GetOrder(m_table, true);
                if (order == 0) {
                    ChangeState(STATE_IDLE);
                } else {
                    if (m_order == 0) {
                        m_order = new FF_Order(*order);
                        MakeCombo();
                    }
                    GameObject* object = GetPlayerObject();
                    IScript* script = object->m_script;
                    if (script != 0 && gmCallScript::BeginObject("OnTakeOrder", &script->m_table,
                                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        gmCallScript::AddParamInt(m_table);
                        gmCallScript::AddParamInt(m_order->m_table);
                        gmUserArray* buttons = gmUserArray_Create(gmCallScript::Thread()->GetMachine(), m_comboLength);
                        for (int i = 0; i < m_comboLength; i++) {
                            gmVariable value;
                            value.SetInt(GetButtonNumber(m_combo[i]));
                            buttons->SetAt(i, value);
                        }
                        gmCallScript::AddParamUser(buttons, GM_ARRAY);
                        gmCallScript::End();
                    }
                }
            }
        }
        m_anims[ANIM_ORDER_TAKE].m_weight = 1.0f;
        m_step++;
    } else if (m_step == 1) {
        if (m_anims[ANIM_ORDER_TAKE].GetPhase() > 0.9f) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            ChangeState(STATE_IDLE);
        }
        m_anims[ANIM_ORDER_TAKE].m_weight = 1.0f;
    }
    m_animController.EndUpdate();
}

// 0x80169430
// OnWrongState if there's nothing to do there
void IThink_FF_Waiter::UseSpot(int a_spot) {
    bool change = false;
    int nextState = STATE_IDLE;
    if (a_spot == SPOT_COUNTER) {
        if (m_order != 0) {
            change = true;
            nextState = STATE_ENTER_ORDER;
        } else if (m_trays != 0 && m_trays->m_trays.m_size == 0) {
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0 && manager->m_counter->m_trays.m_size != 0) {
                change = true;
                nextState = STATE_GET_FOOD_TRAY;
            }
        }
    } else {
        int table = a_spot - 1;
        IThink_FF_Manager* manager = GetManager();
        if (manager != 0 && m_trays != 0) {
            if (m_trays->m_trays.m_size != 0) {
                if (manager->CanServeTable(table, m_trays->m_trays.m_data[0])) {
                    m_table = table;
                    nextState = STATE_GIVE_TRAY;
                    change = true;
                }
            } else if ((m_order == 0 && manager->CanServeTable(table, 0)) ||
                       (m_order != 0 && table == manager->FindTable(m_order->m_table))) {
                m_table = table;
                change = true;
                nextState = STATE_TAKE_ORDER;
            }
        }
    }
    if (change) {
        ChangeState(nextState);
    } else {
        GameObject* object = GetPlayerObject();
        IScript* script = GetScript(object);
        if (script != 0 && gmCallScript::BeginObject("OnWrongState", &script->m_table,
                                                      script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::End();
        }
    }
}

// 0x801698FC
void IThink_FF_Waiter::MoveToNextSpot(bool a_left) {
    if ((!a_left || m_spot != SPOT_COUNTER) && (a_left || m_spot != SPOT_COUNT - 1)) {
        m_previousSpot = m_spot;
        int from = m_spot;
        if (a_left) {
            m_spot--;
        } else {
            m_spot++;
        }
        Vector3 start(m_spots[from]->m_transform.m_matrix.pos);
        Vector3 end(m_spots[m_spot]->m_transform.m_matrix.pos);
        StartMove(&start, &end, m_moveDuration, m_moveStretch, m_moveEase);
        IThinkPlayerObject* object = GetPlayerObject();
        IScript* script = object->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnStartMove", &script->m_table,
                                                      script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(from);
            gmCallScript::End();
        }
        ChangeState(STATE_MOVE);
    }
}

// 0x80169C4C
void IThink_FF_Waiter::ClearPresses() {
    m_pressCount = 0;
    for (int i = 0; i < ARRAY_SIZE(m_pressed); i++) {
        m_pressed[i] = -1;
    }
}

// 0x80169C84
bool IThink_FF_Waiter::IsComboRight() {
    for (int i = 0; i < m_comboLength; i++) {
        if (m_pressed[i] != m_combo[i]) {
            return false;
        }
    }
    return true;
}

// 0x80169CBC
void IThink_FF_Waiter::MakeCombo() {
    int count;
    for (count = 0; count < m_comboLength; count++) {
        float random = RandRange(0.0f, 1.0f);
        if (random < 0.33f) {
            m_combo[count] = FF_BUTTON_ORDER_1;
        } else if (random < 0.66f) {
            m_combo[count] = FF_BUTTON_ORDER_2;
        } else {
            m_combo[count] = FF_BUTTON_ORDER_3;
        }
    }
    for (; count < ARRAY_SIZE(m_combo); count++) {
        m_combo[count] = -1;
    }
}

// 0x80169E3C
int IThink_FF_Waiter::GetButtonNumber(int a_button) {
    int number = -1;
    switch (a_button) {
    case FF_BUTTON_ORDER_1:
        number = 1;
        break;
    case FF_BUTTON_ORDER_2:
        number = 2;
        break;
    case FF_BUTTON_ORDER_3:
        number = 3;
        break;
    }
    return number;
}

// 0x80169E7C
void IThink_FF_Waiter::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_TRAY_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TRAY_IDLE].m_name = "TrayIdle";
    m_anims[ANIM_TRAY_THROW].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_TRAY_THROW].m_name = "TrayThrow";
    m_anims[ANIM_TRAY_THROW].m_fadeOutTime = 0.05f;
    m_anims[ANIM_TRAY_COLLECT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_TRAY_COLLECT].m_name = "TrayCollect";
    m_anims[ANIM_TRAY_COLLECT].m_fadeOutTime = 0.05f;
    m_anims[ANIM_TRAY_DELIVER].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_TRAY_DELIVER].m_name = "TrayDeliver";
    m_anims[ANIM_TRAY_DELIVER].m_fadeOutTime = 0.05f;
    m_anims[ANIM_TRAY_RETURN].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_TRAY_RETURN].m_name = "TrayReturn";
    m_anims[ANIM_TRAY_RETURN].m_fadeOutTime = 0.05f;
    m_anims[ANIM_ORDER_ADD].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_ORDER_ADD].m_name = "OrderAdd";
    m_anims[ANIM_ORDER_ADD].m_fadeOutTime = 0.05f;
    m_anims[ANIM_ORDER_COLLECT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_ORDER_COLLECT].m_name = "OrderCollect";
    m_anims[ANIM_ORDER_COLLECT].m_fadeOutTime = 0.05f;
    m_anims[ANIM_ORDER_TAKE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_ORDER_TAKE].m_name = "OrderTake";
    m_anims[ANIM_ORDER_TAKE].m_fadeOutTime = 0.05f;
    m_anims[ANIM_ORDER_TAKE_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_ORDER_TAKE_IDLE].m_name = "OrderTakeIdle";
}

// The think part of a script thread's object (NULL if it isn't a waiter)
static inline IThink_FF_Waiter* GetWaiter(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    return object->GetType() != GOT_FF_WAITER ? 0 : static_cast<IThink_FF_Waiter*>(object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x80169FF4
// FF_Waiter_ScriptStateEnable(enable, moveToStart)
int gmfFF_Waiter_ScriptStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_FF_Waiter* waiter = GetWaiter(a_thread);
    if (waiter == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    int moveToStart = a_thread->ParamInt(1, 0);
    if (enable == 0) {
        waiter->ChangeState(IThink_FF_Waiter::STATE_IDLE);
    } else {
        if (moveToStart == 1) {
            waiter->m_mustWalkToStart = true;
            waiter->m_step = 0;
        } else {
            waiter->m_mustWalkToStart = false;
            waiter->m_step = 1;
        }
        waiter->ChangeState(IThink_FF_Waiter::STATE_SCRIPTED_MOVE);
    }
    return GM_OK;
}

// 0x8016A28C
int gmfFF_Waiter_GetManagerName(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_FF_Waiter* waiter = GetWaiter(a_thread);
    if (waiter == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushNewString(waiter->m_managerName);
    return GM_OK;
}

// 0x8016A378
// FF_Waiter_SetComboLength(length)
int gmfFF_Waiter_SetComboLength(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_FF_Waiter* waiter = GetWaiter(a_thread);
    if (waiter == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(length, 0);
    //! @bug: not limited: a length over 10 runs past m_combo and m_pressed. No script calls this
    //! function
#if AVOID_UB || FIX_BUGS
    if (length > IThink_FF_Waiter::MAX_COMBO) {
        length = IThink_FF_Waiter::MAX_COMBO;
    }
#endif
    waiter->m_comboLength = length;
    return GM_OK;
}

// 0x8016A450
// FF_Waiter_GetComboLength(); no script calls it
int gmfFF_Waiter_GetComboLength(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_FF_Waiter* waiter = GetWaiter(a_thread);
    if (waiter == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(waiter->m_comboLength);
    return GM_OK;
}

// 0x8016A530
// The colour of the carried tray (its table), -1 if none
int gmfFF_Waiter_GetTrayColour(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_FF_Waiter* waiter = GetWaiter(a_thread);
    if (waiter == 0) {
        return GM_EXCEPTION;
    }
    if (waiter->m_trays != 0 && waiter->m_trays->m_trays.m_size != 0) {
        FF_Tray* tray = waiter->m_trays->m_trays.m_data[0];
        if (tray != 0) {
            a_thread->PushInt(tray->m_table);
            return GM_OK;
        }
    }
    a_thread->PushInt(-1);
    return GM_OK;
}

gmFunctionEntry s_FF_WaiterLib[] = {
    {"FF_Waiter_ScriptStateEnable", gmfFF_Waiter_ScriptStateEnable},
    {"FF_Waiter_GetManagerName", gmfFF_Waiter_GetManagerName},
    {"FF_Waiter_SetComboLength", gmfFF_Waiter_SetComboLength},
    {"FF_Waiter_GetComboLength", gmfFF_Waiter_GetComboLength},
    {"FF_Waiter_GetTrayColour", gmfFF_Waiter_GetTrayColour},
};

// 0x8016A674
void BindFFWaiterLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FF_WaiterLib, ARRAY_SIZE(s_FF_WaiterLib));
}

// 0x8016A6A4
IThink_FF_Manager* IThink_FF_Waiter::GetManager() {
    GameObject* object = LookUpHandle(m_manager);
    if (object != 0) {
        return static_cast<IThink_FF_Manager*>(object->m_think);
    }
    return 0;
}
