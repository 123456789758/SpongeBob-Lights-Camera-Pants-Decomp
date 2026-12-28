// Weight & Sea: The player's think part: walking about by the pad or the computer, collecting
// weights, loading them on its lifter's bar, stopping the boost bar with its partner, and the
// IThink_WS_Player script functions. Those script function names are real (scripts); the other names
// and the file name are made up.

#include "game/minigames/goolagoon/weightandsea/IThink_WS_Player.h"
#include "game/rendering/Viewport.h"
#include "game/UnlockIds.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/Vector3Normalize.h"
#include "game/system/ScriptParams.h"
#include <math.h>
#include <new>

// The button that picks up, loads, drops and stops the boost bar, through the pad's button map
static const int BUTTON_ACTION = 0x4D;  // A

// The think part of the object (NULL if it isn't a player)
inline IThink_WS_Player* WS_GetPlayer(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_WS_PLAYER) {
        return 0;
    }
    return static_cast<IThink_WS_Player*>(a_object->m_think);
}

inline Vector3::Vector3() {}

// How far through its animation the entry is (0 if it isn't playing one)
inline float WS_GetAnimPhase(const AnimControllerEntry& a_entry) {
    return a_entry.m_blend != 0 ? a_entry.m_blend->GetPhase() : 0.0f;
}

// 0x801A5D60
IThink_WS_Player::~IThink_WS_Player() {
}

inline IThink_WS_Player::IThink_WS_Player()
    : m_carrySpeed(1.0f),
      m_grabPos(0.0f, 0.0f, 0.0f),
      m_weightSize(0),
      m_side(-1),
      m_isCarrying(false),
      m_isInZone(false),
      m_grabStep(0),
      m_dropStep(0),
      m_loadStep(0),
      m_loadSide(0),
      m_liftStep(0),
      m_liftSide(0),
      m_boostLevel(0.0f),
      m_boostDirection(1.0f),
      m_boostStop(-1.0f),
      m_boostCount(0),
      m_botStopLevel(0.0f),
      m_fetchTime(0.0f) {
    // so that m_state is set, and the factory's ScriptedStateEnable(STATE_WALKING) is a change
#if AVOID_UB
    m_state = STATE_SCRIPTED;
#endif
}

// 0x801A5DE4
IThink_WS_Player* CreateIThink_WS_Player(GameObject* a_object, IThink_WS_PlayerData* a_data) {
    IThink_WS_Player* player = (IThink_WS_Player*)MemAlloc(sizeof(IThink_WS_Player), 0);
    new (player) IThink_WS_Player;
    player->SetOwner(a_object);
    player->SetUp(a_data, true);
    player->ScriptedStateEnable(IThink_WS_Player::STATE_WALKING);
    player->m_lifterName = a_data->m_lifterName;
    player->m_otherLifterName = a_data->m_otherLifterName;
    player->m_managerName = a_data->m_managerName;
    player->m_leftWristBone = a_data->m_leftWristBone;
    player->m_rightWristBone = a_data->m_rightWristBone;
    player->m_chestBone = a_data->m_chestBone;
    player->m_grabPoint = a_data->m_grabPoint;
    player->m_dropPoint = a_data->m_dropPoint;
    player->m_loadPoint = a_data->m_loadPoint;
    BindIThinkWSPlayerLib(g_scriptMachine);
    return player;
}

// 0x801A5F9C
void IThink_WS_Player::Release() {
    this->~IThink_WS_Player();
    MemFree(this);
}

// 0x801A5FE0
// Finds the lifters and the manager, and tells the manager about itself
bool IThink_WS_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    GameObject* object = GetPlayerObject()->m_world->FindObject(m_lifterName);
    if (object != 0) {
        m_handles.m_lifter = object;
    }
    object = GetPlayerObject()->m_world->FindObject(m_otherLifterName);
    if (object != 0) {
        m_handles.m_otherLifter = object;
    }
    object = GetPlayerObject()->m_world->FindObject(m_managerName);
    if (object != 0) {
        m_handles.m_manager = object;
        if (object->GetType() == GOT_WS_MANAGER) {
            IThink_WS_Manager* manager = static_cast<IThink_WS_Manager*>(object->m_think);
            manager->AddPlayer(GameObjectHandle(GetPlayerObject()));
        }
    }
    return result;
}

// 0x801A60C8
void IThink_WS_Player::ScriptedStateEnable(int a_state) {
    if (a_state != m_state) {
        IMoveBiPed* mover = GetMover();
        mover->SetTopSpeed(0.0f);
        mover->SetFlags(0);
        switch (m_state) {
        case STATE_SCRIPTED:
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            break;
        }
        switch (a_state) {
        case STATE_WALKING:
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            break;
        case STATE_SCRIPTED: {
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            float speed;
            if (m_anims[ANIM_RUN].m_anim != 0) {
                speed = m_anims[ANIM_RUN].m_anim->m_motionSpeed;
            } else {
                speed = 0.0f;
            }
            mover->SetTopSpeed(speed);
            break;
        }
        case STATE_GRABBING:
            m_grabStep = 0;
            break;
        case STATE_DROPPING:
            m_dropStep = 0;
            break;
        case STATE_LOADING:
            m_loadStep = 0;
            break;
        case STATE_LIFTING:
            m_liftStep = 0;
            break;
        }
        m_state = a_state;
    }
}

