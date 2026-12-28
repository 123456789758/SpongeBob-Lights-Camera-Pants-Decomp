// Loot Scootin': The player's think part: walking with a leaning stack of gold ingots, loading
// them, losing them and putting them in the chest, and the LSPlayer_ script functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.

#include "engine/macros.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/bonus/lootscootin/LSHelpers.h"
#include "game/minigames/bonus/lootscootin/IThink_LSPlayer.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/minigames/bonus/lootscootin/LSPlayer.h"
#include "game/system/CallScriptFunction.h"
#include "game/system/SBZone.h"
#include "game/rendering/Viewport.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/util/Rotation.h"
#include "game/minigames/bonus/lootscootin/LSManager.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Manager.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Dutchman.h"
#include "game/minigames/bonus/lootscootin/LSDutchman.h"
#include "game/minigames/bonus/lootscootin/LSBot.h"
#include "engine/physics/Transform.h"
#include "engine/camera/CameraModeUtil.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionBox.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/physics/CollisionTrigger.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/Zone.h"
#include "engine/input/Input.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "engine/objects/parts/IPfx.h"
#include "game/minigames/bonus/lootscootin/LSPlayerScriptCalls.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "engine/world/ObjectWorld.h"

inline Vector3::Vector3() {}

// The animation events whose times are read
static const char s_releaseEvent[] = "release";
static const char s_dustEvent[] = "dust";

// The pad's load button
enum { LS_BUTTON_LOAD = 0x76 };  // A

inline void LS_TransformPoint(Vector3* a_out, const Vector3& a_point, const RwMatrixTag& a_matrix) {
    TransformPoint(a_out, &a_point, reinterpret_cast<const Transform*>(&a_matrix));
}

inline Vector3 LS_Midpoint(const Vector3& a_first, const Vector3& a_second) {
    return Vector3((a_first.x + a_second.x) / 2.0f, (a_first.y + a_second.y) / 2.0f,
                   (a_first.z + a_second.z) / 2.0f);
}

inline void LS_SetIdentity(RwMatrixTag& a_matrix) {
    a_matrix.right.x = 1.0f;
    a_matrix.up.x = 0.0f;
    a_matrix.at.x = 0.0f;
    a_matrix.pos.x = 0.0f;
    a_matrix.right.y = 0.0f;
    a_matrix.up.y = 1.0f;
    a_matrix.at.y = 0.0f;
    a_matrix.pos.y = 0.0f;
    a_matrix.right.z = 0.0f;
    a_matrix.up.z = 0.0f;
    a_matrix.at.z = 1.0f;
    a_matrix.pos.z = 0.0f;
    a_matrix.pad3 = a_matrix.pad2 = a_matrix.pad1 = a_matrix.flags = 0;
}

// A turn about the z axis
inline void LS_SetRotationZ(RwMatrixTag& a_matrix, float a_angle) {
    LS_SetIdentity(a_matrix);
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.right.x = cosine;
    a_matrix.right.y = sine;
    a_matrix.up.y = cosine;
    a_matrix.up.x = -sine;
}

// A turn about the y axis
inline void LS_SetRotationY(RwMatrixTag& a_matrix, float a_angle) {
    LS_SetIdentity(a_matrix);
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.at.x = sine;
    a_matrix.right.x = cosine;
    a_matrix.at.z = cosine;
    a_matrix.right.z = -sine;
}

int gmfLSPlayer_SetScriptedState(gmThread* a_thread);

// 0x80263950
IThink_LSPlayer::IThink_LSPlayer() :
    m_loadStep(0), m_isInLoadZone(false), m_isPlayingOneShot(false) {
    m_isCollisionPending = 0;
    m_areEventTimesRead = false;
    m_isReleasePending = false;
    unk6BC = -100.0f;
    m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    m_extraForce = 0.0f;
    m_extraForceStart = -100.0f;
    m_time = 0.0f;
    m_oneShotPhase = 0.0f;
    m_isOneShotStarted = false;
    m_isCarried = false;
    m_savedTurnSpeed = 0.0f;
    m_savedHardBrakeSpeed = -1.0f;
    m_isCarryTurning = false;
    m_hasNoHandBones = false;
    m_bot = 0;
    m_shakeDustTime = 0.0f;
    m_shakeReleaseTime = 0.0f;
    m_loadReleaseTime = 0.0f;
    m_unloadReleaseTime = 0.0f;
    m_fallLeftReleaseTime = 0.0f;
    m_fallRightReleaseTime = 0.0f;
    m_selfLeanSpeed = 0.0f;
    m_savedBlockMask = 0;
}

// 0x80263A90
IThink_LSPlayer::~IThink_LSPlayer() {
    if (m_bot != 0) {
        m_bot->~LSBot();
        MemFree(m_bot);
        m_bot = 0;
    }
}

// 0x80263B94
IThink_LSPlayer* CreateIThink_LSPlayer(GameObject* a_object, LSPlayerData* a_data) {
    IThink_LSPlayer* part = (IThink_LSPlayer*)MemAlloc(sizeof(IThink_LSPlayer), 0);
    new (part) IThink_LSPlayer;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    part->m_isAvoidingWalls = true;
    part->m_botDelay = 0.0f;
    part->m_state = LS_PLAYER_PLAYING;
    part->m_params = a_data->m_params;
    BindLSPlayerLib(g_scriptMachine);
    return part;
}

// 0x80263CEC
void IThink_LSPlayer::Release() {
    for (int i = 0; i < m_stack.m_count; i++) {
        GameObject* ingot = GetObject(m_stack.m_ingots[i]);
        if (ingot != 0) {
            ingot->Destroy();
        }
    }
    m_stack.m_ingots.Clear();
    this->~IThink_LSPlayer();
    MemFree(this);
}

