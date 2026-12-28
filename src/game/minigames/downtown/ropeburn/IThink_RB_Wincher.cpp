// Rope Burn: the wincher (on screen a Runner): the player on the roof who puts the batteries into
// the winches' terminals.
// The file name is made up (the original's isn't known). The RB_Wincher_ and RB_Player_ names are
// real (scripts), the rest made up.

#include "game/minigames/downtown/ropeburn/IThink_RB_Wincher.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Manager.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Winch.h"
#include "game/rendering/Viewport.h"
#include "game/UnlockIds.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/system/GameLoop.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"

// 0x80007C74
inline Vector3::Vector3() {
}

// Whether a_position is ahead of a_from, going a_direction
static inline bool IsTowards(const Vector3& a_direction, const Vector3& a_position, const Vector3& a_from) {
    Vector3 way(a_position);
    way -= a_from;
    return Dot(a_direction, way) > 0.0f;
}

inline void IThink_RB_Wincher::SetState(int a_state) {
    if (m_state != a_state) {
        switch (m_state) {
            case STATE_SCRIPTED: {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
                mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
                mover->SetTopSpeed(0.0f);
                mover->SetFlags(0);
                break;
            }
        }
        switch (a_state) {
            case STATE_SCRIPTED: {
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
                mover->SetScriptFlags(MOVE_OPT_UNSCALED);
                mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
                mover->SetFlags(0);
                break;
            }
            case STATE_GRABBING:
                m_grabPhase = 0;
                break;
        }
        m_state = a_state;
    }
}

inline void IThink_RB_Wincher::StepAside(IMoveBiPed* a_mover, const Vector3& a_position, float a_dt) {
    m_steer.m_savedTarget = *a_mover->GetTarget();
    m_steer.m_hasSavedTarget = true;
    if (m_steer.m_easeTime <= 0.0f) {
        m_steer.m_easedTarget = m_steer.m_savedTarget;
    }
    m_steer.m_easeTime = 0.5f;
    float fraction = 2.0f * a_dt;
    Vector3 step = a_position - m_steer.m_easedTarget;
    step *= fraction;
    step += m_steer.m_easedTarget;
    a_mover->SetTarget(&step);
    m_steer.m_easedTarget = step;
}

// 0x801B25DC
IThink_RB_Wincher::~IThink_RB_Wincher() {
}

inline IThink_RB_Wincher::IThink_RB_Wincher() {
    m_manager = 0;
    m_carriedColour = -1;
    m_batteryBone = 0;
    m_startMatrix.SetIdentity();
    m_winchIndex = 0;
    m_grabPhase = 0;
    m_wantedColour = -1;
    m_isTakingBack = false;
    m_state = 0;
}

// 0x801B2660
IThink_RB_Wincher* CreateIThink_RB_Wincher(GameObject* a_object, IThink_RB_WincherData* a_data) {
    IThink_RB_Wincher* wincher = (IThink_RB_Wincher*)MemAlloc(sizeof(IThink_RB_Wincher), 0);
    new (wincher) IThink_RB_Wincher;
    wincher->SetOwner(a_object);
    wincher->SetUp(a_data, true);
    wincher->m_managerName = a_data->m_managerName;
    wincher->m_batteryBone = a_data->m_batteryBone;
    if (a_object->m_move != 0 && a_object->m_move->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    wincher->m_startMatrix = GetRenderMatrix(a_object);
    BindRBWincherLib(g_scriptMachine);
    return wincher;
}

// 0x801B2880
void IThink_RB_Wincher::Release() {
    this->~IThink_RB_Wincher();
    MemFree(this);
}

// 0x801B28C4
bool IThink_RB_Wincher::Activate() {
    bool result = IThinkPlayer::Activate();
    GameObject* manager = IComponent::m_owner->m_world->FindObject(m_managerName);
    if (manager != 0 && manager->GetType() == GOT_RB_MANAGER) {
        m_manager = manager;
        static_cast<IThink_RB_Manager*>(manager->m_think)->AddPlayer(IComponent::m_owner);
    }
    return result;
}

// 0x801B2950
void IThink_RB_Wincher::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x801B2970
void IThink_RB_Wincher::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_BATTERY_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_BATTERY_IDLE].m_name = "BatteryIdle";
    m_anims[ANIM_BATTERY_MOVE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_BATTERY_MOVE].m_name = "BatteryMove";
    m_anims[ANIM_BATTERY_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_BATTERY_TURN].m_name = "BatteryTurn";
    m_anims[ANIM_GRAB].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_GRAB].m_name = "Grab";
    m_anims[ANIM_GRAB].m_blendOutTime = 0.25f;
}

