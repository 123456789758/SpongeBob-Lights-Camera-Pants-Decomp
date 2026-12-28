// Tethered & Weathered: The runner's think part (the scripts' TW_GroundPlayer): running with the
// kite's rope (pad or computer), keeping off the other runner, tumbling (never: no tumbleweeds),
// fetching and launching the kite, and its script functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_GroundPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_KitePlayer.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/system/SBLevel.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_Manager.h"
#include "game/UnlockIds.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/camera/CameraMode.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"
#include "game/rendering/Viewport.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

inline TWGroundPlayer* IThink_TW_GroundPlayer::GetGroundPlayer() {
    return static_cast<TWGroundPlayer*>(IComponent::m_owner);
}

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

float g_aiSteerMin = -1.0f;
float g_aiSteerMax = 1.0f;

// Like JustPressed (Gamepad.h), but a function of this file: the object keeps its code
static bool IsButtonPressed(Gamepad* a_pad, int a_button) {
    unsigned char mapped = a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
    int bit = 1 << mapped;
    return (a_pad->m_buttons & bit) != 0 && (a_pad->m_prevButtons & bit) == 0;
}

static inline float Sign(float a_value) {
    if (a_value > 0.0f) {
        return 1.0f;
    }
    if (a_value < -0.0f) {
        return -1.0f;
    }
    return 0.0f;
}

static inline float AddScaled(float a_value, float a_step, float a_scale) {
    return a_value + a_step * a_scale;
}

static inline IAnimate* GetAnimate(GameObject* a_object) {
    return a_object->m_animate;
}

// Falling, crashed, or on its way back or carried
static inline bool IsKiteDown(IThink_TW_KitePlayer* a_kite) {
    return a_kite->m_state == IThink_TW_KitePlayer::STATE_FALL ||
           a_kite->m_state == IThink_TW_KitePlayer::STATE_CRASHED ||
           a_kite->m_state == IThink_TW_KitePlayer::STATE_RETURN ||
           a_kite->m_state == IThink_TW_KitePlayer::STATE_CARRIED;
}

// NULL if the object isn't a runner
static inline IThink_TW_GroundPlayer* GetGroundPlayerPart(GameObject* a_object) {
    if (a_object != 0 && a_object->GetType() == GOT_TW_GROUND_PLAYER) {
        return static_cast<IThink_TW_GroundPlayer*>(a_object->m_think);
    }
    return 0;
}

inline IThink_TW_GroundPlayer::IThink_TW_GroundPlayer() {
    m_changingOver = 0;
    m_state = STATE_RUN;
    m_savedScriptFlags = 0;
    m_aiFetchingKite = false;
    m_speedBoosts = 0;
    m_carryBone = 0;
    m_aiRandomDirection = 0.0f;
    m_aiSteer = 0.0f;
    m_hasControl = true;
    m_running = false;
    m_aiTimer = 0.0f;
}

// 0x800F6150
IThink_TW_GroundPlayer::~IThink_TW_GroundPlayer() {
}