// 0x80263DE4
bool IThink_LSPlayer::Activate() {
    IThinkPlayer::Activate();
    IMoveBiPed* mover = GetMover();
    m_savedTurnSpeed = mover->GetTurnSpeed();
    m_savedHardBrakeSpeed = mover->GetHardBrakeSpeed();
    if (!IsPadControlled()) {
        m_bot = (LSBot*)MemAlloc(sizeof(LSBot), 0);
        new (m_bot) LSBot;
        m_bot->SetPlayer(GetPlayerObject()->m_handle);
        m_bot->Start();
    }
    ICollide* collision = GetPlayerObject()->m_collide;
    if (collision != 0 && collision->m_object != 0) {
        m_savedBlockMask = collision->m_object->m_blockMask;
    }
    return true;
}

// 0x80263ED4
void IThink_LSPlayer::Deactivate() {
    IThinkPlayer::Deactivate();
}

// An animation, as the thing its events are read from
static inline const AnimEventLookup& GetAnimEvents(const AnimControllerEntry& a_anim) {
    return *reinterpret_cast<const AnimEventLookup*>(&a_anim);
}

// 0x80263EF4
void IThink_LSPlayer::ReadEventTimes() {
    if (!m_areEventTimesRead && IsSetReady(m_animController)) {
        GetAnimEvents(m_anims[ANIM_SHAKE]).FindEventTime(s_dustEvent, &m_shakeDustTime);
        GetAnimEvents(m_anims[ANIM_SHAKE]).FindEventTime(s_releaseEvent, &m_shakeReleaseTime);
        GetAnimEvents(m_anims[ANIM_LOAD_INGOT]).FindEventTime(s_releaseEvent, &m_loadReleaseTime);
        GetAnimEvents(m_anims[ANIM_UNLOAD_INGOT]).FindEventTime(s_releaseEvent, &m_unloadReleaseTime);
        GetAnimEvents(m_anims[ANIM_FALL_LEFT]).FindEventTime(s_releaseEvent, &m_fallLeftReleaseTime);
        GetAnimEvents(m_anims[ANIM_FALL_RIGHT]).FindEventTime(s_releaseEvent,
                                                              &m_fallRightReleaseTime);
        m_areEventTimesRead = true;
    }
}

// 0x80264048
void IThink_LSPlayer::DropOldContacts() {
    for (unsigned int i = 0; i < m_contacts.m_size;) {
        if (m_frameContacts.Find(m_contacts.m_data[i]) == -1) {
            m_contacts.RemoveAt(i);
        } else {
            i++;
        }
    }
    m_frameContacts.Resize(0);
}

// 0x80264144
void IThink_LSPlayer::Update(float a_dt) {
    LSPlayer* player = static_cast<LSPlayer*>(GetSelf());
    player->m_areArmsPosed = false;
    m_time += a_dt;
    switch (m_state) {
    case LS_PLAYER_PLAYING:
        UpdatePlaying(a_dt);
        break;
    case LS_PLAYER_SCRIPTED:
    default:
        UpdateScripted(a_dt);
        break;
    case LS_PLAYER_LOADING:
        UpdateLoading(a_dt);
        break;
    case LS_PLAYER_UNLOADING:
        UpdateUnloading(a_dt);
        break;
    case LS_PLAYER_FALLING:
        UpdateFalling(a_dt);
        break;
    }
    UpdateAnimations(a_dt);
    PlaceStack();
    GetManager()->NotePlayerUpdated(GetPlayerObject());
    IMoveBiPed* mover = GetMover();
    m_velocity = *mover->GetActualVelocity() + *mover->GetImpulse();
    UpdateCarryTurn(a_dt, m_stack.m_count > 0 && m_state != LS_PLAYER_LOADING);
    if (m_isReleasePending && (!IsPlayingOneShot(ANIM_SHAKE) || m_oneShotPhase > m_shakeDustTime)) {
        CallScriptFunction(GetPlayerObject(), "OnReleased");
        m_isReleasePending = false;
    }
    RestoreCollision();
}

// 0x8026433C
void IThink_LSPlayer::SetHolder(GameObject* a_holder) {
    if (a_holder != 0) {
        m_holder = a_holder->m_handle;
    } else {
        m_holder.m_value = 0;
    }
}

// 0x8026435C
void IThink_LSPlayer::UpdatePlaying(float a_dt) {
    if (m_isCarried || m_isPlayingOneShot) {
        GetMover()->SetFlags(0);
        if (m_isCarried && m_stack.m_count > 0 &&
            (!IsPlayingOneShot(ANIM_SHAKE) || m_oneShotPhase > m_shakeReleaseTime)) {
            ScatterStack();
        }
    } else {
        UpdateControls(a_dt);
    }
    UpdateLean(a_dt);
}

// 0x8026443C
void IThink_LSPlayer::UpdateControls(float a_dt) {
    IMoveBiPed* mover = GetMover();
    if (m_padIndex >= 0) {
        Viewport* view = ViewportAt(m_viewIndex);
        GameObject* camera = view != 0 ? view->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float limit;
            float stickX = pad->GetAxis(0) / 127.0f;
            float stickY = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                const RwMatrixTag* cameraMatrix = RwFrameGetLTM(camera->m_frame);
                Vector3 forward(cameraMatrix->at);
                Vector3 right(cameraMatrix->right);
                Vector3 move(0.0f, 0.0f, 0.0f);
                Vector3 flat;
                flat = forward;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickY;
                move += flat;
                flat = right;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -stickX;
                move += flat;
                float topSpeed = GetLoadedTopSpeed();
                move *= topSpeed;
                float animSpeed = m_animController.m_playSpeed;
                float speed = animSpeed * sqrtf(move.LengthSquared());
                limit = topSpeed * animSpeed;
                if (speed < limit) {
                    limit = speed;
                }
                if (limit < topSpeed / 10.0f) {
                    limit = 0.0f;
                }
                Normalize(move);
                mover->SetTopSpeed(limit);
                if (limit > 1e-6f) {
                    mover->SetTarget(&move);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                } else {
                    mover->SetFlags(0);
                }
            }
            HandleLoadButton(pad->IsHeld(LS_BUTTON_LOAD));
        } else {
            mover->SetFlags(0);
        }
    } else {
        UpdateBot(a_dt);
    }
    m_stack.m_pushX = mover->GetActualVelocity()->x;
}

