// Order Up: The cook (the scripts' kitchen hand): steered with the pad or playing by itself, moves
// along the food benches, puts food on its tray and serves it at the counter.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions; the other names are made up; unknown things keep their address names.
#include "game/minigames/krustykrab/orderup/IThink_FF_KitchenHand.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_Manager.h"
#include "game/UnlockIds.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"
#include "engine/system/GameLoop.h"
#include "engine/objects/parts/IMove.h"
#include "engine/math/MatrixUtil.h"
#include "engine/world/Zone.h"
#include "engine/files/CodeModule.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/physics/Transform.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/objects/parts/MoveHelpers.h"
#include <math.h>
#include <stdio.h>
#include <new>

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);
}

// The pad's cursor speed (0: the cursor jumps), and the range of the gauge's progress
#pragma explicit_zero_data on
float g_ffCookCursorSpeed = 0.0f;
float g_ffGaugeMin = 0.0f;
float g_ffGaugeMax = 1.0f;
#pragma explicit_zero_data reset

// The vector's default constructor, which leaves it unset
inline Vector3::Vector3() {}

// 0x8015CD60
IThink_FF_KitchenHand::~IThink_FF_KitchenHand() {
}

// 0x8015CDE4
IThink_FF_KitchenHand* CreateIThink_FF_KitchenHand(GameObject* a_object, IThink_FF_KitchenHandData* a_data) {
    IThink_FF_KitchenHand* cook = (IThink_FF_KitchenHand*)MemAlloc(sizeof(IThink_FF_KitchenHand), 0);
    new (cook) IThink_FF_KitchenHand;
    cook->SetOwner(a_object);
    cook->SetUp(a_data, true);
    cook->m_managerName = a_data->m_managerName;
    cook->unk3D8 = a_data->unkC8;
    for (int i = 0; i < ARRAY_SIZE(cook->m_places); i++) {
        cook->m_places[i] = new FF_Place(a_data->m_placeNames[i]);
    }
    cook->m_burgerTemplate = a_data->m_burgerTemplate;
    cook->m_friesTemplate = a_data->m_friesTemplate;
    cook->m_drinkTemplate = a_data->m_drinkTemplate;
    cook->m_burgerBench.m_workTime = a_data->m_burgerTime;
    cook->m_drinkBench.m_workTime = a_data->m_drinkTime;
    cook->m_friesBench.m_workTime = a_data->m_friesTime;
    cook->unk3A0 = a_data->unkF4;
    cook->m_trayBone = a_data->m_trayBone;
    // The tray's offset from the bone: turned about each axis in turn, and moved
    float angleX = 0.017453292f * a_data->m_trayRotationX;
    cook->m_trayOffset.SetIdentity();
    float sine = (float)sin(angleX);
    float cosine = (float)cos(angleX);
    cook->m_trayOffset.m_matrix.up.y = cosine;
    cook->m_trayOffset.m_matrix.at.z = cosine;
    cook->m_trayOffset.m_matrix.up.z = sine;
    cook->m_trayOffset.m_matrix.at.y = -sine;
    float angleY = 0.017453292f * a_data->m_trayRotationY;
    sine = (float)sin(angleY);
    FF_TurnAxes(cook->m_trayOffset.m_matrix.right, cook->m_trayOffset.m_matrix.at, (float)cos(angleY), sine);
    float angleZ = 0.017453292f * a_data->m_trayRotationZ;
    sine = (float)sin(angleZ);
    FF_TurnAxes(cook->m_trayOffset.m_matrix.right, cook->m_trayOffset.m_matrix.up, (float)cos(angleZ), -sine);
    cook->m_trayOffset.m_matrix.pos.x = a_data->m_trayOffsetX;
    cook->m_trayOffset.m_matrix.pos.y = a_data->m_trayOffsetY;
    cook->m_trayOffset.m_matrix.pos.z = a_data->m_trayOffsetZ;
    cook->m_foodOffset.x = a_data->m_foodOffsetX;
    cook->m_foodOffset.y = a_data->m_foodOffsetY;
    cook->m_foodOffset.z = a_data->m_foodOffsetZ;
    cook->m_foodBone = a_data->m_foodBone;
    cook->m_moveDuration = a_data->m_moveDuration;
    cook->m_moveEase = a_data->m_moveEase;
    cook->m_moveStretch = a_data->m_moveStretch;
    cook->m_collectDelay = a_data->m_collectDelay;
    BindFFKitchenHandLib(g_scriptMachine);
    return cook;
}

// 0x8015D1E0
void IThink_FF_KitchenHand::Release() {
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        delete m_places[i];
    }
    if (m_tray != 0) {
        m_tray->Destroy();
        delete m_tray;
    }
    if (m_order != 0) {
        delete m_order;
        m_order = 0;
    }
    this->~IThink_FF_KitchenHand();
    MemFree(this);
}