// 0x801B2A80
void IThink_RB_Wincher::Update(float a_dt) {
    switch (m_state) {
        case STATE_WALKING:
        default:
            UpdateWalking(a_dt);
            break;
        case STATE_SCRIPTED:
            UpdateScripted();
            break;
        case STATE_GRABBING:
            UpdateGrabbing();
            break;
    }
    UpdateEffects(a_dt);
}

static inline void KeepOutOfSafeZone(IThink_RB_Manager* a_manager, GameObject* a_player,
                                     const RwV3d& a_position) {
    Vector3 position(a_position);
    a_manager->PushOutOfSafeZone(a_player, position);
}

// 0x801B2B08
// The pad's stick moves it relative to the camera; a bot keeps out of the other wincher's way
void IThink_RB_Wincher::UpdateWalking(float a_dt) {
    GameObject* object = IComponent::m_owner;
    IAnimate* anim;
    IMoveBiPed* mover;
    mover = static_cast<IMoveBiPed*>(object->m_move);
    anim = object->m_animate;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    IThink_RB_Manager* manager = 0;
    GameObject* managerObject = GetObject(m_manager);
    if (managerObject != 0 && managerObject->GetType() == GOT_RB_MANAGER) {
        manager = static_cast<IThink_RB_Manager*>(managerObject->m_think);
    }

    if (m_padIndex >= 0) {
        ViewportManager* viewports = g_viewportManager;
        Viewport* viewport = viewports->GetViewport(m_viewIndex);
        Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stickX = pad->GetAxis(0) / 127.0f;
            float stickY = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                const RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 at(ltm->at);
                Vector3 right(ltm->right);
                Vector3 dir(0.0f, 0.0f, 0.0f);
                Vector3 flat = at;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickY;
                dir += flat;
                flat = right;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickX;
                dir += flat;
                dir *= m_topSpeed;

                float run = m_animController.m_playSpeed;
                float speed = run * sqrtf(dir.LengthSquared());
                float top = m_topSpeed * run;
                if (speed > top) {
                    speed = top;
                }
                if (speed < m_topSpeed / 10.0f) {
                    speed = 0.0f;
                }
                Normalize(dir);
                mover->SetTopSpeed(speed);
                if (speed > 0.000001f) {
                    mover->SetTarget(&dir);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                } else {
                    mover->SetFlags(0);
                }

                if (pad->JustPressed(RB_ACTION_BATTERY) && manager != 0) {
                    if (m_carriedColour >= 0) {
                        GameObject* winch = 0;
                        Vector3 home(m_startMatrix.m_matrix.pos);
                        if (manager->PutDownBattery(object, home, &winch)) {
                            m_carriedColour = -1;
                        }
                        if (m_carriedColour == -1) {
                            if (winch != 0) {
                                CallScriptWithObject("OnInstallBattery", winch);
                            } else {
                                CallScript("OnReturnBattery");
                            }
                        }
                    } else if (manager->FindBatteryToPickUp(object, -1) != 0) {
                        SetState(STATE_GRABBING);
                    }
                }
            }
        } else {
            mover->SetFlags(0);
        }
    } else {
        mover->SetTurnSpeed(360.0f);
        RestoreTarget(mover);
        UpdateBot(a_dt);
        if ((mover->GetFlags() & MOVE_STATE_TO_TARGET) && manager != 0) {
            GameObject* other = manager->GetOtherPlayer(object);
            if (other != 0) {
                Vector3 position(object->m_frame->modelling.pos);
                Vector3 offset(other->m_frame->modelling.pos);
                offset -= position;
                if (sqrtf(offset.LengthSquared()) < 1.0f && IsTowards(offset, *mover->GetTarget(), position)) {
                    if (static_cast<IThink_RB_Wincher*>(other->m_think)->m_padIndex < 0) {
                        float targetZ = position.z;
                        if (mover->GetTarget()->x - position.x >= 0.0f) {
                            targetZ += 10.0f;
                        } else {
                            targetZ -= 10.0f;
                        }
                        StepAside(mover, Vector3(position.x, position.y, targetZ), a_dt);
                    } else {
                        SteerAroundWalls(mover,
                                         false, a_dt);
                    }
                }
            }
        }
    }

    if (manager != 0 && m_padIndex >= 0) {
        KeepOutOfSafeZone(manager, object, m_startMatrix.m_matrix.pos);
    }
    m_animController.BeginUpdate(anim);
    UpdateAnimations(mover, anim);
    m_animController.EndUpdate();
}