// 0x800F61D4
IThink_TW_GroundPlayer* CreateIThink_TW_GroundPlayer(GameObject* a_object, ObjectData* a_data) {
    TWGroundPlayerData* data = static_cast<TWGroundPlayerData*>(a_data);
    IThink_TW_GroundPlayer* part = (IThink_TW_GroundPlayer*)MemAlloc(sizeof(IThink_TW_GroundPlayer), 0);
    new (part) IThink_TW_GroundPlayer;
    part->SetOwner(a_object);
    part->SetUp(reinterpret_cast<IThinkPlayerData*>(a_data), true);
    part->m_speedBoostFactor = data->m_speedBoostFactor;
    part->m_pickUpPhase = data->m_pickUpPhase;
    part->m_launchPhase = data->m_launchPhase;
    part->m_aiLowKiteHeight = data->m_aiLowKiteHeight;
    part->unk560 = data->unkE4;
    part->unk564 = data->unkE8;
    part->m_aiJumpClamMinHeight = data->m_aiJumpClamMinHeight;
    part->m_aiJumpClamMaxHeight = data->m_aiJumpClamMaxHeight;
    part->m_aiJumpTumbleweedDistance = data->m_aiJumpTumbleweedDistance;
    part->m_aiClamMinX = data->m_aiClamMinX;
    part->m_aiClamMaxX = data->m_aiClamMaxX;
    IMove* mover = a_object->m_move;
    if (mover != 0 && mover->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    RwFrame* frame = a_object->m_frame;
    part->m_startX = frame->modelling.pos.x;
    part->m_startY = frame->modelling.pos.y;
    part->m_startZ = frame->modelling.pos.z;
    BindTWGroundPlayerLib(g_scriptMachine);
    return part;
}

// 0x800F6388
void IThink_TW_GroundPlayer::Update(float a_dt) {
    int slot = ANIM_RUN;
    if (m_state == STATE_HOLD_KITE) {
        slot = ANIM_HOLD_KITE_RUN;
    }
    UpdateTopSpeed(&m_anims[slot]);
    if (m_carryBone <= 0) {
        GameObject* object = IComponent::m_owner;
        if (object->m_hierarchy != 0) {
            m_carryBone = object->m_hierarchy->FindBoneId(GetGroundPlayer()->m_carryBoneName.CStr());
        }
    }
    switch (m_state) {
    case STATE_SCRIPTED:
        UpdateScripted(a_dt);
        break;
    default:
        UpdateControl(a_dt);
        break;
    }
    UpdateEffects(a_dt);
    UpdateBlink(true, a_dt);
}

// Returns the length it had (a zero vector stays zero)
static inline float NormalizeByComponents(Vector3& a_vector) {
    float length = sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
        return length;
    }
    a_vector *= 1.0f / length;
    return length;
}