// 0x801A6238
void IThink_WS_Player::Update(float a_dt) {
    switch (m_state) {
    case STATE_WALKING:
        UpdateWalking(a_dt);
        break;
    case STATE_SCRIPTED:
        UpdateScripted(a_dt);
        break;
    case STATE_GRABBING:
        UpdateGrabbing(a_dt);
        break;
    case STATE_DROPPING:
        UpdateDropping(a_dt);
        break;
    case STATE_LOADING:
        UpdateLoading(a_dt);
        break;
    case STATE_LIFTING:
        UpdateLifting(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x801A62E8
// Walking about by the pad or the computer: the button picks up a weight, loads it at its end of the
// bar or drops it, and a lifter that's ready is lifted with
void IThink_WS_Player::UpdateWalking(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    anim = object->m_animate;
    if (m_side < 0) {
        GameObject* lifterObject = GetObject(m_handles.m_lifter);
        if (lifterObject != 0 && lifterObject->GetType() == GOT_WS_LIFTER) {
            m_side = static_cast<IThink_WS_Lifter*>(lifterObject->m_think)->GetNearerSide(object);
            if (m_side >= 0) {
                CallScript("SetLifterZone", lifterObject, m_side);
            }
        }
    } else {
        UpdateTopSpeed(&m_anims[ANIM_RUN]);
        if (m_padIndex >= 0) {
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            ViewportManager* views = g_viewportManager;
            Viewport* view = views->GetViewport(m_viewIndex);
            Camera* camera = view != 0 ? view->GetCamera() : 0;
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                float x = pad->GetAxis(0) / 127.0f;
                float y = pad->GetAxis(1) / 127.0f;
                if (camera != 0) {
                    RwMatrixTag* matrix = RwFrameGetLTM(camera->m_frame);
                    Vector3 at(matrix->at);
                    Vector3 right(matrix->right);
                    Vector3 direction(0.0f, 0.0f, 0.0f);
                    Vector3 flat = at;
                    flat.y = 0.0f;
                    SetUnitLength(flat);
                    flat *= -y;
                    direction += flat;
                    flat = right;
                    flat.y = 0.0f;
                    SetUnitLength(flat);
                    flat *= -x;
                    direction += flat;
                    direction *= m_topSpeed;
                    if (m_isCarrying) {
                        direction *= m_carrySpeed;
                    }
                    float playSpeed = m_animController.m_playSpeed;
                    float speed = playSpeed * Length(direction);
                    float maxSpeed = m_topSpeed * playSpeed;
                    if (speed > maxSpeed) {
                        speed = maxSpeed;
                    }
                    if (speed < m_topSpeed / 10.0f) {
                        speed = 0.0f;
                    }
                    SetUnitLength(direction);
                    mover->SetTopSpeed(speed);
                    if (speed > 0.000001f) {
                        mover->SetTarget(&direction);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                    } else {
                        mover->SetFlags(0);
                    }
                    if (pad->JustPressed(BUTTON_ACTION)) {
                        if (m_isCarrying) {
                            bool drop = true;
                            GameObject* lifterObject = GetObject(m_handles.m_lifter);
                            if (lifterObject != 0 && lifterObject->GetType() == GOT_WS_LIFTER) {
                                m_loadSide =
                                    static_cast<IThink_WS_Lifter*>(lifterObject->m_think)->GetSideAt(object);
                                if (m_loadSide == m_side) {
                                    ScriptedStateEnable(STATE_LOADING);
                                    drop = false;
                                }
                            }
                            if (drop) {
                                ScriptedStateEnable(STATE_DROPPING);
                            }
                        } else {
                            GameObject* managerObject = GetObject(m_handles.m_manager);
                            if (managerObject != 0 && managerObject->GetType() == GOT_WS_MANAGER &&
                                static_cast<IThink_WS_Manager*>(managerObject->m_think)
                                        ->FindWeightNear(object) != 0) {
                                ScriptedStateEnable(STATE_GRABBING);
                            }
                        }
                    }
                }
            } else {
                mover->SetFlags(0);
            }
        } else {
            UpdateBot(a_dt);
        }
        if (!m_isCarrying) {
            GameObject* lifterObject = GetObject(m_handles.m_lifter);
            if (lifterObject != 0 && lifterObject->GetType() == GOT_WS_LIFTER) {
                IThink_WS_Lifter* lifter = static_cast<IThink_WS_Lifter*>(lifterObject->m_think);
                m_liftSide = lifter->GetSideAt(object);
                if (m_liftSide == m_side && lifter->IsReady()) {
                    ScriptedStateEnable(STATE_LIFTING);
                    CallScript("OnReadyForLift");
                }
            }
        }
        GameObject* lifterObject = GetObject(m_handles.m_lifter);
        GameObject* otherLifterObject = GetObject(m_handles.m_otherLifter);
        if (lifterObject != 0 && lifterObject->GetType() == GOT_WS_LIFTER) {
            IThink_WS_Lifter* lifter = static_cast<IThink_WS_Lifter*>(lifterObject->m_think);
            if (m_padIndex >= 0) {
                lifter->PushAway(object, lifterObject, m_side);
            }
            if (m_side == lifter->GetSideAt(object)) {
                if (!m_isInZone) {
                    CallScript("OnEnterLifterZone", lifterObject, m_side);
                }
                m_isInZone = true;
            } else {
                if (m_isInZone) {
                    CallScript("OnLeaveLifterZone", lifterObject, m_side);
                }
                m_isInZone = false;
            }
        }
        if (m_padIndex >= 0 && otherLifterObject != 0 && otherLifterObject->GetType() == GOT_WS_LIFTER) {
            static_cast<IThink_WS_Lifter*>(otherLifterObject->m_think)->PushAway(object, lifterObject, m_side);
        }
        m_animController.BeginUpdate(anim);
        PlayMoveAnims(mover, anim);
        m_animController.EndUpdate();
    }
}

// 0x801A7044
// Keeps the animations matched to the script's movement
void IThink_WS_Player::UpdateScripted(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    m_animController.BeginUpdate(anim);
    PlayMoveAnims(mover, anim);
    m_animController.EndUpdate();
}

// 0x801A70B4
// Faces the weight, plays the grab and takes the weight part-way through it
void IThink_WS_Player::UpdateGrabbing(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetFlags(0);
    mover->SetSpeed(0.0f);
    GameObject* managerObject = GetObject(m_handles.m_manager);
    IThink_WS_Manager* manager = 0;
    GameObject* weight = 0;
    if (managerObject != 0 && managerObject->GetType() == GOT_WS_MANAGER) {
        manager = static_cast<IThink_WS_Manager*>(managerObject->m_think);
        weight = manager->FindWeightNear(object);
    }
    if (weight != 0 && !m_isCarrying) {
        Vector3 toWeight(weight->m_frame->modelling.pos);
        if (m_padIndex >= 0) {
            toWeight -= Vector3(object->m_frame->modelling.pos);
        }
        mover->SetTarget(&toWeight);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
    }
    switch (m_grabStep) {
    case 0:
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_GRAB].m_weight = 1.0f;
        m_animController.EndUpdate();
        m_grabStep = 1;
        break;
    case 1: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_GRAB].m_weight = 1.0f;
        m_animController.EndUpdate();
        if (WS_GetAnimPhase(m_anims[ANIM_GRAB]) > m_grabPoint) {
            m_grabStep = 2;
            if (weight != 0) {
                m_isCarrying = manager->GrabWeight(object, m_leftWristBone, m_rightWristBone, m_chestBone, weight,
                                                   &m_weightSize);
                // An easier player carries it as if it were one size lighter, a harder one heavier
                if (m_difficulty < 0.33f) {
                    m_weightSize--;
                    if (m_weightSize < 0) {
                        m_weightSize = 0;
                    }
                } else if (m_difficulty > 0.66f) {
                    m_weightSize++;
                    if (m_weightSize > 2) {
                        m_weightSize = 2;
                    }
                }
                m_carrySpeed = manager->m_settings.m_carrySpeeds[m_weightSize];
                CallScript("OnGrabWeight", weight);
                m_grabPos = object->m_frame->modelling.pos;
                m_fetchTime = 0.0f;
            }
        }
        break;
    }
    case 2:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_GRAB].m_weight = 1.0f;
        if (WS_GetAnimPhase(m_anims[ANIM_GRAB]) > 0.975f) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            ScriptedStateEnable(STATE_WALKING);
        }
        m_animController.EndUpdate();
        break;
    default:
        ScriptedStateEnable(STATE_WALKING);
        break;
    }
}