// 0x80264BAC
void IThink_LSPlayer::HandleLoadButton(bool a_isPressed) {
    if (a_isPressed) {
        if (m_stack.m_count > 0 && IsInChestZone()) {
            ReleaseStack(false, 0);
        } else if (m_isInLoadZone && m_stack.m_count < m_params.m_maxIngots) {
            SetState(LS_PLAYER_LOADING);
        }
        m_isLoadButtonDown = true;
    } else {
        m_isLoadButtonDown = false;
    }
}

// 0x80264D20
void IThink_LSPlayer::UpdateCarryTurn(float a_dt, bool a_isCarrying) {
    IMoveBiPed* mover = GetMover();
    if (m_isCarryTurning != a_isCarrying) {
        if (a_isCarrying) {
            mover->SetTurnSpeed(0.0f);
            mover->SetHardBrakeSpeed(-1.0f);
        } else {
            mover->SetTurnSpeed(m_savedTurnSpeed);
            mover->SetHardBrakeSpeed(m_savedHardBrakeSpeed);
            mover->SetHeadingOffset(&g_identityMatrix);
        }
        if (m_isCarryTurning != a_isCarrying) {
            SetCarryCollision(a_isCarrying);
        }
        m_isCarryTurning = a_isCarrying;
    }
    if (m_isCarryTurning) {
        bool turned = false;
        Matrix matrix = GetPlayerObject()->m_frame->modelling;
        Vector3 dir(0.0f, 0.0f, 1.0f);
        if (TurnTowardsAboutY(&matrix, &dir, 3.14159265f * (a_dt * m_savedTurnSpeed) / 180.0f)) {
            turned = true;
        }
        RwMatrixOptimize(&matrix, 0);
        PlaceObject(GetPlayerObject(), &matrix);
        if (turned) {
            if (mover->GetFlags() == MOVE_STATE_TO_TARGET) {
                Vector3 target = mover->GetRelativeTarget();
                const RwV3d& forward = GetPlayerObject()->m_frame->modelling.at;
                Vector3 facing(forward);
                facing.y = 0.0f;
                Normalize(facing);
                if (!IsZero(facing)) {
                    float angle = -GetTurnAngle2D(facing.x, facing.z, target.x, target.z);
                    RenderMatrix turn;
                    LS_SetRotationY(turn.m_matrix, angle);
                    mover->SetHeadingOffset(&turn.m_matrix);
                }
            }
        } else {
            mover->SetFlags(0);
        }
    }
}

static inline ICollide* GetCollide(GameObject* a_object) {
    return a_object->m_collide;
}

// 0x802651A0
void IThink_LSPlayer::SetCarryCollision(bool a_isCarrying) {
    Vector3 extent;
    Vector3 centre;
    extent.x = extent.y = extent.z = 0.0f;
    centre.x = centre.y = centre.z = 0.0f;
    if (a_isCarrying) {
        centre = Vector3(0.0f, 0.7f, 0.2f);
        extent = Vector3(0.3f, 0.7f, 0.4f);
    } else {
        centre = Vector3(0.0f, 0.7f, 0.0f);
        extent = Vector3(0.2f, 0.7f, 0.2f);
    }
    ICollide* collision = GetCollide(GetPlayerObject());
    CollisionBox* box = static_cast<CollisionBox*>(collision->m_object);
    collision->Enable(false);
    collision->m_offset = centre;
    box->SetExtent(&extent);
    box->m_group = GROUP_LEVEL_ONLY;
    box->m_blockMask = 0;
    IThink_LS_Manager* manager = GetManager();
    unsigned int tries = 0;
    while (!IsBoxClear(GetPlayerObject(), 0)) {
        Matrix matrix = GetPlayerObject()->m_frame->modelling;
        Vector3 pos(matrix.pos);
        MoveTowards(&pos.z, 0.0f, 0.1f);
        if (fabsf(pos.x - manager->m_minX) < 1.0f || fabsf(pos.x - manager->m_maxX) < 1.0f) {
            MoveTowards(&pos.x, 0.0f, 0.1f);
        } else if (pos.x < 0.0f) {
            pos.x -= 0.1f;
        } else {
            pos.x += 0.1f;
        }
        matrix.pos.x = pos.x;
        matrix.pos.y = pos.y;
        matrix.pos.z = pos.z;
        PlaceObject(GetPlayerObject(), &matrix);
        if (++tries > 3) {
            collision->Enable(true);
            break;
        }
    }
    m_isCollisionPending = 1;
    RestoreCollision();
}

// 0x80265464
void IThink_LSPlayer::RestoreCollision() {
    switch (m_isCollisionPending) {
    case 1:
        if (IsBoxClearOfMasks(GetPlayerObject(), GROUP_PLAYER, m_savedBlockMask, 0)) {
            m_isCollisionPending = 0;
        }
        break;
    }
}

// 0x802654C0
void IThink_LSPlayer::UpdateScripted(float a_dt) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80265508
void IThink_LSPlayer::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_CARRY_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CARRY_IDLE].m_name = "CarryIdle";
    m_anims[ANIM_LOADING_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_LOADING_IDLE].m_name = "LoadingIdle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_SLOW_CARRY_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_SLOW_CARRY_WALK].m_name = "SlowCarryWalk";
    m_anims[ANIM_FAST_CARRY_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FAST_CARRY_WALK].m_name = "FastCarryWalk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_SLOW_CARRY_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_SLOW_CARRY_RUN].m_name = "SlowCarryRun";
    m_anims[ANIM_FAST_CARRY_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FAST_CARRY_RUN].m_name = "FastCarryRun";
    m_anims[ANIM_FALL_LEFT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_FALL_LEFT].m_blendOutTime = 0.15f;
    m_anims[ANIM_FALL_LEFT].m_name = "FallLeft";
    m_anims[ANIM_FALL_RIGHT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_FALL_RIGHT].m_blendOutTime = 0.15f;
    m_anims[ANIM_FALL_RIGHT].m_name = "FallRight";
    m_anims[ANIM_SHAKE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_SHAKE].m_blendOutTime = 0.15f;
    m_anims[ANIM_SHAKE].m_name = "Shake";
    m_anims[ANIM_LOAD_INGOT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_LOAD_INGOT].m_blendOutTime = 0.15f;
    m_anims[ANIM_LOAD_INGOT].m_name = "LoadIngot";
    m_anims[ANIM_UNLOAD_INGOT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_UNLOAD_INGOT].m_blendOutTime = 0.15f;
    m_anims[ANIM_UNLOAD_INGOT].m_name = "UnloadIngot";
}