// 0x800F6460
// Takes the pad's (or the computer's) running, jumping and launching, then runs the animations
void IThink_TW_GroundPlayer::UpdateControl(float a_dt) {
    GameObject* self = IComponent::m_owner;
    SBLevel* world;
    IAnimate* anim;
    IMoveBiPed* mover;
    world = static_cast<SBLevel*>(self->m_world);
    mover = static_cast<IMoveBiPed*>(self->m_move);
    anim = GetAnimate(self);
    TWGroundPlayer* owner = GetGroundPlayer();
    GameObject* kiteObject = GetObject(owner->m_kite);
    IThink_TW_KitePlayer* kite = static_cast<IThink_TW_KitePlayer*>(kiteObject->m_think);
    RwMatrixTag* ltm = RwFrameGetLTM(self->m_frame);
    float runnerX = ltm->pos.x;
    float runnerZ = ltm->pos.z;
    float facing = ltm->at.x;
    Vector3 kitePos(RwFrameGetLTM(kiteObject->m_frame)->pos);
    bool jump = false;
    bool launch = false;

    if (m_changingOver == 0 && m_hasControl && (m_state == STATE_RUN || m_state == STATE_HOLD_KITE)) {
        if (m_padIndex >= 0) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            ViewportManager* views = g_viewportManager;
            Viewport* viewport = views->GetViewport(m_viewIndex);
            Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
            if (pad != 0 && camera != 0 && world->m_waitingZones.m_size == 0) {
                // Runs as the stick says
                float stick = pad->GetAxis(0) / 127.0f;
                if (fabsf(stick) < 0.1f) {
                    stick = 0.0f;
                }
                Vector3 direction(stick * m_topSpeed, 0.0f, 0.0f);
                float scale = m_animController.m_playSpeed;
                float speed = scale * sqrtf(direction.LengthSquared());
                if (speed > m_topSpeed * scale) {
                    speed = m_topSpeed * scale;
                }
                NormalizeByComponents(direction);
                mover->SetTopSpeed(speed);
                if (speed > 0.000001f) {
                    mover->AddScriptFlags(MOVE_OPT_DIRECTION);
                    mover->SetTarget(&direction);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                } else {
                    mover->SetFlags(0);
                }
                if (IsButtonPressed(pad, TW_ACTION_LAUNCH)) {
                    launch = true;
                }
                if (IsButtonPressed(pad, TW_ACTION_JUMP) || IsButtonPressed(pad, TW_ACTION_JUMP_ALT)) {
                    jump = true;
                }
            } else {
                mover->SetFlags(0);
            }
        } else {
            m_aiTimer += a_dt;
            if (m_aiTimer > GetCurveValue(0, 0, m_difficulty)) {
                UpdateAI(&jump, &launch, m_aiTimer);
                m_aiTimer = 0.0f;
            }
        }
        // One speed boost while it faces the kite on a tight rope
        if (m_speedBoosts < 1 && kite->m_ropeTight &&
            ((facing < 0.0f && runnerX < kitePos.x) || (facing >= 0.0f && runnerX >= kitePos.x))) {
            m_speedBoosts++;
            mover->SetSpeed(m_speedBoostFactor * mover->GetSpeed());
        }
        if (!kite->m_ropeTight) {
            m_speedBoosts = 0;
        }
    } else {
        mover->SetFlags(0);
    }

    m_animController.BeginUpdate(anim);
    bool jumping = false;
    bool onFloor = mover->IsOnFloor();
    if (m_anims[ANIM_JUMP].m_lastWeight > 0.0f && m_anims[ANIM_JUMP].m_blend != 0 &&
        m_anims[ANIM_JUMP].GetPhase() < 0.99f) {
        if (m_anims[ANIM_JUMP].GetPhase() < 0.5f) {
            onFloor = false;
        }
        jumping = true;
        m_anims[ANIM_JUMP].m_weight = 1.0f;
    }
    if (!jumping || onFloor) {
        if (m_anims[ANIM_JUMP].m_blend != 0) {
            // It lands: keeps its upward speed, along its own up
            m_anims[ANIM_JUMP].m_weight = -1.0f;
            Vector3 speed(0.0f, mover->GetActualVelocity()->y, 0.0f);
            if (self != 0) {
                Matrix matrix = self->m_frame->modelling;
                matrix.pos.x = 0.0f;
                matrix.pos.y = 0.0f;
                matrix.pos.z = 0.0f;
                PlacePoint(&speed, &matrix);
            }
            float up = mover->GetVelocity()->y;
            if (up > 0.0f) {
                speed.y += up;
            }
            mover->SetVelocity(reinterpret_cast<RwV3d*>(&speed));
        }
        mover->ClearScriptFlags(MOVE_OPT_ROOT_MOVE);
        mover->SetGravityEnabled(true);
        if (anim != 0) {
            anim->AnimBlender::m_rootFlags = 0;
        }
        if (self->m_collide != 0) {
            self->m_collide->m_object->m_moveMode = MOVE_STEP;
        }
        jumping = false;
    }

    if (m_anims[ANIM_FALL].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_FALL].m_blend != 0) {
            if (m_anims[ANIM_FALL].GetPhase() < 0.99f) {
                m_anims[ANIM_FALL].m_weight = 1.0f;
            } else {
                m_anims[ANIM_FALL].m_weight = -1.0f;
                if (m_state == STATE_TUMBLE) {
                    m_state = STATE_RUN;
                }
            }
        } else {
            m_anims[ANIM_FALL].m_weight = -1.0f;
            if (m_state == STATE_TUMBLE) {
                m_state = STATE_RUN;
            }
        }
    }

    if (m_state == STATE_FETCH_KITE) {
        // Turns to the kite, and picks it up once it faces it or is there
        mover->SetSpeed(0.0f);
        Vector3 facingDirection(ltm->at);
        facingDirection.y = 0.0f;
        Vector3 toKite(kitePos.x - runnerX, 0.0f, kitePos.z - runnerZ);
        float distance = NormalizeByComponents(toKite);
        NormalizeByComponents(facingDirection);
        if (distance < 0.2f || Dot(facingDirection, toKite) > 0.98f) {
            if (m_anims[ANIM_PICK_UP_KITE].m_lastWeight < 0.0f && m_anims[ANIM_PICK_UP_KITE].m_anim != 0) {
                m_animController.FadeOutAll(0.1f);
                m_anims[ANIM_PICK_UP_KITE].m_weight = 1.0f;
                m_state = STATE_PICK_UP;
            }
        } else {
            mover->ClearScriptFlags(MOVE_OPT_DIRECTION);
            mover->SetTarget(&kitePos);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            m_anims[ANIM_IDLE].m_weight = 1.0f;
        }
    }

    if (m_anims[ANIM_PICK_UP_KITE].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_PICK_UP_KITE].m_blend != 0) {
            if (m_anims[ANIM_PICK_UP_KITE].GetPhase() < 0.99f) {
                m_anims[ANIM_PICK_UP_KITE].m_weight = 1.0f;
            } else {
                m_anims[ANIM_PICK_UP_KITE].m_weight = -1.0f;
                if (m_state == STATE_PICK_UP) {
                    m_state = STATE_HOLD_KITE;
                }
            }
        } else {
            m_anims[ANIM_PICK_UP_KITE].m_weight = -1.0f;
            if (m_state == STATE_PICK_UP) {
                m_state = STATE_HOLD_KITE;
            }
        }
    }

    if (m_anims[ANIM_LAUNCH].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_LAUNCH].m_blend != 0) {
            if (m_anims[ANIM_LAUNCH].GetPhase() > m_launchPhase && m_state == STATE_HOLD_KITE) {
                kite->Launch();
            }
            if (m_anims[ANIM_LAUNCH].GetPhase() < 0.99f) {
                m_anims[ANIM_LAUNCH].m_weight = 1.0f;
            } else {
                m_anims[ANIM_LAUNCH].m_weight = -1.0f;
                if (m_state == STATE_HOLD_KITE) {
                    m_state = STATE_RUN;
                }
            }
        } else {
            m_anims[ANIM_LAUNCH].m_weight = -1.0f;
            if (m_state == STATE_HOLD_KITE) {
                m_state = STATE_RUN;
            }
        }
    }

    if (launch && m_state == STATE_HOLD_KITE && m_anims[ANIM_LAUNCH].m_lastWeight < 0.0f) {
        IScript* script = self->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnLaunch", &script->m_table, script->GetUserObject())) {
            gmCallScript::Thread()->m_user = (int)self;
            gmCallScript::End();
        }
        if (m_anims[ANIM_LAUNCH].m_anim != 0) {
            m_animController.FadeOutAll(0.1f);
            m_anims[ANIM_LAUNCH].m_weight = 1.0f;
        }
    }
    if (!jumping && (m_state == STATE_RUN || m_state == STATE_HOLD_KITE)) {
        UpdateRunAnims(mover, anim);
    }
    m_animController.EndUpdate();
    AvoidOtherRunner();
}