// 0x801A7520
// Plays the drop and lets the weight go part-way through it
void IThink_WS_Player::UpdateDropping(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetFlags(0);
    mover->SetSpeed(0.0f);
    switch (m_dropStep) {
    case 0:
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_DROP].m_weight = 1.0f;
        m_animController.EndUpdate();
        m_dropStep = 1;
        break;
    case 1: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_DROP].m_weight = 1.0f;
        m_animController.EndUpdate();
        if (WS_GetAnimPhase(m_anims[ANIM_DROP]) > m_dropPoint) {
            m_dropStep = 2;
            GameObject* managerObject = GetObject(m_handles.m_manager);
            if (managerObject != 0 && managerObject->GetType() == GOT_WS_MANAGER) {
                GameObject* weight = static_cast<IThink_WS_Manager*>(managerObject->m_think)->DropWeight(object);
                m_isCarrying = false;
                CallScript("OnDropWeight", weight);
            }
        }
        break;
    }
    case 2:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_DROP].m_weight = 1.0f;
        if (WS_GetAnimPhase(m_anims[ANIM_DROP]) > 0.975f) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            ScriptedStateEnable(STATE_WALKING);
        }
        m_animController.EndUpdate();
        break;
    default:
        ScriptedStateEnable(STATE_WALKING);
        break;
    }
}