static inline AnimControllerEntry* GetOneShotAnim(IThink_LSPlayer* a_part) {
    return &a_part->m_anims[a_part->m_oneShotAnim];
}

// 0x802656E0
void IThink_LSPlayer::UpdateAnimation(float a_dt, IMoveBiPed* a_mover, IAnimate* a_model) {
    if (m_state == LS_PLAYER_FALLING) {
        if (m_isPlayingOneShot) {
            AnimControllerEntry* anim = GetOneShotAnim(this);
            if (!m_isOneShotStarted) {
                if (anim->m_blend != 0) {
                    anim->m_blend->SetPhase(0.0f);
                }
                m_isOneShotStarted = true;
            }
            anim->m_weight = 1.0f;
            if (anim->m_blend != 0) {
                anim->m_blend->m_speed = 0.0f;
            }
            float limit = 1.0f;
            if (m_stunnedBy.m_value != 0) {
                GameObject* dutchman = Deref<GameObject>(m_stunnedBy);
                if (dutchman != 0 && LS_GetDutchmanThink(dutchman)->m_state == LS_DUTCHMAN_PRODDING) {
                    limit = 0.95f;
                }
            }
            float phase = anim->m_blend != 0 ? anim->m_blend->GetPhase() : 0.0f;
            if (phase < limit) {
                phase = StepAnim(anim, a_dt, limit);
                if (anim->m_blend != 0) {
                    anim->SetSpeed(0.0f);
                }
                m_oneShotPhase = phase * (anim->m_anim != 0 ? anim->m_anim->m_duration : 0.0f);
                if (phase >= 1.0f) {
                    m_isPlayingOneShot = false;
                }
            }
        } else {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
        }
    } else {
        if (m_isPlayingOneShot) {
            float phase = 0.0f;
            AnimControllerEntry* anim = GetOneShotAnim(this);
            if (!StepAnimToEnd(anim, &m_isOneShotStarted, &phase)) {
                m_oneShotPhase = phase * (anim->m_anim != 0 ? anim->m_anim->m_duration : 0.0f);
                return;
            }
            m_oneShotPhase = phase * (anim->m_anim != 0 ? anim->m_anim->m_duration : 0.0f);
            m_isPlayingOneShot = false;
        }
        if (m_state == LS_PLAYER_LOADING) {
            if (m_anims[ANIM_LOAD_INGOT].m_weight <= 0.0f) {
                m_anims[ANIM_LOADING_IDLE].m_weight = 1.0f;
            }
        } else {
            const Vector3* velocity = a_mover->GetActualVelocity();
            float speed = sqrtf(velocity->x * velocity->x + velocity->z * velocity->z);
            bool carrying = m_stack.m_count > 0;
            int carryRun = ANIM_FAST_CARRY_RUN;
            if ((float)m_stack.m_count / (float)m_params.m_maxIngots > 0.5f) {
                carryRun = ANIM_SLOW_CARRY_RUN;
            }
            unsigned int idle = carrying ? ANIM_CARRY_IDLE : ANIM_IDLE;
            int run = carrying ? carryRun : ANIM_RUN;
            if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
                m_anims[idle].m_weight = 1.0f;
            } else if (!m_animController.BlendBySpeed(speed, &m_anims[idle], &m_anims[run]) &&
                       m_animController.BlendBySpeed(speed, &m_anims[run], 0)) {
                a_model->SetMotionSpeed(speed, BONE_SET_RUN);
            }
        }
    }
}

// The way a stack leaning by a_angle points
static inline Vector3 GetLeanDirection(float a_angle) {
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    return Vector3(-sine, cosine, 0.0f);
}

// 0x80265B8C
void IThink_LSPlayer::UpdateLean(float a_dt) {
    Vector3 pull = GetManager()->GetShipDown();
    m_stack.m_pull = Vector3(-pull.x, pull.y, -pull.z);
    if (IsLoading()) {
        m_selfLeanSpeed = 0.0f;
    } else if (m_stack.m_count > 1) {
        IMoveBiPed* mover = GetMover();
        float angle;
        float force = m_params.m_stackForce;
        float weight = GetStackWeight();
        weight += GetSkill();
        force += 0.5f * weight * m_params.m_weightForceScale;
        if (GetExtraForceTimeLeft() > 0.0f) {
            force += m_extraForce;
        }
        force = Lesser(m_params.m_stackForceMax, force);
        Vector3 up = GetLeanDirection(m_stack.m_angle);
        up *= 3.0f;
        up.x -= m_stack.m_pushX * a_dt;
        m_stack.m_pushX = 0.0f;
        up += m_stack.m_pull * force * a_dt;
        Normalize(up);
        angle = acosf(Clamp(Dot(Vector3(0.0f, 1.0f, 0.0f), up), -1.0f, 1.0f));
        if (up.x > 0.0f) {
            angle *= -1.0f;
        }
        float speed = sqrtf(mover->GetActualVelocity()->LengthSquared());
        if (speed < 0.5f) {
            float step = (1.0f - speed / 0.5f) * (m_params.m_selfLeanAcceleration * a_dt);
            if (angle > 0.0f) {
                if (m_selfLeanSpeed > 0.0f) {
                    step *= 3.0f;
                }
                m_selfLeanSpeed =
                    Clamp(m_selfLeanSpeed - step, -m_params.m_selfLeanSpeedMax, m_params.m_selfLeanSpeedMax);
            } else {
                if (m_selfLeanSpeed < 0.0f) {
                    step *= 3.0f;
                }
                m_selfLeanSpeed =
                    Clamp(m_selfLeanSpeed + step, -m_params.m_selfLeanSpeedMax, m_params.m_selfLeanSpeedMax);
            }
            float turn = 0.017453292f * m_selfLeanSpeed * a_dt;
            angle += turn;
        } else {
            m_selfLeanSpeed = 0.0f;
        }
        if (fabsf(angle) > 0.78539816f) {
            angle = angle > 0.0f ? 0.78539816f : -0.78539816f;
            ReleaseStack(true, &up);
        }
        m_stack.m_angle = angle;
        float lean = sinf(angle);
        lean *= m_params.m_leanPushScale * (m_stack.m_count - 1);
        Vector3 push = AsVector3(GetPlayerObject()->m_frame->modelling.right);
        push *= -lean * a_dt;
        mover->MoveBy(&push, 1);
    } else {
        m_stack.m_angle = 0.0f;
        m_selfLeanSpeed = 0.0f;
    }
    int steps = (int)(m_stack.m_angle / 0.051836282f);
    if (labs(m_stack.m_angleSteps - steps) > 1) {
        LS_CallScriptWithFloat(GetPlayerObject(), "OnStackAngleChanged", 180.0f * m_stack.m_angle / 3.14159265f);
        m_stack.m_angleSteps = steps;
    }
}