// 0x8015D2AC
bool IThink_FF_KitchenHand::Activate() {
    bool result = IThinkPlayer::Activate();
    for (int i = 0; i < ARRAY_SIZE(m_places); i++) {
        FF_FindPlace(m_places[i]);
    }
    return result;
}

// 0x8015D430
void IThink_FF_KitchenHand::StepWaitForManager() {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[ANIM_IDLE].SetWeight(1.0f);
    m_animController.EndUpdate();
    GameObject* object = GetPlayerObject()->m_world->FindObject(m_managerName);
    if (object != 0 && object->GetType() == GOT_FF_MANAGER) {
        IThink_FF_Manager* manager = static_cast<IThink_FF_Manager*>(object->m_think);
        if (manager != 0 && manager->m_isActive) {
            m_manager = object->m_handle;
            GameObjectHandle self = GetPlayerObject()->m_handle;
            manager->SetKitchenHand(&self);
            //! @bug: curve 0 (cook_task_modifier) is read and thrown away, and curve 1
            //! (cook_bot_tasks) is never read, so difficulty only changes the error rate
            GetCurveValue(0, false, m_difficulty);
            if (m_padIndex >= 0) {
                Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
                if (pad != 0) {
                    pad->m_cursorSpeed = g_ffCookCursorSpeed > -1.0f ? g_ffCookCursorSpeed : -1.0f;
                }
            }
            m_errorRate = GetCurveValue(2, true, m_difficulty);
            ScriptStateEnable(m_pendingState, true);
        }
    }
}

// 0x8015D568
void IThink_FF_KitchenHand::ScriptStateEnable(int a_state, bool a_now) {
    if (a_state == STATE_WAIT_FOR_MANAGER) {
        a_state = STATE_IDLE;
    }
    if (!a_now && m_state == STATE_WAIT_FOR_MANAGER) {
        m_pendingState = a_state;
        return;
    }
    IMove* mover = GetPlayerObject()->m_move;
    if (a_state != m_state) {
        switch (a_state) {
        case STATE_SCRIPTED_MOVE: {
            mover->SetScriptFlags(0);
            mover->SetFlags(0);
            Matrix matrix = GetPlayerObject()->m_frame->modelling;
            TransformRemoveScale((Transform*)&matrix, 0);
            RwMatrixOptimize(&matrix, 0);
            PlaceObject(GetPlayerObject(), &matrix);
            break;
        }
        case STATE_MOVE:
            mover->SetScriptFlags(MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            break;
        case STATE_BURGERS:
            StartBench(FF_BURGER, &m_burgerBench);
            break;
        case STATE_DRINKS:
            StartBench(FF_DRINK, &m_drinkBench);
            break;
        case STATE_FRIES:
            StartBench(FF_FRIES, &m_friesBench);
            break;
        case STATE_IDLE:
            break;
        default:
            m_step = 0;
            break;
        }
        m_state = a_state;
    }
}

// 0x8015D77C
void IThink_FF_KitchenHand::StartBench(int a_food, FF_Bench* a_bench) {
    m_step = 0;
    a_bench->m_progressTime = 0.0f;
    a_bench->m_isWorking = true;
    a_bench->m_food = 0;
    unk3A8 = 0.0f;
    m_shownProgress = 0.0f;
    CallInteractEvent("Start", a_food);
}

// 0x8015D7D4
void IThink_FF_KitchenHand::Update(float a_dt) {
    switch (m_state) {
    case STATE_IDLE:
        StepIdle();
        break;
    case STATE_SCRIPTED_MOVE:
        StepScriptedMove(a_dt);
        break;
    case STATE_MOVE:
        StepMove(a_dt);
        break;
    case STATE_DRINKS:
        StepDrinkBench(a_dt);
        break;
    case STATE_BURGERS:
        StepBurgerBench(a_dt);
        break;
    case STATE_FRIES:
        StepFriesBench(a_dt);
        break;
    case STATE_SERVE_TRAY:
        StepServeTray();
        break;
    case STATE_PICKUP_TRAY:
        StepPickupTray();
        break;
    case STATE_WAIT_FOR_MANAGER:
        StepWaitForManager();
        break;
    }
    UpdateEffects(a_dt);
}

// 0x8015D888
// The stick moves to the next place, the action button uses the one it's at
void IThink_FF_KitchenHand::StepIdle() {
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
                    MoveToNextPlace(false);
                } else {
                    MoveToNextPlace(true);
                }
            }
#if EASIER_ORDER_UP
            // the cancel button takes the last food back off the tray
            if (pad->JustPressed(FF_BUTTON_CANCEL) && m_tray != 0 && m_tray->m_items.m_size > 0) {
                int food;
                GameObject* item = LookUpHandle(m_tray->RemoveFood(&food));
                if (item != 0) {
                    item->Destroy();
                }
            }