// 0x801B37B8
void IThink_RB_Wincher::UpdateScripted() {
    IAnimate* anim = IComponent::m_owner->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
    m_animController.BeginUpdate(anim);
    UpdateAnimations(mover, anim);
    m_animController.EndUpdate();
}

// 0x801B3820
// Faces the battery, takes it a quarter of the way through the grab, then walks on
void IThink_RB_Wincher::UpdateGrabbing() {
    GameObject* object = IComponent::m_owner;
    IAnimate* anim = object->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetFlags(0);
    mover->SetSpeed(0.0f);

    GameObject* managerObject = LookUpHandle(m_manager);
    IThink_RB_Manager* manager = 0;
    GameObject* battery = 0;
    if (managerObject != 0 && managerObject->GetType() == GOT_RB_MANAGER) {
        manager = static_cast<IThink_RB_Manager*>(managerObject->m_think);
        if (m_padIndex >= 0) {
            battery = manager->FindBatteryToPickUp(object, -1);
        } else {
            battery = manager->FindBatteryToPickUp(object, m_wantedColour);
        }
    }
    if (battery != 0 && m_carriedColour == -1) {
        Vector3 position(battery->m_frame->modelling.pos);
        if (m_padIndex >= 0) {
            position -= Vector3(object->m_frame->modelling.pos);
        }
        mover->SetTarget(&position);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
    }

    switch (m_grabPhase) {
        case 0:
            m_animController.BeginUpdate(anim);
            m_animController.FadeOutAll(0.01f);
            m_anims[ANIM_GRAB].m_weight = 1.0f;
            m_animController.EndUpdate();
            m_grabPhase = 1;
            break;
        case 1:
            m_animController.BeginUpdate(anim);
            m_anims[ANIM_GRAB].m_weight = 1.0f;
            m_animController.EndUpdate();
            if (m_anims[ANIM_GRAB].GetPhase() > 0.25f) {
                m_grabPhase = 2;
                if (battery != 0) {
                    m_carriedColour = manager->PickUpBattery(object, m_batteryBone, battery);
                    m_isTakingBack = false;
                    m_wantedColour = -1;
                    CallScriptWithObject("OnGrabBattery", battery);
                }
            }
            break;
        case 2:
            m_animController.BeginUpdate(anim);
            m_anims[ANIM_GRAB].m_weight = 1.0f;
            if (m_anims[ANIM_GRAB].GetPhase() > 0.975f) {
                CallScriptWithFlag("OnGrabAnimFinish", m_carriedColour >= 0 ? 1 : 0);
                m_anims[ANIM_IDLE].m_weight = 1.0f;
                SetState(STATE_WALKING);
            }
            m_animController.EndUpdate();
            break;
        default:
            SetState(STATE_WALKING);
            break;
    }
}