// What the arms are posed to hold
static inline void SetBottomIngot(LSPlayer* a_player, float a_angle, float a_width) {
    a_player->m_bottomIngotAngle = a_angle;
    a_player->m_ingotWidth = a_width;
}

// 0x80266238
void IThink_LSPlayer::PlaceStack() {
    if (m_stack.m_count <= 0) {
        LSPlayer* player = static_cast<LSPlayer*>(GetSelf());
        player->m_bottomIngotAngle = 0.0f;
        player->m_ingotWidth = 0.0f;
        return;
    }
    Vector3 facing(GetPlayerObject()->m_frame->modelling.at);
    Normalize(facing);
    RenderMatrix lean;
    LS_SetRotationZ(lean.m_matrix, m_stack.m_angle);
    Matrix shipInverse = GetManager()->GetShip()->m_frame->modelling;
    MatrixInvert(&shipInverse);
    MatrixAppend(&lean.m_matrix, &shipInverse);
    Matrix playerInverse = GetPlayerObject()->m_frame->modelling;
    MatrixInvert(&playerInverse);
    Vector3 base = GetStackBase();
    RotateVector(&GetPlayerObject()->m_frame->modelling, &base);
    for (int i = m_stack.m_count - 1; i >= 0; i--) {
        GameObject* ingot = GetObject(m_stack.m_ingots[i]);
        if (ingot == 0) {
            continue;
        }
        float height = i * m_params.m_ingotSpacing;
        Vector3 pos = base;
        if (i != 0) {
            float heightSquared = height * height;
            Vector3 offset;
            offset.z = 0.0f;
            offset.y = height;
            offset.x = 0.35f * heightSquared + 0.8f * height;
            offset.x *= -m_stack.m_angle;
            if (offset.LengthSquared() > 0.01f) {
                Normalize(offset);
                offset *= height;
                pos += offset;
            }
        }
        // Facing up the deck, the top ingot can be knocked off by the level
        if (facing.z > 0.95f && i == m_stack.m_count - 1 && m_stack.m_count > 1) {
            ICollide* collision = ingot->m_collide;
            const Vector3* extent = collision->m_object->GetExtent();
            Vector3 point;
            LS_TransformPoint(&point, pos, GetPlayerObject()->m_frame->modelling);
            point += collision->m_offset;
            if (GetPlayerObject()->m_zones[0]->m_collision->TestBox(&point, extent,
                                                                    0)) {
                LS_CallScriptWithFlag(ingot, "OnFloorCollide", false, GetPlayerObject());
                QueueDestroy(g_world, ingot);
                m_stack.m_ingots.m_size--;
                m_stack.m_count--;
                continue;
            }
        }
        float share = Lerp(0.6f, 1.0f, (float)i / (float)m_stack.m_count);
        float angle = share * (m_stack.m_angle * m_params.m_ingotTurnScale);
        RenderMatrix matrix;
        LS_SetRotationZ(matrix.m_matrix, angle);
        if (i == 0) {
            SetBottomIngot(static_cast<LSPlayer*>(GetSelf()), angle,
                           ingot->m_collide->m_object->GetExtent()->x);
        }
        RotateVector(&playerInverse, &pos);
        matrix.m_matrix.pos.x = pos.x;
        matrix.m_matrix.pos.y = pos.y;
        matrix.m_matrix.pos.z = pos.z;
        RwMatrixOptimize(&matrix.m_matrix, 0);
        matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(ingot->m_frame, &matrix.m_matrix, 0);
    }
}

// 0x80266AF8
void IThink_LSPlayer::ScatterStack() {
    if (m_stack.m_count > 0) {
        Vector3 point;
        const Vector3& offset = GetStackBase();
        LS_TransformPoint(&point, offset, GetPlayerObject()->m_frame->modelling);
        GetManager()->ScatterStack(GetPlayerObject(), point, m_stack.m_ingots);
        m_stack.m_count = 0;
        m_stack.m_ingots.Resize(0);
    }
}

// 0x80266BFC
void IThink_LSPlayer::ReleaseStack(bool a_isFalling, const Vector3* a_fallDirection) {
    if (m_stack.m_count > 0) {
        if (a_isFalling) {
            if (m_bot != 0) {
                m_bot->m_fallCount++;
            }
            SetState(LS_PLAYER_FALLING);
            Matrix inverse = GetPlayerObject()->m_frame->modelling;
            MatrixInvert(&inverse);
            float dirX = a_fallDirection->x;
            float dirY = a_fallDirection->y;
            float dirZ = a_fallDirection->z;
            Vector3 direction(dirX, dirY, dirZ);
            RotateVector(&inverse, &direction);
            if (Dot(Vector3(GetPlayerObject()->m_frame->modelling.right), direction) < 0.0f) {
                PlayOneShot(ANIM_FALL_RIGHT);
            } else {
                PlayOneShot(ANIM_FALL_LEFT);
            }
        } else {
            if (m_bot != 0) {
                m_bot->m_fallCount = 0;
            }
            SetState(LS_PLAYER_UNLOADING);
        }
    }
}