// 0x801A7840
// Steps to the end of the bar, plays the load and puts the weight on it, then tells the script
// whether it was one of a loadout's (and if not, which letter would be)
void IThink_WS_Player::UpdateLoading(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    Vector3 pos(object->m_frame->modelling.pos);
    IThink_WS_Lifter* lifter = 0;
    GameObject* lifterObject = GetObject(m_handles.m_lifter);
    if (lifterObject != 0 && lifterObject->GetType() == GOT_WS_LIFTER) {
        lifter = static_cast<IThink_WS_Lifter*>(lifterObject->m_think);
        if (lifter->GetSideAt(object) == 0) {
            lifter = 0;
        }
    }
    if (lifter == 0) {
        ScriptedStateEnable(STATE_WALKING);
    } else {
        Vector3 end;
        Vector3 centre;
        lifter->GetSidePositions(m_loadSide, &end, &centre);
        if (m_loadStep != 4) {
            Vector3 toEnd = end - pos;
            toEnd.y = 0.0f;
            mover->MoveBy(&toEnd, 0);
        }
        if (m_padIndex >= 0) {
            centre -= pos;
        }
        switch (m_loadStep) {
        case 0:
            mover->SetFlags(0);
            mover->SetSpeed(0.0f);
            mover->SetTarget(&centre);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            m_loadStep = 1;
            break;
        case 1:
            if (mover->GetFlags() == 0) {
                GameObject* weight = 0;
                GameObject* managerObject = GetObject(m_handles.m_manager);
                if (managerObject != 0 && managerObject->GetType() == GOT_WS_MANAGER) {
                    weight = static_cast<IThink_WS_Manager*>(managerObject->m_think)->GetHeldWeight(object);
                }
                if (weight != 0) {
                    m_loadStep = 2;
                    CallScript("OnLoadWeightStart", weight, lifterObject);
                } else {
                    ScriptedStateEnable(STATE_WALKING);
                }
            }
            mover->SetTarget(&centre);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            PlayMoveAnims(mover, anim);
            break;
        case 2:
            m_animController.BeginUpdate(anim);
            m_animController.FadeOutAll(0.01f);
            m_anims[ANIM_LOAD].m_weight = 1.0f;
            m_animController.EndUpdate();
            m_loadStep = 3;
            break;
        case 3:
            m_animController.BeginUpdate(anim);
            m_anims[ANIM_LOAD].m_weight = 1.0f;
            m_animController.EndUpdate();
            if (WS_GetAnimPhase(m_anims[ANIM_LOAD]) > m_loadPoint) {
                m_loadStep = 4;
                GameObject* managerObject = GetObject(m_handles.m_manager);
                if (managerObject != 0 && managerObject->GetType() == GOT_WS_MANAGER) {
                    GameObject* weight =
                        static_cast<IThink_WS_Manager*>(managerObject->m_think)->DropWeight(object);
                    m_isCarrying = false;
                    if (weight != 0) {
                        GameObject* ownLifterObject = GetObject(m_handles.m_lifter);
                        if (ownLifterObject != 0 && ownLifterObject->GetType() == GOT_WS_LIFTER) {
                            IThink_WS_Lifter* ownLifter = static_cast<IThink_WS_Lifter*>(ownLifterObject->m_think);
                            if (!ownLifter->CanTakeWeight(m_loadSide, weight)) {
                                ScriptedStateEnable(STATE_WALKING);
                                int wanted;
                                if (!ownLifter->CanTakeLetter(m_loadSide, 'A')) {
                                    if (!ownLifter->CanTakeLetter(m_loadSide, 'B')) {
                                        if (!ownLifter->CanTakeLetter(m_loadSide, 'C')) {
                                            wanted = 0;
                                        } else {
                                            wanted = 3;
                                        }
                                    } else {
                                        wanted = 2;
                                    }
                                } else {
                                    wanted = 1;
                                }
                                CallScript("OnFailedLoad", weight, ownLifterObject, wanted);
                            } else {
                                CallScript("OnLoadWeightEnd", weight, ownLifterObject);
                            }
                            ownLifter->LoadWeight(m_loadSide, weight);
                        }
                    }
                }
            }
            break;
        case 4:
            m_animController.BeginUpdate(anim);
            m_anims[ANIM_LOAD].m_weight = 1.0f;
            if (WS_GetAnimPhase(m_anims[ANIM_LOAD]) > 0.975f) {
                m_anims[ANIM_IDLE].m_weight = 1.0f;
                ScriptedStateEnable(STATE_WALKING);
            }
            m_animController.EndUpdate();
            break;
        default:
            ScriptedStateEnable(STATE_WALKING);
            break;
        }
    }
}