// 0x800F7534
void IThink_TW_GroundPlayer::Release() {
    this->~IThink_TW_GroundPlayer();
    MemFree(this);
}

// 0x800F7578
// Fetches a crashed kite, goes for clams, or moves so the kite can catch some
void IThink_TW_GroundPlayer::UpdateAI(bool* a_jump, bool* a_launch, float a_dt) {
    GameObject* self = IComponent::m_owner;
    SBLevel* world = static_cast<SBLevel*>(self->m_world);
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    TWGroundPlayer* owner = GetGroundPlayer();
    IThink_TW_Manager* manager = static_cast<IThink_TW_Manager*>(GetObject(owner->m_manager)->m_think);
    GameObject* kiteObject = GetObject(owner->m_kite);
    IThink_TW_KitePlayer* kite = static_cast<IThink_TW_KitePlayer*>(kiteObject->m_think);
    Vector3 position(RwFrameGetLTM(self->m_frame)->pos);
    Vector3 kitePosition(RwFrameGetLTM(kiteObject->m_frame)->pos);
    mover->SetTopSpeed(m_topSpeed);

    float wind = manager->GetWind();
    RwV3d target;
    float otherX;
    bool go = false;
    float direction = 0.0f;
    bool follow = true;
    if (m_aiFetchingKite) {
        follow = false;
        if (kite->m_state == IThink_TW_KitePlayer::STATE_LAUNCHED ||
            kite->m_state == IThink_TW_KitePlayer::STATE_FLY) {
            m_aiFetchingKite = false;
        }
        if (m_state != STATE_HOLD_KITE) {
            go = true;
            target.x = kitePosition.x;
            target.y = kitePosition.y;
            target.z = kitePosition.z;
        } else {
            *a_launch = true;
        }
    } else if (IsKiteDown(kite)) {
        m_aiFetchingKite = true;
        return;
    } else if (!kite->m_ropeTight && kitePosition.y < m_aiLowKiteHeight) {
        go = false;
        direction = wind > 0.0f ? -1.0f : 1.0f;
    } else {
        Vector3 clam(position);
        if (manager->FindNearestClam(&clam.x) && clam.x > m_aiClamMinX && clam.x < m_aiClamMaxX) {
            go = true;
            target.x = clam.x;
            target.y = clam.y;
            target.z = clam.z;
            if (clam.y > m_aiJumpClamMinHeight && clam.y < m_aiJumpClamMaxHeight) {
                *a_jump = true;
            }
        } else if (!kite->m_ropeTight) {
            go = false;
            direction = wind > 0.0f ? -1.0f : 1.0f;
        } else {
            // Heads for a clam near the kite, downwind of it
            for (int i = 0; i < manager->m_clams.m_size; i++) {
                GameObject* object = GetObject(manager->m_clams[i].m_object);
                if (object != 0) {
                    float clamX = object->m_frame->modelling.pos.x;
                    float away = clamX - kitePosition.x;
                    if (Sign(away) == Sign(wind) && fabsf(away) < 4.0f) {
                        direction = Sign(clamX - kitePosition.x);
                        break;
                    }
                }
            }
            if (direction == 0.0f && kite->m_clamCount > 0) {
                // Stays downwind of the other runner
                bool found = false;
                for (int i = 0; i < world->m_playerObjects.m_size; i++) {
                    GameObject* object = GetObjectCopy(world->m_playerObjects[i]);
                    if (object != 0 && object->GetType() == GOT_TW_GROUND_PLAYER && object != self) {
                        found = true;
                        otherX = RwFrameGetLTM(object->m_frame)->pos.x;
                    }
                }
                if (found) {
                    direction = Sign(position.x + wind - otherX);
                }
            }
            if (direction == 0.0f) {
                // Now and then picks a new way at random
                if (RandRange(0.0f, 1.0f) < 0.2f) {
                    if (RandRange(0.0f, 1.0f) < 0.53f) {
                        m_aiRandomDirection = -Sign(wind);
                    } else {
                        m_aiRandomDirection = Sign(wind);
                    }
                }
                direction = m_aiRandomDirection;
            }
        }
    }

    m_aiSteer = Lesser(g_aiSteerMax, Greater(g_aiSteerMin, m_aiSteer + 2.0f * (direction * a_dt)));
    if (go) {
        target.y = 0.0f;
        mover->ClearScriptFlags(MOVE_OPT_DIRECTION);
        mover->SetTarget(reinterpret_cast<Vector3*>(&target));
        mover->SetFlags(MOVE_STATE_TO_TARGET);
    } else if (m_aiSteer != 0.0f) {
        mover->AddScriptFlags(MOVE_OPT_DIRECTION);
        mover->SetTarget(&Vector3(m_aiSteer, 0.0f, 0.0f));
        mover->SetFlags(MOVE_STATE_TO_TARGET);
    } else {
        Vector3 away(kitePosition.x - position.x, 0.0f, kitePosition.z - position.z);
        if (sqrtf(away.LengthSquared()) < 1.0f) {
            follow = false;
        }
        if (follow) {
            mover->ClearScriptFlags(MOVE_OPT_DIRECTION);
            mover->SetTarget(&kitePosition);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        } else {
            mover->SetFlags(0);
        }
    }
    // Jumps over a tumbleweed (never: a leftover, there are none)
    if (kite->m_state != IThink_TW_KitePlayer::STATE_CARRIED) {
        Vector3 here(RwFrameGetLTM(IComponent::m_owner->m_frame)->pos);
        if (static_cast<IThink_TW_Manager*>(GetObject(owner->m_manager)->m_think)
                ->IsTumbleweedNear(&here.x, m_aiJumpTumbleweedDistance)) {
            *a_jump = true;
        }
    }
}