// 0x80266F28
void IThink_LSPlayer::AddIngot() {
    m_stack.m_count++;
    GameObject* ingot = GetPlayerObject()->m_world->CreateObject(m_params.m_ingotTemplate, 0,
                                                                 GetPlayerObject()->m_zones[0]->m_data->m_name, 0);
    if (ingot != 0) {
        ingot->m_collide->Enable(false);
        SetThinkUpdating(ingot->m_move, false);
        IHierarchy* child = ingot->GetOrCreateHierarchy();
        GetPlayerObject()->GetOrCreateHierarchy()->AddChild(child, 0);
        m_stack.m_ingots.AddNew() = ingot;
        CallScriptFunction(GetPlayerObject(), "OnIngotLoaded");
    }
}

// 0x80267040
void IThink_LSPlayer::UpdateLoading(float a_dt) {
    IMoveBiPed* mover = GetMover();
    mover->SetSpeed(0.0f);
    Vector3 facing(0.0f, 0.0f, -1.0f);
    mover->SetTarget(&facing);
    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
    m_stack.m_angle = 0.0f;
    switch (m_loadStep) {
    case LOAD_WAITING:
        if (m_stack.m_count >= m_params.m_maxIngots) {
            SetState(LS_PLAYER_PLAYING);
        } else {
            UpdateLoadingInput(a_dt);
        }
        break;
    case LOAD_REACHING:
        if (!IsPlayingOneShot(ANIM_LOAD_INGOT) || m_oneShotPhase > m_loadReleaseTime) {
            SetLoadStep(LOAD_ADDING);
        }
        break;
    case LOAD_ADDING:
        AddIngot();
        SetLoadStep(LOAD_FINISHING);
        break;
    case LOAD_FINISHING:
        if (!IsPlayingOneShot(ANIM_LOAD_INGOT) || m_oneShotPhase >= 1.0f) {
            SetLoadStep(LOAD_WAITING);
        }
        break;
    default:
        SetState(LS_PLAYER_PLAYING);
        break;
    }
}

// 0x8026737C
void IThink_LSPlayer::UpdateUnloading(float a_dt) {
    if (!IsPlayingOneShot(ANIM_UNLOAD_INGOT) || m_oneShotPhase > m_unloadReleaseTime) {
        GetManager()->ThrowIntoChest(this, m_stack.m_ingots);
        CallScriptFunction(GetPlayerObject(), "OnIngotsReleasedToChest");
        m_stack.m_ingots.Resize(0);
        m_stack.m_count = 0;
        SetState(LS_PLAYER_PLAYING);
    }
}

// 0x802674F8
void IThink_LSPlayer::UpdateFalling(float a_dt) {
    bool release;
    bool done = false;
    if (IsPlayingOneShot(ANIM_FALL_LEFT)) {
        release = m_oneShotPhase > m_fallLeftReleaseTime;
    } else if (IsPlayingOneShot(ANIM_FALL_RIGHT)) {
        release = m_oneShotPhase > m_fallRightReleaseTime;
    } else {
        release = true;
        done = true;
    }
    if (release && m_stack.m_count > 0) {
        if (m_bot != 0) {
            m_bot->m_fallCount++;
        }
        if (fabsf(m_stack.m_angle) <= 0.62831855f) {
            ScatterStack();
        } else {
            Vector3 point;
            const Vector3& offset = GetStackBase();
            LS_TransformPoint(&point, offset, GetPlayerObject()->m_frame->modelling);
            GetManager()->ToppleStack(GetPlayerObject(), point, m_stack.m_ingots);
            m_stack.m_count = 0;
            m_stack.m_ingots.Resize(0);
        }
        CallScriptFunction(GetPlayerObject(), "OnIngotsDropped");
    }
    if (done) {
        SetState(LS_PLAYER_PLAYING);
    }
}

// Whether the computer player has something else to do than loading
static inline bool HasStoppedCollecting(const LSBot* a_bot) {
    return a_bot->m_goal != LS_BOT_COLLECT;
}

// 0x80267890
void IThink_LSPlayer::UpdateLoadingInput(float a_dt) {
    bool stop = false;
    bool pressed = false;
    if (m_padIndex < 0) {
        m_bot->Update(a_dt);
        stop = HasStoppedCollecting(m_bot);
        if (m_bot->m_buttons & LS_BOT_PRESS_LOAD) {
            pressed = true;
        }
    } else {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad == 0) {
            return;
        }
        if (pad->GetAxis(1) / 127.0f > 0.5f) {
            stop = true;
        }
        if (pad->JustPressed(LS_BUTTON_LOAD)) {
            pressed = true;
        }
    }
    if (stop) {
        if (m_stack.m_count != 0) {
            SetState(LS_PLAYER_PLAYING);
        }
    } else if (pressed && m_state == LS_PLAYER_LOADING && m_loadStep != LOAD_REACHING &&
               m_loadStep != LOAD_ADDING) {
        SetLoadStep(LOAD_REACHING);
    }
}

// 0x80267ADC
void IThink_LSPlayer::SetLoadStep(int a_step) {
    if (a_step == LOAD_REACHING) {
        PlayOneShot(ANIM_LOAD_INGOT);
    }
    m_loadStep = a_step;
}

// 0x80267B24
void IThink_LSPlayer::PlayOneShot(int a_anim) {
    m_oneShotAnim = a_anim;
    m_isPlayingOneShot = true;
    m_isOneShotStarted = false;
    m_oneShotPhase = 0.0f;
}