// 0x801B3C08
// Fetches the nearest battery of a winch's colour, carries it to the winch's terminal, and takes it
// back to the belt if it's the wrong one
void IThink_RB_Wincher::UpdateBot(float a_dt) {
    GameObject* object = IComponent::m_owner;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    mover->SetTopSpeed(m_topSpeed);
    Vector3 position;
    Vector3 home(m_startMatrix.m_matrix.pos);
    position = object->m_frame->modelling.pos;

    GameObject* managerObject = GetObject(m_manager);
    if (managerObject != 0) {
        IThink_RB_Manager* manager = static_cast<IThink_RB_Manager*>(managerObject->m_think);
        if (m_isTakingBack) {
            if (m_carriedColour >= 0) {
                Vector3 place;
                place.x = place.y = place.z = 0.0f;
                if (!manager->FindReturnPlace(&place, home)) {
                    return;
                }
                mover->SetTarget(&place);
                mover->SetFlags(MOVE_STATE_TO_TARGET);
                place -= position;
                place.y = 0.0f;
                if (sqrtf(place.LengthSquared()) < 0.95f * manager->m_places.m_terminalRange &&
                    Dot(Vector3(object->m_frame->modelling.at), place) > 0.0f) {
                    GameObject* installed = 0;
                    Vector3 home(m_startMatrix.m_matrix.pos);
                    if (manager->PutDownBattery(object, home, &installed)) {
                        m_carriedColour = -1;
                    }
                    if (m_carriedColour == -1) {
                        CallScript("OnReturnBattery");
                        m_isTakingBack = false;
                    }
                }
                return;
            }
            m_isTakingBack = false;
        } else {
            GameObject* winches[2];
            winches[0] = 0;
            winches[1] = 0;
            int colours[2] = {0, 0};
            manager->GetSideWinches(home, &winches[0], &winches[1], true, &colours[0], &colours[1]);
            if (winches[0] == 0 || winches[1] == 0) {
                return;
            }
            GameObject* winch = 0;
            int colour = 0;
            if (winches[m_winchIndex]->GetType() == GOT_RB_WINCH &&
                fabsf(static_cast<IThink_RB_Winch*>(winches[m_winchIndex]->m_think)->m_targetSpeed) < 0.000001f) {
                colour = colours[m_winchIndex];
                winch = winches[m_winchIndex];
            }
            if (winch == 0 && winches[m_winchIndex ^ 1] != 0 && winches[m_winchIndex ^ 1]->GetType() == GOT_RB_WINCH) {
                unsigned int index = m_winchIndex ^ 1;
                if (fabsf(static_cast<IThink_RB_Winch*>(winches[index]->m_think)->m_targetSpeed) < 0.000001f) {
                    colour = colours[index];
                    winch = winches[index];
                    m_winchIndex = index;
                }
            }
            if (winch != 0) {
                if (m_carriedColour >= 0) {
                    Vector3 terminal;
                    if (manager->GetTerminalPosition(winch, &terminal)) {
                        mover->SetTarget(&terminal);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                        terminal -= position;
                        terminal.y = 0.0f;
                        if (sqrtf(terminal.LengthSquared()) < manager->m_places.m_terminalRange) {
                            GameObject* installed = 0;
                            if (manager->PutDownBattery(object, home, &installed)) {
                                m_carriedColour = -1;
                            }
                            if (m_carriedColour == -1) {
                                CallScriptWithObject("OnInstallBattery", installed);
                                return;
                            }
                            if (colour == m_carriedColour) {
                                return;
                            }
                            bool other = false;
                            if (winches[m_winchIndex ^ 1] != 0 &&
                                winches[m_winchIndex ^ 1]->GetType() == GOT_RB_WINCH) {
                                unsigned int index = m_winchIndex ^ 1;
                                if (fabsf(static_cast<IThink_RB_Winch*>(winches[index]->m_think)->m_targetSpeed) <
                                    0.000001f &&
                                    m_carriedColour == colours[index]) {
                                    other = true;
                                }
                            }
                            if (other) {
                                m_winchIndex ^= 1;
                                return;
                            }
                            m_isTakingBack = true;
                        }
                        return;
                    }
                } else {
                    if (m_wantedColour == -1) {
                        // Now and then it goes for the wrong colour (less often the higher the
                        // skill, curve crv_0006_wincher_skill)
                        if (RandRange(0.0f, 1.0f) > GetCurveValue(0, false, m_difficulty)) {
                            if (RandRange(0.0f, 1.0f) > 0.5) {
                                colour++;
                                if (colour > 2) {
                                    colour = 0;
                                }
                            } else {
                                colour--;
                                if (colour < 0) {
                                    colour = 2;
                                }
                            }
                        }
                        m_wantedColour = colour;
                    }
                    GameObject* battery = manager->FindNearestBattery(&position, m_wantedColour);
                    if (battery != 0) {
                        Vector3 offset(battery->m_frame->modelling.pos);
                        mover->SetTarget(&offset);
                        mover->SetFlags(MOVE_STATE_TO_TARGET);
                        offset -= position;
                        offset.y = 0.0f;
                        if (sqrtf(offset.LengthSquared()) < 0.875f * manager->m_places.m_pickUpRange &&
                            Dot(Vector3(object->m_frame->modelling.at), offset) > 0.0f) {
                            SetState(STATE_GRABBING);
                        }
                        return;
                    }
                    m_wantedColour = -1;
                    m_winchIndex ^= 1;
                }
            }
        }
    }
    mover->SetFlags(0);
}