// 0x800F7E68
// Blends idle and run by its speed, and tells the script when it starts and stops running
void IThink_TW_GroundPlayer::UpdateRunAnims(IMoveBiPed* a_mover, IAnimate* a_anim) {
    float speed = fabsf(a_mover->GetActualVelocity()->x);
    int idle = ANIM_IDLE;
    int run = ANIM_RUN;
    if (m_state == STATE_HOLD_KITE) {
        idle = ANIM_HOLD_KITE_IDLE;
        run = ANIM_HOLD_KITE_RUN;
    }
    if (speed < 0.01f) {
        m_anims[idle].m_weight = 1.0f;
        m_anims[run].m_weight = -1.0f;
    } else {
        if (m_animController.BlendBySpeed(speed, &m_anims[idle], &m_anims[run])) {
            a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
        } else {
            a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
            m_anims[idle].m_weight = -1.0f;
            m_anims[run].m_weight = 1.0f;
        }
    }
    bool running = m_anims[run].m_weight > 0.15;
    if (running != m_running) {
        m_running = running;
        IScript* script;
        const char* name = "OnRunStop";
        if (running) {
            name = "OnRunStart";
        }
        script = IComponent::m_owner->m_script;
        if (script != 0 && gmCallScript::BeginObject(name, &script->m_table, script->GetUserObject())) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::End();
        }
    }
}