// 0x80267B44
void IThink_LSPlayer::UpdateBot(float a_dt) {
    if (m_botDelay <= 0.0f) {
        IMoveBiPed* mover = GetMover();
        if (m_isAvoidingWalls) {
            RestoreTarget(mover);
        }
        ApplyBotInput(a_dt);
        m_isAvoidingWalls = m_bot->ShouldAvoidWalls();
        if (m_isAvoidingWalls) {
            SteerAroundWalls(mover, false, -1.0f);
            if (m_steer.m_hasSavedTarget) {
                m_bot->HandleBump();
            }
        }
    } else {
        m_botDelay -= a_dt;
    }
}

// 0x80267C10
void IThink_LSPlayer::ApplyBotInput(float a_dt) {
    IMoveBiPed* mover = GetMover();
    m_bot->Update(a_dt);
    float speed = m_bot->GetSpeed() * GetLoadedTopSpeed();
    Vector3 direction = *m_bot->GetDirection();
    if (speed > 0.0f && !IsZero(direction)) {
        mover->SetTopSpeed(speed);
        mover->SetTarget(&direction);
        mover->SetFlags(MOVE_STATE_TO_TARGET);
    } else {
        mover->SetFlags(0);
    }
    bool pressed = true;
    unsigned int buttons = m_bot->m_buttons;
    if ((buttons & LS_BOT_PRESS_LOAD) == 0 && (buttons & LS_BOT_PRESS_UNLOAD) == 0) {
        pressed = false;
    }
    HandleLoadButton(pressed);
}

// 0x80267D58
bool IThink_LSPlayer::IsInChestZone() {
    GameObject* chest = GetManager()->GetChest();
    CollisionObject* body;
    CollisionTrigger* trigger;
    trigger = static_cast<CollisionTrigger*>(chest->m_collide->m_object);
    body = GetPlayerObject()->m_collide->m_object;
    return trigger->m_objects.Find(body) != -1;
}

// 0x80267DF4
Vector3 IThink_LSPlayer::GetPosition() {
    Vector3 pos(GetPlayerObject()->m_frame->modelling.pos);
    return pos;
}

// 0x80267E18
LSManager* IThink_LSPlayer::GetManagerObject() {
    if (m_manager.m_value == 0) {
        GameObject* object = g_world->FindObject(m_params.m_managerName);
        if (object != 0) {
            m_manager = object->m_handle;
        } else {
            return 0;
        }
    }
    return static_cast<LSManager*>(Deref<GameObject>(m_manager));
}

// 0x80267EBC
GameObject* IThink_LSPlayer::GetSelf() const {
    return GetPlayerObject();
}

// 0x80267EC4
IThink_LS_Manager* IThink_LSPlayer::GetManager() {
    return static_cast<LSManager*>(GetManagerObject())->GetThink();
}

// 0x80267F6C
Vector3 IThink_LSPlayer::GetMoveVelocity() {
    IMoveBiPed* mover = GetMover();
    const Vector3* impulse = mover->GetImpulse();
    const Vector3* velocity = mover->GetActualVelocity();
    return *velocity + *impulse;
}

// 0x80268008
Vector3 IThink_LSPlayer::GetChestStandPoint() {
    GameObject* chest = GetManager()->GetChest();
    float chestDepth = chest->m_collide->m_object->GetExtent()->z;
    float depth = GetPlayerObject()->m_collide->m_object->GetExtent()->z;
    return AsVector3(chest->m_frame->modelling.pos) +
           Vector3(0.0f, 0.0f, -(chestDepth - 2.0f * depth));
}

// 0x80268114
float IThink_LSPlayer::GetSkill() {
    return GetCurveValue(0, true, m_difficulty);
}

// 0x80268140
bool IThink_LSPlayer::IsLoading() const {
    return m_state == LS_PLAYER_LOADING;
}

// 0x80268154
bool IThink_LSPlayer::IsBusy() const {
    return IsLoading() || m_state == LS_PLAYER_LOADING || m_state != LS_PLAYER_PLAYING;
}

// 0x80268178
void IThink_LSPlayer::KnockOver(const Vector3* a_point, const char* a_event) {
    if (m_state != LS_PLAYER_PLAYING || m_state == LS_PLAYER_LOADING || m_isCarried) {
        return;
    }
    CallScriptFunction(GetPlayerObject(), a_event);
    SetState(LS_PLAYER_FALLING);
    const RwMatrixTag& matrix = GetPlayerObject()->m_frame->modelling;
    Vector3 right(matrix.right);
    Vector3 position(matrix.pos);
    if (Dot(right, *a_point - position) > 0.0f) {
        PlayOneShot(ANIM_FALL_RIGHT);
    } else {
        PlayOneShot(ANIM_FALL_LEFT);
    }
}

// 0x80268334
void IThink_LSPlayer::OnDutchmanStun(const GameObject* a_dutchman) {
    KnockOver(&AsVector3(a_dutchman->m_frame->modelling.pos), "OnDutchmanStun");
    if (m_state == LS_PLAYER_FALLING) {
        m_stunnedBy = a_dutchman->m_handle;
    }
}

// 0x80268394
bool IThink_LSPlayer::IsHeldBy(const GameObject& a_holder) {
    return false;
}

// 0x8026839C
void IThink_LSPlayer::OnGrabbed() {
    PlayOneShot(ANIM_SHAKE);
    CallScriptFunction(GetPlayerObject(), "OnGrabbed");
}

// Stand-in for stripped code that used this string
static const char* dummy() {
    return "OnBumpedByPlayer";
}

// 0x802683EC
void IThink_LSPlayer::SetCarried(const GameObjectHandle* a_carrier, float a_time) {
    bool wasCarried = m_isCarried;
    m_isCarried = a_carrier != 0;
    if (wasCarried != m_isCarried && a_carrier == 0) {
        m_isReleasePending = true;
        if (m_stack.m_count > 0) {
            ScatterStack();
        }
    }
}