// 0x801A8094
// Takes hold at its end; once the partner has too, both stop the boost bar, and where they stopped
// it decides the lift
void IThink_WS_Player::UpdateLifting(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    Vector3 pos(object->m_frame->modelling.pos);
    IThink_WS_Lifter* lifter = 0;
    GameObject* lifterObject = GetObject(m_handles.m_lifter);
    if (lifterObject != 0 && lifterObject->GetType() == GOT_WS_LIFTER) {
        lifter = static_cast<IThink_WS_Lifter*>(lifterObject->m_think);
        if (lifter->GetSideAt(object) == 0) {
            lifter = 0;
        }
    }
    if (lifter == 0) {
        ScriptedStateEnable(STATE_WALKING);
        return;
    }
    GameObject* managerObject = GetObject(m_handles.m_manager);
    IThink_WS_Manager* manager = 0;
    if (managerObject != 0 && managerObject->GetType() == GOT_WS_MANAGER) {
        manager = static_cast<IThink_WS_Manager*>(managerObject->m_think);
    }
    if (manager == 0) {
        ScriptedStateEnable(STATE_WALKING);
        return;
    }
    Vector3 end;
    Vector3 centre;
    lifter->GetSidePositions(m_liftSide, &end, &centre);
    Vector3 toEnd = end - pos;
    toEnd.y = 0.0f;
    mover->MoveBy(&toEnd, 0);
    if (m_padIndex >= 0) {
        centre -= pos;
    }
    // 0 and 1 face the bar, 2 waits for the partner, 3 runs the boost bar, 4 waits for the
    // partner's stop, 5 and 6 lift
    switch (m_liftStep) {
    case 0:
        mover->SetFlags(0);
        mover->SetSpeed(0.0f);
        mover->SetTarget(&centre);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        m_liftStep = 1;
        break;
    case 1:
        if (mover->GetFlags() == 0) {
            m_liftStep = 2;
        }
        mover->SetTarget(&centre);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        PlayMoveAnims(mover, anim);
        break;
    case 2: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_READY].m_weight = 1.0f;
        m_animController.EndUpdate();
        GameObject* other = manager->FindPartner(object);
        if (other != 0) {
            IThink_WS_Player* partner = static_cast<IThink_WS_Player*>(other->m_think);
            if (partner->m_state == STATE_LIFTING && partner->m_liftStep >= 2) {
                m_boostLevel = 0.0f;
                m_boostDirection = 1.0f;
                m_boostCount = 0;
                m_boostStop = -1.0f;
                m_liftStep = 3;
                partner->m_boostLevel = 0.0f;
                partner->m_boostDirection = 1.0f;
                partner->m_boostCount = 0;
                partner->m_boostStop = -1.0f;
                partner->m_liftStep = 3;
                CallScript("OnShowBoostBar");
                partner->CallScript("OnShowBoostBar");
                lifter->CallScript("OnShowBoostBar");
            }
        }
        break;
    }
    case 3: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_READY].m_weight = 1.0f;
        m_animController.EndUpdate();
        // Curve 0: how fast the bar moves; curve 1: how far from the middle the computer's stop is
        m_boostLevel += 2.0f * (m_boostDirection * a_dt) * GetCurveValue(0, false, m_difficulty);
        if (m_boostLevel > 1.0f) {
            if (m_boostCount > 1) {
                m_liftStep = 4;
                m_boostStop = 1.0f;
            }
            m_boostLevel = 1.0f;
            m_boostDirection *= -1.0f;
        } else if (m_boostLevel < 0.0f) {
            m_boostDirection *= -1.0f;
            m_boostLevel = 0.0f;
            m_boostCount++;
            m_botStopLevel = RandRange(-0.5f, 0.5f);
            m_botStopLevel *= GetCurveValue(1, false, m_difficulty);
            m_botStopLevel += 0.5f;
        }
        if (m_padIndex >= 0) {
            ViewportManager* views = g_viewportManager;
            Viewport* view = views->GetViewport(m_viewIndex);
            if (view != 0) {
                view->GetCamera();
            }
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0 && pad->JustPressed(BUTTON_ACTION)) {
                m_boostStop = m_boostLevel;
                m_liftStep = 4;
            }
        } else if (m_boostCount > 0 && m_boostLevel > m_botStopLevel) {
            m_boostStop = m_boostLevel;
            m_liftStep = 4;
        }
        break;
    }
    case 4: {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_READY].m_weight = 1.0f;
        m_animController.EndUpdate();
        GameObject* other = manager->FindPartner(object);
        if (other != 0) {
            IThink_WS_Player* partner = static_cast<IThink_WS_Player*>(other->m_think);
            if (partner->m_boostStop > -0.000001f) {
                if (m_liftSide == 1) {
                    lifter->StartLift(m_boostStop, partner->m_boostStop, lifter->GetBoostWindow() / 2.0f,
                                      lifter->GetBoostWindow() / 2.0f);
                } else {
                    lifter->StartLift(partner->m_boostStop, m_boostStop, lifter->GetBoostWindow() / 2.0f,
                                      lifter->GetBoostWindow() / 2.0f);
                }
                m_liftStep = 5;
                partner->m_liftStep = 5;
                CallScript("OnHideBoostBar");
                partner->CallScript("OnHideBoostBar");
                lifter->CallScript("OnHideBoostBar");
            }
        }
        break;
    }
    case 5:
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.01f);
        m_anims[ANIM_THROW].m_weight = 1.0f;
        m_animController.EndUpdate();
        m_liftStep = 6;
        break;
    case 6:
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_THROW].m_weight = 1.0f;
        m_animController.EndUpdate();
        if (WS_GetAnimPhase(m_anims[ANIM_THROW]) > 0.975f) {
            ScriptedStateEnable(STATE_WALKING);
        }
        break;
    default:
        ScriptedStateEnable(STATE_WALKING);
        break;
    }
}