// 0x800F81C4
// Keeps the two runners apart, across the direction they run
void IThink_TW_GroundPlayer::AvoidOtherRunner() {
    GameObject* self = IComponent::m_owner;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    if (mover != 0) {
        float otherX = 0.0f;
        SBLevel* world = static_cast<SBLevel*>(self->m_world);
#if AVOID_UB
        GameObject* other = self;  // for a level with no players
#else
        GameObject* other;
#endif
        for (int i = 0; i < world->m_playerObjects.m_size; i++) {
            other = GetObjectCopy(world->m_playerObjects[i]);
            if (other != self && other->GetType() == GOT_TW_GROUND_PLAYER) {
                otherX = other->m_frame->modelling.pos.x;
                break;
            }
        }
        Vector3 position(self->m_frame->modelling.pos);
        float push = 0.0f;
        float gap = 2.0f - fabsf(otherX - position.x);
        if (gap > 0.0f) {
            push = AddScaled(push, gap, 0.2f);
            if ((int)other > (int)self) {
                push = -push;
            }
        }
        Vector3 offset(0.0f, 0.0f, (m_startZ + push) - position.z);
        mover->MoveBy(&offset, true);
    }
}

// 0x800F8320
void IThink_TW_GroundPlayer::UpdateScripted(float a_dt) {
    GameObject* self = IComponent::m_owner;
    IAnimate* anim = self->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(self->m_move);
    m_animController.BeginUpdate(anim);
    UpdateRunAnims(mover, anim);
    m_animController.EndUpdate();
}

// 0x800F8388
void IThink_TW_GroundPlayer::NameAnimations() {
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_JUMP].m_name = "Jump";
    m_anims[ANIM_JUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_JUMP].m_blendInTime = 0.0f;
    m_anims[ANIM_JUMP].m_blendOutTime = 20.0f;
    m_anims[ANIM_FALL].m_name = "Fall";
    m_anims[ANIM_FALL].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_FALL].m_blendInTime = 0.1f;
    m_anims[ANIM_FALL].m_blendOutTime = 0.4f;
    m_anims[ANIM_PICK_UP_KITE].m_name = "PickUpKite";
    m_anims[ANIM_PICK_UP_KITE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_PICK_UP_KITE].m_blendInTime = 0.1f;
    m_anims[ANIM_PICK_UP_KITE].m_blendOutTime = 0.4f;
    m_anims[ANIM_HOLD_KITE_IDLE].m_name = "HoldKiteIdle";
    m_anims[ANIM_HOLD_KITE_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_HOLD_KITE_RUN].m_name = "HoldKiteRun";
    m_anims[ANIM_HOLD_KITE_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_LAUNCH].m_name = "Launch";
    m_anims[ANIM_LAUNCH].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_LAUNCH].m_blendInTime = 0.1f;
    m_anims[ANIM_LAUNCH].m_blendOutTime = 0.4f;
}