#endif
            //! @bug: pressed in the same frame as the stick, the button acts on the place just headed
            //! for: the work starts there, and the move is dropped partway
#if FIX_BUGS
            // Not in the frame the stick starts a move
            if (m_state != STATE_MOVE && pad->JustPressed(FF_BUTTON_ACTION))
#else
            if (pad->JustPressed(FF_BUTTON_ACTION))
#endif
            {
                UsePlace(m_place);
            }
        } else {
            mover->SetFlags(0);
        }
    } else {
        StepComputerPlayer();
    }
    m_animController.BeginUpdate(animate);
    m_anims[m_tray != 0].SetWeight(1.0f);  // ANIM_IDLE or ANIM_TRAY_IDLE
    m_animController.EndUpdate();
}

// 0x8015DA74
// Fills a copy of the first order, now and then a wrong one
void IThink_FF_KitchenHand::StepComputerPlayer() {
    m_targetPlace = -1;
    if (m_order != 0) {
        if (m_tray != 0 && m_tray->Compare(m_order) == 0) {
            if (m_place != PLACE_COUNTER) {
                m_targetPlace = PLACE_COUNTER;
                MoveToNextPlace(false);
                return;
            }
            UsePlace(m_place);
            return;
        }
        if (m_place == PLACE_COUNTER) {
            MoveToNextPlace(true);
            return;
        }
        int food = (m_place + FF_DRINK) % FF_FOOD_COUNT;  // the food of this bench
        int count = 0;
        if (m_tray != 0) {
            count = m_tray->GetCount(food);
        }
        if (count < m_order->GetCount(food)) {
            UsePlace(m_place);
            return;
        }
        MoveToNextPlace(true);
        return;
    }
    IThink_FF_Manager* manager = GetManager();
    if (manager != 0) {
        m_order = manager->CopyFirstOrder();
        if (m_order != 0 && RandRange(0.0f, 1.0f) < m_errorRate) {
            manager->RandomizeOrder(m_order);
        }
    }
}

// 0x8015DBF0
// Walks to the fries bench, the start place, and reports OnScriptStateMoveDone
void IThink_FF_KitchenHand::StepScriptedMove(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    if (m_step == 0) {
        if (m_mustWalkToStart) {
            m_mustWalkToStart = false;
            if (m_place == PLACE_FRIES) {
                m_step++;
                {
                    IScript* script = object->m_script;
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnScriptStateMoveDone", &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        gmCallScript::End();
                    }
                }
            } else {
                Vector3 from(object->m_frame->modelling.pos);
                Vector3 to(m_places[PLACE_FRIES]->m_transform.m_matrix.pos);
                StartMove(&from, &to, m_moveDuration, m_moveStretch, m_moveEase);
            }
        } else if (UpdateMove(a_dt)) {
            //! @bug: m_place isn't set to PLACE_FRIES. No visible effect: the scripts only walk the
            //! players back at half time, and then make new ones
#if FIX_BUGS
            m_place = PLACE_FRIES;
#endif
            RwMatrixTag* matrix = &m_places[PLACE_FRIES]->m_transform.m_matrix;
            PlaceObject(object, matrix);
            m_step++;
            {
                IScript* script = object->m_script;
                if (script != 0 &&
                    gmCallScript::BeginObject("OnScriptStateMoveDone", &script->m_table,
                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            }
        }
    }
    m_animController.BeginUpdate(animate);
    m_anims[ANIM_IDLE].SetWeight(1.0f);
    m_animController.EndUpdate();
}

// 0x8015E0DC
void IThink_FF_KitchenHand::StepMove(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* animate = object->m_animate;
    if (UpdateMove(a_dt)) {
        FF_Place* place = m_places[m_place];
        PlaceObject(object, &place->m_transform.m_matrix);
        {
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnFinishMove", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(m_place);
                gmCallScript::End();
            }
        }
        if (m_state != STATE_SCRIPTED_MOVE) {
            if (m_state == STATE_WAIT_FOR_MANAGER) {
                m_pendingState = STATE_IDLE;
            } else if (m_state != STATE_IDLE) {
                m_state = STATE_IDLE;
            }
        }
    }
    m_animController.BeginUpdate(animate);
    m_anims[m_tray != 0].SetWeight(1.0f);  // ANIM_IDLE or ANIM_TRAY_IDLE
    m_animController.EndUpdate();
}