// 0x801A8A40
void IThink_WS_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_CARRY_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CARRY_IDLE].m_name = "CarryIdle";
    m_anims[ANIM_HEAVY_CARRY_MOVE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_HEAVY_CARRY_MOVE].m_name = "HeavyCarryMove";
    m_anims[ANIM_HEAVY_CARRY_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_HEAVY_CARRY_TURN].m_name = "HeavyCarryTurn";
    m_anims[ANIM_MEDIUM_CARRY_MOVE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_MEDIUM_CARRY_MOVE].m_name = "MediumCarryMove";
    m_anims[ANIM_MEDIUM_CARRY_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_MEDIUM_CARRY_TURN].m_name = "MediumCarryTurn";
    m_anims[ANIM_LIGHT_CARRY_MOVE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_LIGHT_CARRY_MOVE].m_name = "LightCarryMove";
    m_anims[ANIM_LIGHT_CARRY_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_LIGHT_CARRY_TURN].m_name = "LightCarryTurn";
    m_anims[ANIM_GRAB].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_GRAB].m_name = "Grab";
    m_anims[ANIM_GRAB].m_blendOutTime = 0.25f;
    m_anims[ANIM_DROP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_DROP].m_name = "Drop";
    m_anims[ANIM_DROP].m_blendOutTime = 0.25f;
    m_anims[ANIM_LOAD].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_LOAD].m_name = "Load";
    m_anims[ANIM_LOAD].m_blendOutTime = 0.25f;
    m_anims[ANIM_READY].m_flags = ANIM_CYCLE;
    m_anims[ANIM_READY].m_name = "Ready";
    m_anims[ANIM_THROW].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_THROW].m_name = "Throw";
    m_anims[ANIM_THROW].m_blendOutTime = 0.25f;
}