// 0x8026859C
Vector3 IThink_LSPlayer::GetStackBase() {
    LSPlayer* player = static_cast<LSPlayer*>(
        static_cast<GameObject*>(GetPlayerObject()));
    int leftBone = player->m_leftHandBone;
    int rightBone = player->m_rightHandBone;
    if (leftBone >= 0 && rightBone >= 0) {
        Vector3 middle = LS_Midpoint(GetPlayerObject()->m_animate->GetBonePosition(leftBone, true),
                                     player->m_animate->GetBonePosition(rightBone, true));
        return middle;
    }
    if (!m_hasNoHandBones) {
        m_hasNoHandBones = true;
    }
    return Vector3(0.0f, 0.75f, 0.5f);
}

// 0x8026868C
float IThink_LSPlayer::GetExtraForceTimeLeft() const {
    return m_params.m_extraForceTime - (m_time - m_extraForceStart);
}

// 0x802686A4
float IThink_LSPlayer::GetLoadedTopSpeed() {
    return m_topSpeed * GetCurveValue(4, true, (float)m_stack.m_count / (float)m_params.m_maxIngots);
}

// 0x8026871C
float IThink_LSPlayer::GetStackWeight() {
    if (m_stack.m_count <= 1) {
        return 0.0f;
    }
    float sizeWeight = GetCurveValue(2, true, (float)m_stack.m_count / (float)m_params.m_maxIngots);
    float speed = sqrtf(m_velocity.LengthSquared());
    float topSpeedScale = GetCurveValue(4, true, (float)m_stack.m_count / (float)m_params.m_maxIngots);
    float speedRatio = speed / (m_topSpeed * topSpeedScale);
    float speedWeight = GetCurveValue(3, true, Lesser(1.0f, speedRatio));
    return 0.5f * (sizeWeight + speedWeight);
}

// 0x80268944
void IThink_LSPlayer::UpdateAnimations(float a_dt) {
    IAnimate* model = GetPlayerObject()->m_animate;
    IMoveBiPed* const mover = GetMover();
    m_animController.BeginUpdate(model);
    UpdateAnimation(a_dt, mover, model);
    if (m_anims[ANIM_LOAD_INGOT].m_blend != 0) {
        m_anims[ANIM_LOAD_INGOT].SetSpeed(m_params.m_loadAnimSpeed);
    }
    m_animController.EndUpdate();
}

// The think part of the thread's object (NULL if it isn't a player of this minigame)
static inline IThink_LSPlayer* GetScriptPlayer(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && object->GetType() == GOT_LS_PLAYER) {
        return static_cast<IThink_LSPlayer*>(object->m_think);
    }
    return 0;
}

// Named after their script functions (real); the gmf prefix is made up

// 0x802689DC
// LSPlayer_SetScriptedState(scripted)
int gmfLSPlayer_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(scripted, 0);
    IThink_LSPlayer* part = GetScriptPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (scripted) {
        part->SetState(LS_PLAYER_SCRIPTED);
    } else {
        part->SetState(LS_PLAYER_PLAYING);
    }
    return GM_OK;
}

// The same as GetScriptPlayer; the other script functions use this copy
inline IThink_LSPlayer* LS_GetThreadPlayer(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && object->GetType() == GOT_LS_PLAYER) {
        return static_cast<IThink_LSPlayer*>(object->m_think);
    }
    return 0;
}

// 0x80268C88
// LSPlayer_EnterLoadStateZone(zone, enter)
int gmfLSPlayer_EnterLoadStateZone(gmThread* a_thread) {
    IThink_LSPlayer* part = LS_GetThreadPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, zone, 0);
    GM_CHECK_INT_PARAM(enter, 1);
    part->m_isInLoadZone = enter > 0;
    return GM_OK;
}

// 0x80268D7C
// LSPlayer_SetUnloadZoneFlag(): always fails (the scripts no longer call it)
int gmfLSPlayer_SetUnloadZoneFlag(gmThread* a_thread) {
    return GM_EXCEPTION;
}

// 0x80268D84
// LSPlayer_ClearUnloadZoneFlag(): always fails (the scripts no longer call it)
int gmfLSPlayer_ClearUnloadZoneFlag(gmThread* a_thread) {
    return GM_EXCEPTION;
}

// 0x80268D8C
// LSPlayer_GetIngotCount()
int gmfLSPlayer_GetIngotCount(gmThread* a_thread) {
    IThink_LSPlayer* part = LS_GetThreadPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(part->m_stack.m_ingots.m_size);
    return GM_OK;
}

// 0x80268E64
// LSPlayer_GetIngot(index): a leftover, no script calls it
int gmfLSPlayer_GetIngot(gmThread* a_thread) {
    IThink_LSPlayer* part = LS_GetThreadPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    if (index >= 0 && index < (int)part->m_stack.m_ingots.m_size) {
        GameObject* ingot = GetObject(part->m_stack.m_ingots.m_data[index]);
        if (ingot != 0) {
            a_thread->PushUser(ingot->GetOrCreateScript()->GetUserObject());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80269008
// LSPlayer_SetReturnPoint(): always fails, and no script calls it
int gmfLSPlayer_SetReturnPoint(gmThread* a_thread) {
    return GM_EXCEPTION;
}

gmFunctionEntry s_LSPlayerLib[] = {
    { "LSPlayer_SetScriptedState", gmfLSPlayer_SetScriptedState },
    { "LSPlayer_EnterLoadStateZone", gmfLSPlayer_EnterLoadStateZone },
    { "LSPlayer_SetUnloadZoneFlag", gmfLSPlayer_SetUnloadZoneFlag },
    { "LSPlayer_ClearUnloadZoneFlag", gmfLSPlayer_ClearUnloadZoneFlag },
    { "LSPlayer_GetIngotCount", gmfLSPlayer_GetIngotCount },
    { "LSPlayer_GetIngot", gmfLSPlayer_GetIngot },
    { "LSPlayer_SetReturnPoint", gmfLSPlayer_SetReturnPoint },
};

// 0x80269010
void BindLSPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_LSPlayerLib, ARRAY_SIZE(s_LSPlayerLib));
}