// 0x8015E3D4
// The bench states: the button fills the gauge, then the food goes on the tray. Cancel stops
void IThink_FF_KitchenHand::StepDrinkBench(float a_dt) {
    AnimControllerEntry* start = &m_anims[ANIM_DRINK_START];
    AnimControllerEntry* idle = &m_anims[ANIM_DRINK_IDLE];
    AnimControllerEntry* action = &m_anims[ANIM_DRINK_ACTION];
    AnimControllerEntry* end = &m_anims[ANIM_DRINK_END];
    if (m_step != 5) {
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
#if EASIER_ORDER_UP
                // the press that started the food is enough
#else
                if (pad->IsHeld(FF_BUTTON_ACTION))
#endif
                {
                    m_drinkBench.m_progressTime += a_dt;
                    if (!m_drinkBench.m_isWorking) {
                        CallInteractEvent("Start", FF_DRINK);
                    }
                    m_drinkBench.m_isWorking = true;
                }
                if (pad->JustPressed(FF_BUTTON_CANCEL)) {
                    if (m_drinkBench.m_food != 0) {
                        m_drinkBench.m_food->Destroy();
                        m_drinkBench.m_food = 0;
                    }
                    if (m_drinkBench.m_isWorking) {
                        CallInteractEvent("End", FF_DRINK);
                    }
                    CallInteractEvent("Cancel", FF_DRINK);
                    ScriptStateEnable(STATE_IDLE, false);
                    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
                    m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
                    m_animController.EndUpdate();
                    return;
                }
            }
        } else {
            m_drinkBench.m_progressTime += a_dt;
            m_drinkBench.m_isWorking = true;
        }
        if (m_step < 3) {
            ReportProgress(m_drinkBench.m_progressTime / m_drinkBench.m_workTime);
        }
    }
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    switch (m_step) {
    case 0:
        start->m_weight = 1.0f;
        if (start->GetPhase() > 0.5f) {
            GameObject* object = GetPlayerObject();
            m_drinkBench.m_food = object->m_world->CreateObject(m_drinkTemplate, 0,
                                                                object->m_zones[0]->m_data->m_name, true);
            Matrix matrix = m_drinkBench.m_food->m_frame->modelling;
            GetPlayerObject()->GetOrCreateHierarchy()->GetBoneMatrix(m_foodBone, &matrix);
            Vector3 position = Vector3(0.0f, 0.07f, 0.1f) + m_foodOffset;
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            PlaceObject(m_drinkBench.m_food, &matrix);
            GetPlayerObject()->GetOrCreateHierarchy()->AddChild(m_drinkBench.m_food->GetOrCreateHierarchy(),
                                                                m_foodBone);
            m_step++;
        }
        break;
    case 1:
        start->m_weight = 1.0f;
        if (start->GetPhase() > 0.9f) {
            action->m_weight = 1.0f;
            m_step++;
        }
        break;
    case 2:
        if (m_drinkBench.m_isWorking) {
            action->m_weight = 1.0f;
            if (action->GetPhase() > 0.9f) {
                idle->m_weight = 1.0f;
                CallInteractEvent("End", FF_DRINK);
                m_drinkBench.m_isWorking = false;
            }
        } else {
            idle->m_weight = 1.0f;
        }
        if (m_drinkBench.m_progressTime >= m_drinkBench.m_workTime) {
            m_step++;
            if (m_drinkBench.m_isWorking) {
                CallInteractEvent("End", FF_DRINK);
            }
        }
        break;
    case 3:
        end->m_weight = 1.0f;
        if (end->GetPhase() > 0.5f) {
            m_drinkBench.m_food->m_hierarchy->RemoveChild();
            if (m_tray != 0) {
                m_tray->AddFood(m_drinkBench.m_food, FF_DRINK);
            }
            m_drinkBench.m_food = 0;
            m_step++;
        }
        break;
    case 4:
        end->m_weight = 1.0f;
        if (end->GetPhase() > 0.9f) {
            m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
            m_step++;
            m_collectTime = 0.0f;
            GameObject* object = GetPlayerObject();
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnFoodCollect", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(FF_DRINK);
                gmCallScript::End();
            }
        }
        break;
    case 5:
        m_collectTime += a_dt;
        m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
        if (m_collectTime > m_collectDelay) {
            ScriptStateEnable(STATE_IDLE, false);
        }
        break;
    }
    m_animController.EndUpdate();
}