// 0x801A8C48
// The computer: fetches the weights the loadouts need, helping a partner on a pad to get a matching
// one, and loads them
void IThink_WS_Player::UpdateBot(float a_dt) {
    GameObject* object = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    float speed = m_topSpeed;
    if (m_isCarrying) {
        speed *= m_carrySpeed;
    }
    mover->SetTopSpeed(speed);
    RestoreTarget(mover);
    Vector3 pos(object->m_frame->modelling.pos);
    GameObject* lifterObject = GetObject(m_handles.m_lifter);
    if (lifterObject != 0 && lifterObject->GetType() == GOT_WS_LIFTER) {
        IThink_WS_Lifter* lifter = static_cast<IThink_WS_Lifter*>(lifterObject->m_think);
        GameObject* managerObject = GetObject(m_handles.m_manager);
        if (managerObject != 0 && managerObject->GetType() == GOT_WS_MANAGER) {
            IThink_WS_Manager* manager = static_cast<IThink_WS_Manager*>(managerObject->m_think);
            GameObject* other = manager->FindPartner(object);
            if (other != 0) {
                IThink_WS_Player* partner = static_cast<IThink_WS_Player*>(other->m_think);
                if (lifter->FindMatchingLoadOut() >= 0) {
                    if (m_isCarrying) {
                        ScriptedStateEnable(STATE_DROPPING);
                    } else if (lifter->m_state != 3 && lifter->m_state != 4) {
                        Vector3 end;
                        Vector3 centre;
                        lifter->GetSidePositions(m_side, &end, &centre);
                        mover->SetTarget(&end);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                    } else {
                        mover->SetFlags(0);
                    }
                } else if (m_isCarrying) {
                    GameObject* held = manager->GetHeldWeight(object);
                    if (held != 0) {
                        if (partner->m_padIndex >= 0 && lifter->m_weightCounts[0] + lifter->m_weightCounts[1] < 1 &&
                            partner->m_isCarrying) {
                            GameObject* partnerHeld = manager->GetHeldWeight(other);
                            if (partnerHeld != 0 && lifter->IsWeightWanted(partnerHeld, partner->m_side) != 0) {
                                unsigned char letter = manager->GetLetter(partnerHeld);
                                if (letter != manager->GetLetter(held)) {
                                    Vector3 toGo(object->m_frame->modelling.pos);
                                    bool moved = false;
                                    GameObject* next = manager->FindLyingWeight(letter, object);
                                    if (next != 0) {
                                        toGo -= Vector3(next->m_frame->modelling.pos);
                                        if (Length(toGo) > 0.000001f) {
                                            moved = true;
                                        }
                                    } else {
                                        toGo -= m_grabPos;
                                    }
                                    toGo.y = 0.0f;
                                    m_fetchTime += a_dt;
                                    if (m_fetchTime > 5.0f || Length(toGo) > 1.5f * manager->m_settings.m_pickUpRange) {
                                        ScriptedStateEnable(STATE_DROPPING);
                                        return;
                                    }
                                    if (!moved) {
                                        toGo = object->m_frame->modelling.pos;
                                        toGo += Vector3(object->m_frame->modelling.at);
                                    } else {
                                        Vector3 here(object->m_frame->modelling.pos);
                                        SetUnitLength(toGo);
                                        toGo += here;
                                    }
                                    mover->SetTarget(&toGo);
                                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                                    return;
                                }
                            }
                        }
                        if (lifter->IsWeightWanted(held, m_side) == 0) {
                            Vector3 toGo(object->m_frame->modelling.pos);
                            GameObject* next = lifter->FindWeightFor(object, other);
                            bool moved = false;
                            if (next != 0 &&
                                manager->GetLetter(next) != manager->GetLetter(held)) {
                                toGo -= Vector3(next->m_frame->modelling.pos);
                                if (Length(toGo) > 0.000001f) {
                                    moved = true;
                                }
                            } else {
                                toGo -= m_grabPos;
                            }
                            toGo.y = 0.0f;
                            m_fetchTime += a_dt;
                            if (m_fetchTime > 5.0f || Length(toGo) > 1.5f * manager->m_settings.m_pickUpRange) {
                                ScriptedStateEnable(STATE_DROPPING);
                            } else {
                                if (!moved) {
                                    toGo = object->m_frame->modelling.pos;
                                    toGo += Vector3(object->m_frame->modelling.at);
                                } else {
                                    Vector3 here(object->m_frame->modelling.pos);
                                    SetUnitLength(toGo);
                                    toGo += here;
                                }
                                mover->SetTarget(&toGo);
                                mover->SetFlags(MOVE_STATE_TO_TARGET);
                            }
                        } else {
                            Vector3 end;
                            Vector3 centre;
                            lifter->GetSidePositions(m_side, &end, &centre);
                            mover->SetTarget(&end);
                            mover->SetFlags(MOVE_STATE_TO_TARGET);
                            if (m_side == lifter->GetSideAt(object)) {
                                m_loadSide = m_side;
                                ScriptedStateEnable(STATE_LOADING);
                            }
                        }
                    } else {
                        m_isCarrying = false;
                    }
                } else {
                    GameObject* target = 0;
                    bool helping = false;
                    if (partner->m_padIndex >= 0 && lifter->m_weightCounts[0] + lifter->m_weightCounts[1] < 1 &&
                        partner->m_isCarrying) {
                        GameObject* partnerHeld = manager->GetHeldWeight(other);
                        if (partnerHeld != 0 && lifter->IsWeightWanted(partnerHeld, partner->m_side) != 0) {
                            helping = true;
                            unsigned char letter = manager->GetLetter(partnerHeld);
                            target = manager->FindLyingWeight(letter, object);
                        }
                    }
                    if (!helping) {
                        target = lifter->FindNextWeight(object, m_side);
                    }
                    if (target != 0) {
                        Vector3 targetPos(target->m_frame->modelling.pos);
                        mover->SetTarget(&targetPos);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                        targetPos -= pos;
                        if (Length(targetPos) < 0.75f * manager->m_settings.m_pickUpRange) {
                            ScriptedStateEnable(STATE_GRABBING);
                        }
                    } else {
                        Vector3 targetPos(other->m_frame->modelling.pos);
                        Vector3 away = pos - targetPos;
                        float range = 2.0f * m_steer.m_probeRange;
                        if (range < 1.5f) {
                            range = 1.5f;
                        }
                        if (Length(away) < range) {
                            targetPos = pos + away;
                            mover->SetTarget(&targetPos);
                            mover->SetFlags(MOVE_STATE_TO_TARGET);
                        } else {
                            mover->SetTarget(&targetPos);
                            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                        }
                    }
                }
            }
        }
    }
    SteerAroundWalls(mover, false, -1.0f);
}

// 0x801A9FA4
// Weighs the walking (or carrying) animations by how fast it's going
void IThink_WS_Player::PlayMoveAnims(IMoveBiPed* a_mover, IAnimate* a_anim) {
    float speed = Length(*a_mover->GetActualVelocity());
    if (!m_isCarrying) {
        if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
            m_anims[ANIM_TURN].m_weight = 1.0f;
        } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
            if (speed > 0.001f) {
                m_anims[ANIM_WALK].m_weight = 1.0f;
                m_anims[ANIM_IDLE].m_weight = -1.0f;
                a_anim->SetMotionSpeed(speed, BONE_SET_WALK);
            }
        } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN])) {
            if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
                a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
            }
        }
    } else {
        if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
            switch (m_weightSize) {
            case 0:
                m_anims[ANIM_LIGHT_CARRY_TURN].m_weight = 1.0f;
                break;
            case 1:
                m_anims[ANIM_MEDIUM_CARRY_TURN].m_weight = 1.0f;
                break;
            case 2:
            default:
                m_anims[ANIM_HEAVY_CARRY_TURN].m_weight = 1.0f;
                break;
            }
        } else if (speed > 0.001f) {
            switch (m_weightSize) {
            case 0:
                m_anims[ANIM_LIGHT_CARRY_MOVE].m_weight = 1.0f;
                break;
            case 1:
                m_anims[ANIM_MEDIUM_CARRY_MOVE].m_weight = 1.0f;
                break;
            case 2:
            default:
                m_anims[ANIM_HEAVY_CARRY_MOVE].m_weight = 1.0f;
                break;
            }
            a_anim->SetMotionSpeed(speed, BONE_SET_WALK);
        } else {
            m_anims[ANIM_CARRY_IDLE].m_weight = 1.0f;
        }
    }
}