// 0x801B464C
void IThink_RB_Wincher::UpdateAnimations(IMoveBiPed* a_mover, IAnimate* a_animate) {
    float speed = sqrtf(a_mover->GetActualVelocity()->LengthSquared());
    float push = sqrtf(a_mover->GetImpulse()->LengthSquared());
    if (push > 0.000001f) {
        speed = a_mover->GetSpeed();
    }
    if (m_carriedColour == -1) {
        if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
            m_anims[ANIM_TURN].m_weight = 1.0f;
        } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
            if (speed > 0.001f) {
                m_anims[ANIM_WALK].m_weight = 1.0f;
                m_anims[ANIM_IDLE].m_weight = -1.0f;
                a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
            }
        } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN])) {
            if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
                a_animate->SetMotionSpeed(speed, BONE_SET_RUN);
            }
        }
    } else {
        if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
            m_anims[ANIM_BATTERY_TURN].m_weight = 1.0f;
        } else if (speed > 0.001f) {
            m_anims[ANIM_BATTERY_MOVE].m_weight = 1.0f;
            a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
        } else {
            m_anims[ANIM_BATTERY_IDLE].m_weight = 1.0f;
        }
    }
}

// 0x801B4A24
void IThink_RB_Wincher::CallScript(const char* a_name) {
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::End();
        }
    }
}

// 0x801B4C54
void IThink_RB_Wincher::CallScriptWithFlag(const char* a_name, int a_flag) {
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::AddParamInt(a_flag);
            gmCallScript::End();
        }
    }
}

// 0x801B4EAC
void IThink_RB_Wincher::CallScriptWithObject(const char* a_name, GameObject* a_object) {
    IScript* otherScript = a_object->m_script;
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            if (otherScript != 0) {
                gmCallScript::AddParamUser(otherScript->GetUserObject());
            } else {
                gmCallScript::AddParamNull();
            }
            gmCallScript::End();
        }
    }
}

// The wincher of the object the script runs on (NULL if it isn't one)
static inline IThink_RB_Wincher* GetWincher(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_RB_WINCHER) {
        return 0;
    }
    return static_cast<IThink_RB_Wincher*>(object->m_think);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x801B516C
int gmfRB_Wincher_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(flag, 0);
    IThink_RB_Wincher* wincher = GetWincher(a_thread);
    if (wincher == 0) {
        return GM_EXCEPTION;
    }
    if (flag != 0) {
        wincher->SetState(IThink_RB_Wincher::STATE_SCRIPTED);
    } else {
        wincher->SetState(IThink_RB_Wincher::STATE_WALKING);
    }
    return GM_OK;
}

// 0x801B5380
// RB_Player_IsClimber(): 0 for a wincher, 1 for any other object
int gmfRB_Player_IsClimber(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return GM_OK;
    }
    if (object->GetType() == GOT_RB_WINCHER) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

gmFunctionEntry s_RB_WincherLib[] = {
    {"RB_Wincher_SetScriptedState", gmfRB_Wincher_SetScriptedState},
    {"RB_Player_IsClimber", gmfRB_Player_IsClimber},
};

// 0x801B5458
void BindRBWincherLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RB_WincherLib, ARRAY_SIZE(s_RB_WincherLib));
}