// 0x8015EC28
// Unlike at the other benches, the burger appears when the time's up
void IThink_FF_KitchenHand::StepBurgerBench(float a_dt) {
    AnimControllerEntry* start = &m_anims[ANIM_BURGER_START];
    AnimControllerEntry* idle = &m_anims[ANIM_BURGER_IDLE];
    AnimControllerEntry* action = &m_anims[ANIM_BURGER_ACTION];
    AnimControllerEntry* end = &m_anims[ANIM_BURGER_END];
    if (m_step != 4) {
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
#if EASIER_ORDER_UP
                // the press that started the food is enough
#else
                if (pad->IsHeld(FF_BUTTON_ACTION))
#endif
                {
                    m_burgerBench.m_progressTime += a_dt;
                    if (!m_burgerBench.m_isWorking) {
                        CallInteractEvent("Start", FF_BURGER);
                    }
                    m_burgerBench.m_isWorking = true;
                }
                if (pad->JustPressed(FF_BUTTON_CANCEL)) {
                    if (m_burgerBench.m_food != 0) {
                        m_burgerBench.m_food->Destroy();
                        m_burgerBench.m_food = 0;
                    }
                    if (m_burgerBench.m_isWorking) {
                        CallInteractEvent("End", FF_BURGER);
                    }
                    CallInteractEvent("Cancel", FF_BURGER);
                    ScriptStateEnable(STATE_IDLE, false);
                    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
                    m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
                    m_animController.EndUpdate();
                    return;
                }
            }
        } else {
            m_burgerBench.m_progressTime += a_dt;
            m_burgerBench.m_isWorking = true;
        }
        if (m_step < 2) {
            ReportProgress(m_burgerBench.m_progressTime / m_burgerBench.m_workTime);
        }
    }
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    switch (m_step) {
    case 0:
        start->m_weight = 1.0f;
        if (start->GetPhase() > 0.9f) {
            action->m_weight = 1.0f;
            m_step++;
        }
        break;
    case 1:
        if (m_burgerBench.m_isWorking) {
            action->m_weight = 1.0f;
            if (action->GetPhase() > 0.9f) {
                idle->m_weight = 1.0f;
                CallInteractEvent("End", FF_BURGER);
                m_burgerBench.m_isWorking = false;
            }
        } else {
            idle->m_weight = 1.0f;
        }
        if (m_burgerBench.m_progressTime >= m_burgerBench.m_workTime) {
            GameObject* object = GetPlayerObject();
            m_burgerBench.m_food = object->m_world->CreateObject(m_burgerTemplate, 0,
                                                                 object->m_zones[0]->m_data->m_name, true);
            Matrix matrix = m_burgerBench.m_food->m_frame->modelling;
            GetPlayerObject()->GetOrCreateHierarchy()->GetBoneMatrix(m_foodBone, &matrix);
            Vector3 position = Vector3(0.0f, 0.13f, 0.07f) + m_foodOffset;
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            PlaceObject(m_burgerBench.m_food, &matrix);
            GetPlayerObject()->GetOrCreateHierarchy()->AddChild(m_burgerBench.m_food->GetOrCreateHierarchy(),
                                                                m_foodBone);
            m_step++;
            if (m_burgerBench.m_isWorking) {
                CallInteractEvent("End", FF_BURGER);
            }
        }
        break;
    case 2:
        end->m_weight = 1.0f;
        if (end->GetPhase() > 0.5f) {
            m_burgerBench.m_food->m_hierarchy->RemoveChild();
            if (m_tray != 0) {
                m_tray->AddFood(m_burgerBench.m_food, FF_BURGER);
            }
            m_burgerBench.m_food = 0;
            m_step++;
        }
        break;
    case 3:
        end->m_weight = 1.0f;
        if (end->GetPhase() > 0.9f) {
            m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
            m_step++;
            m_collectTime = 0.0f;
            GameObject* object = GetPlayerObject();
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnFoodCollect", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(FF_BURGER);
                gmCallScript::End();
            }
        }
        break;
    case 4:
        m_collectTime += a_dt;
        m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
        if (m_collectTime > m_collectDelay) {
            ScriptStateEnable(STATE_IDLE, false);
        }
        break;
    }
    m_animController.EndUpdate();
}