// 0x801AA2B8
void IThink_WS_Player::CallScript(const char* a_event) {
    IScript* script = GetPlayerObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetPlayerObject();
            gmCallScript::End();
        }
    }
}

// 0x801AA4E8
void IThink_WS_Player::CallScript(const char* a_event, GameObject* a_first) {
    IScript* other = a_first->m_script;
    IScript* script = GetPlayerObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetPlayerObject();
            AddScriptParam(other);
            gmCallScript::End();
        }
    }
}

// 0x801AA7A8
void IThink_WS_Player::CallScript(const char* a_event, GameObject* a_first, int a_number) {
    IScript* other = a_first->m_script;
    IScript* script = GetPlayerObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetPlayerObject();
            AddScriptParam(other);
            gmCallScript::AddParamInt(a_number);
            gmCallScript::End();
        }
    }
}

// 0x801AAAA8
void IThink_WS_Player::CallScript(const char* a_event, GameObject* a_first, GameObject* a_second) {
    IScript* first = a_first->m_script;
    IScript* second = a_second->m_script;
    IScript* script = GetPlayerObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetPlayerObject();
            AddScriptParam(first);
            AddScriptParam(second);
            gmCallScript::End();
        }
    }
}

// 0x801AAE10
void IThink_WS_Player::CallScript(const char* a_event, GameObject* a_first, GameObject* a_second,
                                  int a_number) {
    IScript* first = a_first->m_script;
    IScript* second = a_second->m_script;
    IScript* script = GetPlayerObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetPlayerObject();
            AddScriptParam(first);
            AddScriptParam(second);
            gmCallScript::AddParamInt(a_number);
            gmCallScript::End();
        }
    }
}

// 0x801AB1B8
// IThink_WS_PlayerScriptedStateEnable(enable): whether the scripts walk the player
int gmfIThink_WS_PlayerScriptedStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_WS_Player* player = WS_GetPlayer(object);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(enable, 0);
    if (enable == 0) {
        player->ScriptedStateEnable(IThink_WS_Player::STATE_WALKING);
    } else {
        player->ScriptedStateEnable(IThink_WS_Player::STATE_SCRIPTED);
    }
    return GM_OK;
}

// 0x801AB3E4
// IThink_WS_PlayerGetBoostLevel()
int gmfIThink_WS_PlayerGetBoostLevel(gmThread* a_thread) {
    IThink_WS_Player* player = WS_GetPlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(player->m_boostLevel);
    return GM_OK;
}

// 0x801AB4B0
// IThink_WS_PlayerGetBoostWindow(): half the width of the boost bar's window
int gmfIThink_WS_PlayerGetBoostWindow(gmThread* a_thread) {
    IThink_WS_Player* player = WS_GetPlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GameObject* lifterObject = GetObject(player->m_handles.m_lifter);
    if (lifterObject != 0) {
        if (lifterObject->GetType() == GOT_WS_LIFTER) {
            a_thread->PushFloat(static_cast<IThink_WS_Lifter*>(lifterObject->m_think)->GetBoostWindow() /
                                2.0f);
        } else {
            a_thread->PushFloat(0.0f);
        }
    } else {
        a_thread->PushFloat(0.0f);
    }
    return GM_OK;
}

// 0x801AB650
// IThink_WS_PlayerGetBoostCount(); no script calls it
int gmfIThink_WS_PlayerGetBoostCount(gmThread* a_thread) {
    IThink_WS_Player* player = WS_GetPlayer((GameObject*)a_thread->ThisUser_NoChecks());
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_boostCount);
    return GM_OK;
}

gmFunctionEntry s_IThink_WS_PlayerLib[] = {
    {"IThink_WS_PlayerScriptedStateEnable", gmfIThink_WS_PlayerScriptedStateEnable},
    {"IThink_WS_PlayerGetBoostLevel", gmfIThink_WS_PlayerGetBoostLevel},
    {"IThink_WS_PlayerGetBoostWindow", gmfIThink_WS_PlayerGetBoostWindow},
    {"IThink_WS_PlayerGetBoostCount", gmfIThink_WS_PlayerGetBoostCount},
};

// 0x801AB71C
void BindIThinkWSPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_IThink_WS_PlayerLib,
                                   ARRAY_SIZE(s_IThink_WS_PlayerLib));
}