// 0x800F84D0
void IThink_TW_GroundPlayer::StartTumble() {
    if (m_state != STATE_TUMBLE) {
        m_animController.BeginUpdate(IComponent::m_owner->m_animate);
        if (m_anims[ANIM_FALL].m_lastWeight < 0.0f && m_anims[ANIM_FALL].m_anim != 0) {
            m_animController.FadeOutAll(0.1f);
            m_anims[ANIM_FALL].m_weight = 1.0f;
            m_state = STATE_TUMBLE;
            IScript* script = IComponent::m_owner->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnTumble", &script->m_table, script->GetUserObject())) {
                gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                gmCallScript::End();
            }
        }
        m_animController.EndUpdate();
    }
}

// 0x800F8764
bool IThink_TW_GroundPlayer::HasKite() {
    return m_state == STATE_PICK_UP || m_state == STATE_HOLD_KITE;
}

// 0x800F8784
bool IThink_TW_GroundPlayer::PickUpKite() {
    if (m_state == STATE_RUN) {
        m_state = STATE_FETCH_KITE;
        return false;
    }
    if (m_state == STATE_PICK_UP && m_anims[ANIM_PICK_UP_KITE].m_lastWeight > 0.0f &&
        m_anims[ANIM_PICK_UP_KITE].m_blend != 0 &&
        m_anims[ANIM_PICK_UP_KITE].GetPhase() > m_pickUpPhase) {
        return true;
    }
    return false;
}

// 0x800F87F4
// TW_GroundPlayerSetControl(on): whether the pad or computer steers it
int gmfTW_GroundPlayerSetControl(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_TW_GroundPlayer* runner = GetGroundPlayerPart(object);
    if (runner == 0) {
        return GM_EXCEPTION;
    }
    runner->m_hasControl = on != 0;
    return GM_OK;
}

// 0x800F88C4
// TW_GroundPlayerSetScriptedState(on): a leftover, no script calls it
int gmfTW_GroundPlayerSetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_TW_GroundPlayer* runner = GetGroundPlayerPart(object);
    if (runner == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != (runner->m_state == IThink_TW_GroundPlayer::STATE_SCRIPTED)) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(runner->IComponent::m_owner->m_move);
        if (on != 0) {
            runner->m_savedScriptFlags = mover->GetScriptFlags();
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(runner->m_topSpeed);
            runner->m_state = IThink_TW_GroundPlayer::STATE_SCRIPTED;
        } else {
            mover->SetScriptFlags(runner->m_savedScriptFlags);
            mover->SetTopSpeed(0.0f);
            runner->m_state = IThink_TW_GroundPlayer::STATE_RUN;
        }
        mover->SetFlags(0);
    }
    return GM_OK;
}

// 0x800F8A5C
// TW_GroundPlayerBeginChangeOver(begin): for the half-time swap of kites and runners
int gmfTW_GroundPlayerBeginChangeOver(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_TW_GroundPlayer* runner = GetGroundPlayerPart(object);
    if (runner == 0) {
        return GM_EXCEPTION;
    }
    bool begin = false;
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_INT_PARAM(flag, 0);
        begin = flag != 0;
    }
    if (begin) {
        runner->m_changingOver = 1;
    }
    return GM_OK;
}

// The names are real (scripts)
gmFunctionEntry s_TW_GroundPlayerLib[] = {
    {"TW_GroundPlayerSetControl", gmfTW_GroundPlayerSetControl},
    {"TW_GroundPlayerSetScriptedState", gmfTW_GroundPlayerSetScriptedState},
    {"TW_GroundPlayerBeginChangeOver", gmfTW_GroundPlayerBeginChangeOver},
};

// 0x800F8B40
void BindTWGroundPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TW_GroundPlayerLib, ARRAY_SIZE(s_TW_GroundPlayerLib));
}