// 0x8015F42C
void IThink_FF_KitchenHand::StepFriesBench(float a_dt) {
    AnimControllerEntry* start = &m_anims[ANIM_FRIES_START];
    AnimControllerEntry* idle = &m_anims[ANIM_FRIES_IDLE];
    AnimControllerEntry* action = &m_anims[ANIM_FRIES_ACTION];
    AnimControllerEntry* end = &m_anims[ANIM_FRIES_END];
    if (m_step != 5) {
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
#if EASIER_ORDER_UP
                // the press that started the food is enough
#else
                if (pad->IsHeld(FF_BUTTON_ACTION))
#endif
                {
                    m_friesBench.m_progressTime += a_dt;
                    if (!m_friesBench.m_isWorking) {
                        CallInteractEvent("Start", FF_FRIES);
                    }
                    m_friesBench.m_isWorking = true;
                }
                if (pad->JustPressed(FF_BUTTON_CANCEL)) {
                    if (m_friesBench.m_food != 0) {
                        m_friesBench.m_food->Destroy();
                        m_friesBench.m_food = 0;
                    }
                    if (m_friesBench.m_isWorking) {
                        CallInteractEvent("End", FF_FRIES);
                    }
                    CallInteractEvent("Cancel", FF_FRIES);
                    ScriptStateEnable(STATE_IDLE, false);
                    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
                    m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
                    m_animController.EndUpdate();
                    return;
                }
            }
        } else {
            m_friesBench.m_progressTime += a_dt;
            m_friesBench.m_isWorking = true;
        }
        if (m_step < 3) {
            ReportProgress(m_friesBench.m_progressTime / m_friesBench.m_workTime);
        }
    }
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    switch (m_step) {
    case 0:
        start->m_weight = 1.0f;
        if (start->GetPhase() > 0.5f) {
            GameObject* object = GetPlayerObject();
            m_friesBench.m_food = object->m_world->CreateObject(m_friesTemplate, 0,
                                                                object->m_zones[0]->m_data->m_name, true);
            Matrix matrix = m_friesBench.m_food->m_frame->modelling;
            GetPlayerObject()->GetOrCreateHierarchy()->GetBoneMatrix(m_foodBone, &matrix);
            Vector3 position = Vector3(0.0f, 0.06f, 0.1f) + m_foodOffset;
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            PlaceObject(m_friesBench.m_food, &matrix);
            GetPlayerObject()->GetOrCreateHierarchy()->AddChild(m_friesBench.m_food->GetOrCreateHierarchy(),
                                                                m_foodBone);
            m_step++;
        }
        break;
    case 1:
        start->m_weight = 1.0f;
        if (start->GetPhase() > 0.9f) {
            action->m_weight = 1.0f;
            m_step++;
        }
        break;
    case 2:
        if (m_friesBench.m_isWorking) {
            action->m_weight = 1.0f;
            if (action->GetPhase() > 0.9f) {
                idle->m_weight = 1.0f;
                CallInteractEvent("End", FF_FRIES);
                m_friesBench.m_isWorking = false;
            }
        } else {
            idle->m_weight = 1.0f;
        }
        if (m_friesBench.m_progressTime >= m_friesBench.m_workTime) {
            m_step++;
            if (m_friesBench.m_isWorking) {
                CallInteractEvent("End", FF_FRIES);
            }
        }
        break;
    case 3:
        end->m_weight = 1.0f;
        if (end->GetPhase() > 0.5f) {
            m_friesBench.m_food->m_hierarchy->RemoveChild();
            if (m_tray != 0) {
                m_tray->AddFood(m_friesBench.m_food, FF_FRIES);
            }
            m_friesBench.m_food = 0;
            m_step++;
        }
        break;
    case 4:
        end->m_weight = 1.0f;
        if (end->GetPhase() > 0.9f) {
            m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
            m_step++;
            m_collectTime = 0.0f;
            GameObject* object = GetPlayerObject();
            IScript* script = object->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnFoodCollect", &script->m_table, script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)object;
                gmCallScript::AddParamInt(FF_FRIES);
                gmCallScript::End();
            }
        }
        break;
    case 5:
        m_collectTime += a_dt;
        m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
        if (m_collectTime > m_collectDelay) {
            ScriptStateEnable(STATE_IDLE, false);
        }
        break;
    }
    m_animController.EndUpdate();
}

// 0x8015FC7C
// Halfway through the animation the manager gets the tray and says whether it's right
void IThink_FF_KitchenHand::StepServeTray() {
    GameObject* object = GetPlayerObject();
    m_animController.BeginUpdate(object->m_animate);
    AnimControllerEntry* serve = &m_anims[ANIM_TRAY_SERVE];
    if (m_step == 0) {
        if (serve->GetPhase() > 0.5f) {
            m_step++;
            if (m_tray != 0) {
                GameObject* tray = LookUpHandle(m_tray->m_object);
                if (tray != 0) {
                    tray->m_hierarchy->RemoveChild();
                    IThink_FF_Manager* manager = GetManager();
                    if (manager != 0) {
                        GameObject* self = GetPlayerObject();
                        IScript* script = self->m_script;
                        if (manager->ReceiveTray(m_tray)) {
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnServeTray", &script->m_table,
                                                          script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)self;
                                gmCallScript::End();
                            }
                        } else {
                            if (script != 0 && gmCallScript::BeginObject("OnTryServeWrongTray", &script->m_table,
                                                                         script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)self;
                                gmCallScript::End();
                            }
                        }
                        if (m_order != 0) {
                            delete m_order;
                            m_order = 0;
                        }
                        m_tray = 0;
                    }
                }
            }
        }
    } else if (serve->GetPhase() > 0.9f) {
        m_anims[ANIM_IDLE].SetWeight(1.0f);
        ScriptStateEnable(STATE_IDLE, false);
    }
    serve->m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x801601DC
// Halfway through the animation an empty tray is in its hand, then it goes on to its bench
void IThink_FF_KitchenHand::StepPickupTray() {
    GameObject* object = GetPlayerObject();
    m_animController.BeginUpdate(object->m_animate);
    AnimControllerEntry* pickup = &m_anims[ANIM_TRAY_PICKUP];
    if (m_step == 0) {
        if (pickup->GetPhase() > 0.5f) {
            m_step++;
            IThink_FF_Manager* manager = GetManager();
            if (manager != 0) {
                m_tray = manager->CreateTray();
                if (m_tray != 0) {
                    GameObject* tray = LookUpHandle(m_tray->m_object);
                    if (tray != 0) {
                        RenderMatrix matrix = m_trayOffset;
                        GetPlayerObject()->GetOrCreateHierarchy()->GetBoneMatrix(m_trayBone, &matrix.m_matrix);
                        PlaceObject(tray, &matrix.m_matrix);
                        GetPlayerObject()->GetOrCreateHierarchy()->AddChild(tray->GetOrCreateHierarchy(), m_trayBone);
                    }
                    {
                        GameObject* self = GetPlayerObject();
                        IScript* script = self->m_script;
                        if (script != 0 &&
                            gmCallScript::BeginObject("OnGetTray", &script->m_table, script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)self;
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
    } else if (pickup->GetPhase() > 0.9f) {
        m_anims[ANIM_TRAY_IDLE].SetWeight(1.0f);
        ScriptStateEnable(m_stateAfterPickup, false);
    }
    pickup->m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80160820
// Picks up a tray first if it has none; OnWrongState if it can't (tray full, no order, nothing to serve)
void IThink_FF_KitchenHand::UsePlace(int a_place) {
    bool canUse = false;
    int nextState = STATE_IDLE;
    int maxItems = 3;
    IThink_FF_Manager* manager = GetManager();
    if (manager != 0) {
        maxItems = manager->m_maxOrderSize;
    }
    switch (a_place) {
    case PLACE_DRINKS:
        if (m_tray != 0) {
            if ((int)m_tray->m_items.m_size < maxItems) {
                canUse = true;
                nextState = STATE_DRINKS;
            }
        } else if (manager != 0 && manager->HasOrder()) {
            canUse = true;
            m_stateAfterPickup = STATE_DRINKS;
            nextState = STATE_PICKUP_TRAY;
        }
        break;
    case PLACE_BURGERS:
        if (m_tray != 0) {
            if ((int)m_tray->m_items.m_size < maxItems) {
                canUse = true;
                nextState = STATE_BURGERS;
            }
        } else if (manager != 0 && manager->HasOrder()) {
            canUse = true;
            m_stateAfterPickup = STATE_BURGERS;
            nextState = STATE_PICKUP_TRAY;
        }
        break;
    case PLACE_FRIES:
        if (m_tray != 0) {
            if ((int)m_tray->m_items.m_size < maxItems) {
                canUse = true;
                nextState = STATE_FRIES;
            }
        } else if (manager != 0 && manager->HasOrder()) {
            canUse = true;
            m_stateAfterPickup = STATE_FRIES;
            nextState = STATE_PICKUP_TRAY;
        }
        break;
    case PLACE_COUNTER:
        if (m_tray != 0 && (int)m_tray->m_items.m_size > 0) {
            canUse = true;
            nextState = STATE_SERVE_TRAY;
        }
        break;
    }
    if (canUse) {
        ScriptStateEnable(nextState, false);
        return;
    }
    {
        IThinkPlayerObject* object = GetPlayerObject();
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnWrongState", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::End();
        }
    }
}

// 0x80160DE4
void IThink_FF_KitchenHand::MoveToNextPlace(bool a_back) {
    if (a_back && m_place == PLACE_DRINKS) {
        return;
    }
    if (!a_back && m_place == PLACE_COUNTER) {
        return;
    }
    m_previousPlace = m_place;
    int from = m_place;
    if (a_back) {
        m_place--;
    } else {
        m_place++;
    }
    Vector3 start(m_places[from]->m_transform.m_matrix.pos);
    Vector3 end(m_places[m_place]->m_transform.m_matrix.pos);
    StartMove(&start, &end, m_moveDuration, m_moveStretch, m_moveEase);
    {
        IThinkPlayerObject* object = GetPlayerObject();
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnStartMove", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(from);
            gmCallScript::End();
        }
    }
    if (m_state == STATE_WAIT_FOR_MANAGER) {
        m_pendingState = STATE_MOVE;
        return;
    }
    IMove* mover = GetPlayerObject()->m_move;
    if (m_state != STATE_MOVE) {
        mover->SetScriptFlags(MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
        m_state = STATE_MOVE;
    }
}

// 0x80161134
void IThink_FF_KitchenHand::CallInteractEvent(const char* a_what, int a_food) {
    char name[64];
    sprintf(name, "On%sInteract", a_what);
    {
        GameObject* object = GetPlayerObject();
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject(name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamInt(a_food);
            gmCallScript::End();
        }
    }
}

// 0x801613A0
// Sends the gauge's progress (0 to 1) each time it grows by a tenth
void IThink_FF_KitchenHand::ReportProgress(float a_progress) {
    if (a_progress - m_shownProgress > 0.1f) {
        m_shownProgress = a_progress;
        GameObject* object = GetPlayerObject();
        IScript* script = object->m_script;
        if (script != 0 &&
            gmCallScript::BeginObject("OnInteractUpdate", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)object;
            gmCallScript::AddParamFloat(Clamp(a_progress, g_ffGaugeMin, g_ffGaugeMax));
            gmCallScript::End();
        }
    }
}

// Those played once are blended out over a twentieth of a second
static inline void SetAnimation(AnimControllerEntry& a_anim, int a_flags, const char* a_name) {
    a_anim.m_flags = a_flags;
    a_anim.m_name = a_name;
    if (a_flags == ANIM_BLEND_OUT_AFTER) {
        a_anim.m_fadeOutTime = 0.05f;
    }
}

// 0x80161658
void IThink_FF_KitchenHand::NameAnimations() {
    SetAnimation(m_anims[ANIM_IDLE], ANIM_CYCLE, "Idle");
    SetAnimation(m_anims[ANIM_TRAY_IDLE], ANIM_CYCLE, "TrayIdle");
    SetAnimation(m_anims[ANIM_TRAY_THROW], ANIM_BLEND_OUT_AFTER, "TrayThrow");
    SetAnimation(m_anims[ANIM_TRAY_PICKUP], ANIM_BLEND_OUT_AFTER, "TrayPickup");
    SetAnimation(m_anims[ANIM_TRAY_SERVE], ANIM_BLEND_OUT_AFTER, "TrayServe");
    SetAnimation(m_anims[ANIM_BURGER_START], ANIM_BLEND_OUT_AFTER, "BurgerStart");
    SetAnimation(m_anims[ANIM_BURGER_IDLE], ANIM_CYCLE, "BurgerIdle");
    SetAnimation(m_anims[ANIM_BURGER_ACTION], ANIM_CYCLE, "BurgerAction");
    SetAnimation(m_anims[ANIM_BURGER_END], ANIM_BLEND_OUT_AFTER, "BurgerEnd");
    SetAnimation(m_anims[ANIM_FRIES_START], ANIM_BLEND_OUT_AFTER, "FriesStart");
    SetAnimation(m_anims[ANIM_FRIES_IDLE], ANIM_CYCLE, "FriesIdle");
    SetAnimation(m_anims[ANIM_FRIES_ACTION], ANIM_CYCLE, "FriesAction");
    SetAnimation(m_anims[ANIM_FRIES_END], ANIM_BLEND_OUT_AFTER, "FriesEnd");
    SetAnimation(m_anims[ANIM_DRINK_START], ANIM_BLEND_OUT_AFTER, "DrinkStart");
    SetAnimation(m_anims[ANIM_DRINK_IDLE], ANIM_CYCLE, "DrinkIdle");
    SetAnimation(m_anims[ANIM_DRINK_ACTION], ANIM_CYCLE, "DrinkAction");
    SetAnimation(m_anims[ANIM_DRINK_END], ANIM_BLEND_OUT_AFTER, "DrinkEnd");
}

// The think part of a script thread's object (NULL if it isn't a cook)
static inline IThink_FF_KitchenHand* GetKitchenHand(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_FF_KITCHEN_HAND) {
        return 0;
    }
    return static_cast<IThink_FF_KitchenHand*>(object->m_think);
}

// 0x801618A4
// FF_KitchenHand_ScriptStateEnable(enable, moveToStart)
int gmfFF_KitchenHand_ScriptStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_FF_KitchenHand* cook = GetKitchenHand(a_thread);
    if (cook == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    GM_INT_PARAM(moveToStart, 1, 0);
    if (enable == 0) {
        cook->ScriptStateEnable(IThink_FF_KitchenHand::STATE_IDLE, false);
    } else {
        if (moveToStart == 1) {
            cook->m_mustWalkToStart = true;
            cook->m_step = 0;
        } else {
            cook->m_mustWalkToStart = false;
            cook->m_step = 1;
        }
        cook->ScriptStateEnable(IThink_FF_KitchenHand::STATE_SCRIPTED_MOVE, false);
    }
    return GM_OK;
}

// 0x801619F4
// FF_KitchenHand_GetManagerName(); no script calls it
int gmfFF_KitchenHand_GetManagerName(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_FF_KitchenHand* cook = GetKitchenHand(a_thread);
    if (cook == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushNewString(cook->m_managerName);
    return GM_OK;
}

gmFunctionEntry s_FF_KitchenHandLib[] = {
    {"FF_KitchenHand_ScriptStateEnable", gmfFF_KitchenHand_ScriptStateEnable},
    {"FF_KitchenHand_GetManagerName", gmfFF_KitchenHand_GetManagerName},
};

// 0x80161AE0
void BindFFKitchenHandLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FF_KitchenHandLib, ARRAY_SIZE(s_FF_KitchenHandLib));
}

// 0x80161B10
IThink_FF_Manager* IThink_FF_KitchenHand::GetManager() {
    GameObject* object = LookUpHandle(m_manager);
    if (object != 0) {
        return static_cast<IThink_FF_Manager*>(object->m_think);
    }
    return 0;
}
