// Inflatable Pants: The player's think part: pumping up the pants to fly, steering with the air let
// out, running back in after leaving the screen, colliding, the animations and the script functions.
// The file name is made up (the original's isn't known). The script functions' names are real, the
// other names are made up.
#include "game/system/SBLevel.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Player.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/goolagoon/inflatablepants/IPManager.h"
#include "game/minigames/goolagoon/inflatablepants/IPPlayer.h"
#include "game/rendering/Viewport.h"
#include "game/util/Rotation.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Manager.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/system/SBZone.h"
#include "engine/animation/AnimBlender.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/sound/SoundManager.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "engine/camera/Camera.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"
#include "engine/scripts/ScriptValues.h"
#include "engine/objects/parts/MoveHelpers.h"
#include "engine/math/VectorSet.h"
#include "engine/math/FlatDistance.h"

inline Vector3::Vector3() {}

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);
int stricmp(const char* a_first, const char* a_second);
}

extern gmType GM_VECTOR3;
extern Input* g_input;
extern gmFunctionEntry s_IP_ManagerLib[];
extern const char* g_ipPointAllocationKey;

int gmfIP_SetScriptedVelocity(gmThread* a_thread);
int gmfIP_SetPantInflationAsProportion(gmThread* a_thread);
int gmfIP_GetVelocity(gmThread* a_thread);
int gmfIP_SetScriptedState(gmThread* a_thread);
int gmfIP_IsPlayerOnGround(gmThread* a_thread);
int gmfIP_GetPointZoneFromTrigger(gmThread* a_thread);
int gmfIP_OnDebrisCollision(gmThread* a_thread);
int gmfIP_IsInRunInSequence(gmThread* a_thread);
void BindIPPlayerLib(gmMachine* a_machine);

// The think part of the script thread's object (NULL if it isn't a player)
static inline IThink_IP_Player* ThinkOf(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_IP_PLAYER) {
        return 0;
    }
    return static_cast<IThink_IP_Player*>(object->m_think);
}

// Makes the vector a unit vector (or zero), writing all three components at once
// Its own, not Vector3Normalize.h's, which changes the code here
static inline void NormalizeVector(Vector3* a_vector) {
    float length = sqrtf(a_vector->LengthSquared());
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        float scale = 1.0f / length;
        float scaledX = a_vector->x;
        float scaledY = a_vector->y;
        float scaledZ = a_vector->z;
        scaledX *= scale;
        scaledY *= scale;
        scaledZ *= scale;
        a_vector->x = scaledX;
        a_vector->y = scaledY;
        a_vector->z = scaledZ;
    }
}

static inline void NormalizeVector(Vector3& a_vector) {
    float length = Length(a_vector);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
}

static inline Vector3 Normalized(Vector3 a_vector) {
    NormalizeVector(a_vector);
    return a_vector;
}

static inline CollisionObject* CollisionOf(GameObject* a_object) {
    return a_object->m_collide != 0 ? a_object->m_collide->m_object : 0;
}

static inline GameObject* OwnerOf(const CollisionObject* a_collision) {
    GameObject* object = 0;
    if (a_collision->m_collide != 0) {
        object = a_collision->m_collide->m_owner;
    }
    return object;
}

static inline Vector3& AsVector3(RwV3d& a_row) {
    return reinterpret_cast<Vector3&>(a_row);
}

// How long the animation lasts (0 if there's none)
static inline float LengthOf(const AnimClip* a_anim) {
    return a_anim != 0 ? a_anim->m_duration : 0.0f;
}

// 0x801C0A78
IThink_IP_Player::IThink_IP_Player()
    : unk7E8(Vector3(1.0f, 0.0f, 0.0f), 0.2f, 6.2831855f),
      m_debrisSpin(Vector3(0.0f, 1.0f, 0.0f), 0.1f, 6.2831855f),
      m_explodeSpin(Vector3(0.0f, 0.0f, 1.0f), 0.2f, 6.2831855f) {
    m_bumpSpeedLeft = 15.0f;
    unk898 = false;
    m_isInRunInSequence = 0;
    ClearVelocity();
    m_pumpWait = 0.0f;
    m_explodeStage = 0;
    m_explodeTime = 0.0f;
    m_debrisTime = 0.0f;
    m_isTouchingObstacle = false;
    memset(&m_params, 0, sizeof(m_params));
    m_hasHitGround = false;
    m_isPassingThrough = false;
    m_solidBlockMask = 0;
    m_overInflatedTime = 0.0f;
    m_sincePump = 0.0f;
    m_isAutoReleasing = false;
    m_morphAnim = 0;
    m_isGravityReturning = false;
    m_isGravityOn = true;
    m_gravityReturnTime = 0.0f;
    m_isPlayerOnGround = true;
    m_bumpStrength = 0.0f;
    m_bumpTime = 0.0f;
    m_isValveOpen = false;
    m_scriptedState = false;
    m_isJumping = false;
    m_isAnimStarted = false;
    m_isPumpAnimWanted = false;
    m_isPumpAnimStarted = false;
    SetZeroVector(m_landVelocity);
    m_faceTurnSpeed = m_standUpSpeed = 0.0f;
    m_faceTurnStage = m_standUpStage = 0;
    m_isMoverGravityOn = true;
    SetZeroVector(m_movement);
    m_stickX = 0.0f;
    m_stick.x = m_stick.y = m_stick.z = 0.0f;
    m_bot = 0;
    SetZeroVector(m_turnDirection);
    SetZeroVector(m_scriptedVelocity);
    m_hasFinished = false;
    m_isHitByDebris = false;
    m_standPull = 1.0f;
    m_isPushingApart = false;
    m_isPlankton = false;
    m_deflateSound = 0;
    m_deflateSoundFade = 0.0f;
    m_releaseTime = 0.0f;
    m_deflateSoundTailTime = 0.0f;
    m_movedRightFrames = 0;
    m_liftAccel = 0.0f;
}

// 0x801C0CC4
IThink_IP_Player::~IThink_IP_Player() {
    if (m_bot != 0) {
        m_bot->~IP_Bot();
        MemFree(m_bot);
    }
}

// 0x801C0D94
IThink_IP_Player* CreateIThink_IP_Player(GameObject* a_object, IP_PlayerThinkData* a_data) {
    IThink_IP_Player* part = (IThink_IP_Player*)MemAlloc(sizeof(IThink_IP_Player), 0);
    new (part) IThink_IP_Player;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    part->m_params = a_data->m_params;
    part->m_scriptedState = a_data->m_startsScripted != 0;
    part->m_air.m_params = a_data->m_airParams;
    part->m_botRunSpeedScale = a_data->m_botRunSpeedScale;
    part->m_isBotSteeringRound = true;
    part->m_botWaitTime = 0.0f;
    IMove* mover = a_object->m_move;
    if (mover != 0 && mover->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    BindIPPlayerLib(g_scriptMachine);
    return part;
}

// 0x801C0FC8
void IThink_IP_Player::Release() {
    this->~IThink_IP_Player();
    MemFree(this);
}

// 0x801C100C
bool IThink_IP_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    SetRunInSequence(m_isInRunInSequence, true);
    GameObjectHandle handle = GetPlayerObject()->m_handle;
    m_air.m_player = handle;
    if (!IsPadControlled()) {
        m_bot = static_cast<IP_Bot*>(MemAlloc(sizeof(IP_Bot), 0));
        new (m_bot) IP_Bot;
        GameObjectHandle self = GetPlayerObject()->m_handle;
        m_bot->SetPlayer(&self);
        m_bot->Start();
    }
    if (GetPlayerObject()->m_collide != 0 && GetPlayerObject()->m_collide->m_object != 0) {
        m_solidBlockMask = GetPlayerObject()->m_collide->m_object->m_blockMask;
    }
    m_isPassingThrough = false;
    SetSolid(GetPlayerObject(), false, 0, 0);
    if (m_scriptedState) {
        SetAirborne(true);
        SetGravityOff(true);
    }
    if (stricmp(GetPlayerObject()->m_name.CStr(), "Plankton") == 0) {
        m_isPlankton = true;
    }
    return result;
}

// 0x801C1150
void IThink_IP_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x801C1170
void IThink_IP_Player::NameAnimations() {
    m_anims[IP_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[IP_ANIM_IDLE].m_name = "Idle";
    m_anims[IP_ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[IP_ANIM_WALK].m_name = "Walk";
    m_anims[IP_ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[IP_ANIM_RUN].m_name = "Run";
    m_anims[IP_ANIM_FLOAT].m_flags = ANIM_CYCLE;
    m_anims[IP_ANIM_FLOAT].m_name = "Float";
    m_anims[IP_ANIM_FLOAT_FORWARD].m_flags = ANIM_CYCLE;
    m_anims[IP_ANIM_FLOAT_FORWARD].m_name = "FloatForward";
    m_anims[IP_ANIM_FLOAT_BACKWARD].m_flags = ANIM_CYCLE;
    m_anims[IP_ANIM_FLOAT_BACKWARD].m_name = "FloatBackward";
    m_anims[IP_ANIM_FLOAT_EXPLODED].m_flags = ANIM_CYCLE;
    m_anims[IP_ANIM_FLOAT_EXPLODED].m_name = "FloatExploded";
    m_anims[IP_ANIM_FLOAT_INFLATE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[IP_ANIM_FLOAT_INFLATE].m_blendInTime = 0.03f;
    m_anims[IP_ANIM_FLOAT_INFLATE].m_blendOutTime = 0.1f;
    m_anims[IP_ANIM_FLOAT_INFLATE].m_name = "FloatInflate";
    m_anims[IP_ANIM_FLOAT_BUMP_UP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[IP_ANIM_FLOAT_BUMP_UP].m_name = "FloatBumpUp";
    m_anims[IP_ANIM_FLOAT_BUMP_UP].m_blendOutTime = 0.1f;
    m_anims[IP_ANIM_FLOAT_BUMP_DOWN].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[IP_ANIM_FLOAT_BUMP_DOWN].m_name = "FloatBumpDown";
    m_anims[IP_ANIM_FLOAT_BUMP_DOWN].m_blendOutTime = 0.1f;
    m_anims[IP_ANIM_JUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[IP_ANIM_JUMP].m_blendInTime = 0.0f;
    m_anims[IP_ANIM_JUMP].m_blendOutTime = 20.0f;
    m_anims[IP_ANIM_JUMP].m_name = "Jump";
}

// 0x801C12FC
void IThink_IP_Player::SetRunInSequence(int a_state, bool a_force) {
    if (a_force || a_state != m_isInRunInSequence) {
        switch (m_isInRunInSequence) {
            case 1:
                m_isPassingThrough = true;
                m_invincibleElapsed = 0.0f;
                m_invincibleTime = 0.0f;
                CallScriptFunction(GetPlayerObject(), "OnControlRestored");
                break;
        }
        switch (a_state) {
            case 1:
                m_isPassingThrough = false;
                SetSolid(GetPlayerObject(), false, 0, 0);
                break;
        }
        m_isInRunInSequence = a_state;
        m_sequenceTime = 0.0f;
    }
}

// 0x801C13B0
void IThink_IP_Player::ClearVelocity() {
    SetZeroVector(m_velocity);
    SetZeroVector(m_lastVelocity);
    SetZeroVector(m_gravityVelocity);
    SetZeroVector(m_frameGravityVelocity);
}

// The manager object's think part
static inline IThink_IP_Manager* ManagerIn(GameObject* a_manager) {
    return static_cast<IPManager*>(a_manager)->GetThink();
}

// 0x801C13E8
void IThink_IP_Player::CheckFinishLine() {
    GameObject* manager = GetManagerObject();
    if (m_hasFinished || manager == 0 || ManagerIn(manager) == 0) {
        return;
    }
    GameObjectHandle line = ManagerIn(manager)->m_finish;
    GameObject* finish = GetObject(line);
    if (finish != 0 && GetPlayerObject()->m_frame->modelling.pos.x > finish->m_frame->modelling.pos.x) {
        m_hasFinished = true;
        CallScriptFunction(GetPlayerObject(), "OnFinishLineCrossed");
    }
}

static inline IPPlayer* PlayerOf(const GameObjectHandle& a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        return static_cast<IPPlayer*>(object);
    }
    return 0;
}

static inline float Blend(float a_from, float a_to, float a_fraction) {
    return a_from + a_fraction * (a_to - a_from);
}

// The distance ignoring height
static inline float DistanceAcross(const Vector3& a_first, const Vector3& a_second) {
    float offsetX = a_first.x - a_second.x;
    float offsetZ = a_first.z - a_second.z;
    return FlatLength(offsetX, offsetZ);
}

static inline void LimitLength(Vector3& a_vector, float a_max) {
    if (sqrtf(a_vector.LengthSquared()) > a_max) {
        NormalizeVector(a_vector);
        a_vector *= a_max;
    }
}

static inline void SetMoverGravity(IMoveBiPed* a_mover, const Vector3& a_gravity) {
    a_mover->SetGravityVector(reinterpret_cast<const RwV3d*>(&a_gravity));
}
static inline void SetMoverVelocity(IMoveBiPed* a_mover, const Vector3& a_velocity) {
    a_mover->SetVelocity(reinterpret_cast<const RwV3d*>(&a_velocity));
}

// Gives the mover its gravity and stops it
static inline void ResetMover(IMoveBiPed* a_mover, const Vector3& a_gravity) {
    SetMoverGravity(a_mover, Vector3(a_gravity));
    SetMoverVelocity(a_mover, Vector3(0.0f, 0.0f, 0.0f));
}
static inline IAnimate* AnimOf(GameObject* a_object) {
    return a_object->m_animate;
}
// Switches gravity's pull on the player on or off
static inline void SetGravityPull(IThink_IP_Player* a_player, bool a_isOn) {
    if (a_player->m_isGravityOn != a_isOn) {
        a_player->m_isGravityOn = a_isOn;
        a_player->m_gravityReturnTime = 0.0f;
        a_player->m_isGravityReturning = a_isOn;
        SetZeroVector(a_player->m_gravityVelocity);
        SetZeroVector(a_player->m_frameGravityVelocity);
        if (!a_isOn) {
            IMoveBiPed* mover = GetBiPed(a_player->GetPlayerObject());
            SetMoverGravity(mover, Vector3(0.0f, 0.0f, 0.0f));
            SetMoverVelocity(mover, Vector3(0.0f, 0.0f, 0.0f));
            mover->SetGravityEnabled(false);
            a_player->m_isMoverGravityOn = false;
        }
    }
}

// 0x801C14C4
void IThink_IP_Player::Update(float a_dt) {
    IPPlayer* player = GetIPPlayer();
    player->m_areBonesSlid = false;
    if (ManagerIn(GetManagerObject())->m_isPaused) {
        return;
    }
    if (m_movedRightFrames != 0) {
        m_movedRightFrames--;
    }
    MoveTowards(&m_bumpSpeedLeft, 15.0f, 15.0f * a_dt);
    CheckFinishLine();
    m_sequenceTime += a_dt;
    if (!m_scriptedState) {
        m_sincePump += a_dt;
    }
    m_collideSoundCooldown.Step(a_dt);
    CheckObstacles();
    if (m_isGravityOn) {
        if (m_isPlayerOnGround) {
            if (!m_isMoverGravityOn) {
                IMoveBiPed* mover = GetBiPed(GetPlayerObject());
                if (mover != 0) {
                    ResetMover(mover, GetIPPlayer()->m_gravity);
                    mover->SetGravityEnabled(true);
                    m_isMoverGravityOn = true;
                }
            }
        } else {
            Vector3 gravity = GetIPPlayer()->m_gravity;
            if (m_isGravityReturning) {
                m_gravityReturnTime += a_dt;
                float fraction = m_gravityReturnTime / 0.2f;
                if (fraction >= 1.0f) {
                    m_isGravityReturning = false;
                    fraction = 1.0f;
                }
                gravity *= fraction;
            }
            m_frameGravityVelocity = gravity * a_dt;
            m_velocity += m_frameGravityVelocity;
            m_gravityVelocity += m_frameGravityVelocity;
        }
    }
    m_air.SetReleaseValve(0.0f);
    GetIPPlayer()->StepReleaseEffect(a_dt);
    if (m_pumpWait > 0.0f) {
        m_pumpWait -= a_dt;
    }
    if (m_isInRunInSequence != 1) {
        UpdateSteering(a_dt);
        UpdateMovement(a_dt);
    } else {
        UpdateRunIn(a_dt);
    }
    GameObject* object = GetPlayerObject();
    if (object != 0) {
        IAnimate* animate = AnimOf(object);
        IMoveBiPed* mover = GetBiPed(object);
        m_animController.BeginUpdate(animate);
        UpdateAnims(a_dt, mover, animate);
        m_animController.EndUpdate();
    }
    if (m_isHitByDebris) {
        m_debrisTime += a_dt;
        if (m_debrisTime > 1.5f || m_isPlayerOnGround) {
            m_turnDirection = Vector3(1.0f, 0.0f, 0.0f);
            OnDebrisCollision(false);
        }
    }
    bool hissing = false;
    if (!m_scriptedState && m_sincePump > 0.3f && !m_isPlayerOnGround && m_air.m_releaseValve < 0.8f) {
        hissing = true;
        if (m_isAutoReleasing) {
            m_air.SetReleaseValve(0.8f);
        }
    }
    m_isAutoReleasing = hissing;
    if (!m_scriptedState) {
        m_air.Update(a_dt);
    }
    float fill = m_air.GetShownFill();
    if (HasOverAnim()) {
        AnimControllerEntry* overAnim = GetOverAnim();
        if (overAnim != 0 && m_isAnimStarted) {
            float fraction = overAnim->m_blend != 0 ? overAnim->m_blend->GetPhase() : 0.0f;
            float length = overAnim->m_anim != 0 ? overAnim->m_anim->m_duration : 0.0f;
            float share = Lesser(1.0f, fraction / length / m_params.m_otherTuning[IP_TUNE_ANIM_SHARE]);
            fill = Blend(fill, 0.0f, share);
        }
    } else if (!IsFlying()) {
        fill = 0.0f;
    }
    GetIPPlayer()->SetFill(fill);
    UpdateSolidity(a_dt);
    CallOnReleaseValveStateChange(m_air.m_releaseValve > 0.0f);
    UpdateDeflateSound(a_dt);
    UpdateEffects(a_dt);
    UpdateBlink(false, a_dt);
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    if (!IsInvincible()) {
        mover->SetTopSpeed(m_params.m_otherTuning[IP_TUNE_RUN_SPEED_SCALE] * GetRunSpeed());
    }
}

// 0x801C1A2C
// Fades the sound in and out, and keeps it on a little after a long release
void IThink_IP_Player::UpdateDeflateSound(float a_dt) {
    bool isPlaying = m_air.GetOutflow() > 0.0f;
    if (m_isPlayerOnGround || m_scriptedState) {
        isPlaying = false;
    }
    if (m_releaseTime > 0.0f && !isPlaying) {
        float limit = m_releaseTime * m_params.m_otherTuning[IP_TUNE_DEFLATE_SOUND_TIME_SCALE];
        limit = m_params.m_otherTuning[IP_TUNE_DEFLATE_SOUND_MIN_TIME] > limit
                    ? m_params.m_otherTuning[IP_TUNE_DEFLATE_SOUND_MIN_TIME]
                    : limit;
        m_deflateSoundTailTime += a_dt;
        if (m_releaseTime + m_deflateSoundTailTime < limit) {
            isPlaying = true;
        } else {
            m_deflateSoundTailTime = 0.0f;
            m_releaseTime = 0.0f;
        }
    } else {
        m_deflateSoundTailTime = 0.0f;
        if (isPlaying) {
            m_releaseTime += a_dt;
        } else {
            m_releaseTime = 0.0f;
        }
    }
    if (isPlaying) {
        if (m_deflateSound == 0 && m_params.m_deflateSoundName != 0 && m_params.m_deflateSoundName[0] != 0) {
            m_deflateSound = GetPlayerObject()->GetOrCreateSound()->Play(m_params.m_deflateSoundName, false, 0.0f);
            if (m_deflateSound != 0) {
                m_deflateSound->SetCallback(ClearSoundCallback, &m_deflateSound);
            }
        }
        m_deflateSoundFade += a_dt;
        if (m_deflateSoundFade > 0.25f) {
            m_deflateSoundFade = 0.25f;
        }
        if (m_deflateSound != 0) {
            m_deflateSound->SetVolume(Lesser(m_deflateSoundFade / 0.05f, 1.0f));
        }
    } else {
        m_deflateSoundFade -= a_dt;
        if (m_deflateSoundFade <= 0.0f) {
            m_deflateSoundFade = 0.0f;
            if (m_deflateSound != 0) {
                m_deflateSound->SetCallback(0, 0);
                m_deflateSound->Stop(0.0f, false);
                m_deflateSound = 0;
            }
        } else {
            if (m_deflateSound != 0) {
                m_deflateSound->SetVolume(Lesser(m_deflateSoundFade / 0.25f, 1.0f));
            }
        }
    }
}

static inline IPPlayer* PlayerOfBits(unsigned int a_bits) {
    GameObjectHandle handle;
    handle.m_value = a_bits;
    return PlayerOf(handle);
}

static inline IPPlayer* PlayerAt(const SBLevel* a_world, int a_index) {
    GameObjectHandle handle = a_world->GetPlayerObjects()[a_index];
    return PlayerOf(handle);
}

static inline Vector3 GravityOf(const IPPlayer* a_player) {
    return a_player->m_gravity;
}

// 0x801C1C7C
void IThink_IP_Player::UpdateSolidity(float a_dt) {
    GetIPPlayer()->TakeBounds();
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    if (m_isPassingThrough && !IsExploding()) {
        if (SetSolid(GetPlayerObject(), true, GROUP_PLAYER, m_solidBlockMask)) {
            m_isPassingThrough = false;
        } else {
            if (m_isPlayerOnGround) {
                Vector3 away;
                unsigned int other = 0;
                if (FindOverlappingObject(GetPlayerObject()->m_handle, &away, &other)) {
                    m_isPushingApart = true;
                    IPPlayer* below = PlayerOfBits(other);
                    if (below != 0) {
                        reinterpret_cast<IThink_IP_Player*>(below->GetThink())->m_isPushingApart = true;
                    }
                    away.y = 0.0f;
                    if (IsZero(away)) {
                        away.x = 1.0f;
                    }
                    NormalizeVector(away);
                    if (mover != 0) {
                        mover->MoveBy(LimitPush(-away * 0.6f * a_dt));
                    }
                }
            }
        }
    }
    bool solid = m_isPassingThrough;
    CollisionObject* collision = CollisionOf(GetPlayerObject());
    if (collision != 0 && collision->m_blockMask > 0) {
        solid = true;
    }
    if (solid && !m_isPushingApart && m_isPlayerOnGround && mover != 0 && GetPlayerObject()->m_collide != 0 &&
        GetPlayerObject()->m_collide->m_object != 0) {
        CollisionObject* mine = GetPlayerObject()->m_collide->m_object;
        SBLevel* world = static_cast<SBLevel*>(g_world);
        float pull = 1.0f;
        Vector3 center = *mine->GetCenter();
        Vector3 extent = *mine->GetExtent();
        if (world != 0) {
            IPPlayer* me = GetIPPlayer();
            for (int i = 0; i < world->m_playerObjects.m_size; i++) {
                if (world->GetPlayerObjects()[i].m_value == 0) {
                    continue;
                }
                IPPlayer* below = PlayerAt(world, i);
                if (below == 0 || static_cast<GameObject*>(below) == GetPlayerObject()) {
                    continue;
                }
                if (below->m_collide == 0) {
                    continue;
                }
                CollisionObject* theirs = below->m_collide->m_object;
                if (theirs == 0 || theirs->m_blockMask == 0) {
                    continue;
                }
                Vector3 at = *theirs->GetCenter();
                Vector3 size = *theirs->GetExtent();
                if (BoxesOverlap(center, extent, Vector3(at.x, center.y, at.z), size)) {
                    float dy = center.y - at.y;
                    float height = 0.5f * (me->m_bounds.m_radius + below->m_bounds.m_radius);
                    if (dy > 0.0f && dy < 0.1f + height) {
                        pull = 0.0f;
                        if (dy < height) {
                            mover->MoveBy(Vector3(0.0f, 1.0f, 0.0f) * 0.6f * a_dt);
                        }
                    }
                }
            }
        }
        if (pull < 1.0f) {
            SetMoverVelocity(mover, Vector3(0.0f, 0.0f, 0.0f));
        }
        SetMoverGravity(mover, GravityOf(GetIPPlayer()) * pull);
        if (pull >= 1.0f && m_standPull < 1.0f) {
            GetPlayerObject()->m_collide->m_object->SetGround(0, -1, 0);
        }
        m_standPull = pull;
    }
    m_isPushingApart = false;
}

// 0x801C236C
Vector3 IThink_IP_Player::LimitPush(Vector3 a_push) {
    Vector3 push = a_push;
    Vector3 position = GetPlayerObject()->m_frame->modelling.pos;
    if (position.z + a_push.z >= 0.05f) {
        push.z = 0.0f;
    } else if (position.z - a_push.z < -0.05f) {
        push.z = 0.0f;
    }
    if (GetRoomRightOf(position) - a_push.x < 0.0f) {
        push.x = 0.0f;
    }
    return push;
}

// 0x801C2460
bool IThink_IP_Player::IsExploding() {
    return m_explodeStage != 0;
}

// 0x801C2474
void IThink_IP_Player::CallOnReleaseValveStateChange(bool a_isOpen) {
    if (m_isValveOpen != a_isOpen) {
        m_isValveOpen = a_isOpen;
        IP_CallScriptWithFlag(GetPlayerObject(), "OnReleaseValveStateChange", m_isValveOpen);
    }
}

// Not in the game: nothing calls it, so the linker left it out (its string is still there). So the
// pants never explode: the player script's OnOverInflated is never called.
void IThink_IP_Player::CallOnOverInflated() {
    CallScriptFunction(GetPlayerObject(), "OnOverInflated");
}

// 0x801C24BC
bool IThink_IP_Player::SetSolid(GameObject* a_object, bool a_isSolid, int a_group, unsigned int a_blockMask) {
    CollisionObject* collision;
    if (a_object->m_collide != 0) {
        collision = a_object->m_collide->m_object;
    } else {
        collision = 0;
    }
    if (collision == 0) {
        return false;
    }
    if (a_isSolid) {
        if (a_group == collision->m_group && a_blockMask == collision->m_blockMask) {
            return true;
        }
        if (collision->m_kind != 1) {
            return false;
        }
        CollisionWorld* world;
        if (a_object->m_world != 0) {
            world = a_object->m_world->m_collisionWorld;
        } else {
            world = 0;
        }
        if (world == 0) {
            return false;
        }
        if (!world->TouchesBox(&collision->m_center, &collision->m_extent, GROUP_ALL, 0)) {
            collision->m_group = a_group;
            collision->m_blockMask = a_blockMask;
            return true;
        }
        return false;
    } else {
        CollisionObjectGroup passing = GROUP_LEVEL_ONLY;
        if (passing == collision->m_group && collision->m_blockMask == 0) {
            return true;
        }
        collision->m_group = passing;
        collision->m_blockMask = 0;
        return true;
    }
}

// 0x801C25EC
void IThink_IP_Player::SteerInAir(float a_dt, float a_stickX, float a_stickY) {
    float speed = sqrtf(m_velocity.LengthSquared());
    speed = m_params.m_moveTuning[IP_TUNE_STEER_SPEED_LIMIT] > speed
                ? m_params.m_moveTuning[IP_TUNE_STEER_SPEED_LIMIT]
                : speed;
    float skill = GetSkill();
    float scale = Blend(1.2f, 0.8f, skill);
    m_stick = Vector3(a_stickX, a_stickY, 0.0f);
    m_velocity.y += m_params.m_moveTuning[IP_TUNE_STICK_ACCEL_Y] * (a_dt * m_stick.y) * scale;
    m_stickX = a_stickX;
    if (m_stick.x < 0.0f && m_velocity.x > 0.0f) {
        m_velocity.x *= Blend(1.0f, 0.5f, -m_stick.x);
    }
    m_velocity.x += m_params.m_moveTuning[IP_TUNE_STICK_ACCEL_X] * (a_dt * m_stick.x) * scale;
    LimitLength(m_velocity, speed);
    if (IsZero(m_turnDirection)) {
        float angle = 0.017453292f * Blend(0.0f, m_params.m_moveTuning[IP_TUNE_MAX_TILT], a_stickX);
        m_turnDirection.x = cos(angle);
        m_turnDirection.y = sin(angle);
        m_turnDirection.z = 0.0f;
    }
}

// 0x801C2AD8
// On the ground it runs where the stick points as the camera sees it
void IThink_IP_Player::SteerByPad(float a_dt, GameObject* a_camera, Gamepad* a_pad,
                                  IMoveBiPed* a_mover) {
    float playSpeed;
    float stickX = a_pad->GetAxis(0) / 127.0f;
    float stickY = a_pad->GetAxis(1) / 127.0f;
    if (IsFlying() && !IsJumping()) {
        SteerInAir(a_dt, stickX, stickY);
    } else {
        a_mover->AddScriptFlags(MOVE_OPT_UNSCALED);
        RwMatrixTag* cameraMatrix = RwFrameGetLTM(a_camera->m_frame);
        Vector3 forward(cameraMatrix->at);
        Vector3 right(cameraMatrix->right);
        Vector3 direction(0.0f, 0.0f, 0.0f);
        Vector3 flat;
        flat = forward;
        flat.y = 0.0f;
        NormalizeVector(flat);
        flat *= -stickY;
        direction += flat;
        flat = right;
        flat.y = 0.0f;
        NormalizeVector(flat);
        flat *= -stickX;
        direction += flat;
        direction *= GetRunSpeed();
        playSpeed = m_animController.m_playSpeed;
        float speed = playSpeed * sqrtf(direction.LengthSquared());
        if (speed > playSpeed * GetRunSpeed()) {
            speed = playSpeed * GetRunSpeed();
        }
        if (speed < GetRunSpeed() / 10.0f) {
            speed = 0.0f;
        }
        NormalizeVector(direction);
        a_mover->SetTopSpeed(speed);
        if (speed > 1.0e-6f) {
            a_mover->SetTarget(&direction);
            a_mover->AddScriptFlags(MOVE_OPT_DIRECTION);
            a_mover->SetFlags(MOVE_STATE_TO_TARGET);
        } else {
            a_mover->SetFlags(0);
        }
    }
}

// 0x801C31D8
bool IThink_IP_Player::IsFlying() {
    if (IsJumping()) {
        return true;
    }
    if (m_explodeStage != 0) {
        if (m_explodeStage == 5) {
            return false;
        }
        return true;
    }
    if (!m_isPlayerOnGround) {
        return true;
    }
    if (m_hasHitGround) {
        return false;
    }
    return GetFloatHeight() > 0.0f;
}

// 0x801C3274
void IThink_IP_Player::ReleaseAir(float a_dt) {
    if (m_explodeStage != 0) {
        float targetSpeed = m_params.m_moveTuning[IP_TUNE_EXPLODE_SPEED];
        float speedStep = m_params.m_moveTuning[IP_TUNE_EXPLODE_ACCEL] * a_dt;
        switch (m_explodeStage) {
        case 1:
            if (m_velocity.y < targetSpeed) {
                m_velocity.y += speedStep;
            }
            break;
        case 2:
            m_velocity = Vector3(0.0f, 0.0f, 0.5f * -targetSpeed);
            break;
        case 3: {
            Vector3 forward = GetPlayerObject()->m_frame->modelling.at;
            NormalizeVector(forward);
            forward.z = 0.0f;
            m_velocity = forward * targetSpeed;
            break;
        }
        case 4:
            if (m_velocity.y < targetSpeed) {
                m_velocity.y -= speedStep;
            }
            break;
        default:
            SetZeroVector(m_velocity);
            break;
        }
        GetIPPlayer()->PointReleaseEffect(&Vector3(0.0f, -m_params.m_moveTuning[IP_TUNE_EXPLODE_SPEED], 0.0f),
                                          Vector3(0.0f, 0.0f, 1.0f));
    } else {
        Vector3 direction = -Vector3(1.0f, 0.0f, 0.0f);
        float skill = GetSkill();
        float strength = Blend(1.2f, 0.8f, skill) * m_air.GetOutflow();
        if (strength * Length(direction) <= 0.05f) {
            return;
        }
        Vector3 force = direction * strength;
        GetIPPlayer()->PointReleaseEffect(&force, Vector3(0.0f, 0.0f, 1.0f));
        float speed = sqrtf(m_velocity.LengthSquared());
        speed = m_params.m_moveTuning[IP_TUNE_RELEASE_SPEED_LIMIT] > speed
                    ? m_params.m_moveTuning[IP_TUNE_RELEASE_SPEED_LIMIT]
                    : speed;
        m_velocity -= force * a_dt;
        if (Length(m_velocity) > speed) {
            NormalizeVector(m_velocity);
            m_velocity *= speed;
        }
    }
}

// 0x801C3A20
void IThink_IP_Player::SetGravityOff(bool a_isOff) {
    if (!(m_isGravityOff == a_isOff)) {
        if (a_isOff) {
            SetGravityPull(this, false);
            m_isPassingThrough = true;
        } else {
            SetGravityPull(this, true);
        }
        m_isGravityOff.m_value = a_isOff;
        m_isGravityOff.m_isSet = true;
    }
}

// Whether the player is down: its mover is on the floor, or it has hit the ground
static inline bool IsStopped(const IThink_IP_Player* a_player) {
    IMoveBiPed* mover = GetBiPed(a_player->GetPlayerObject());
    if (mover != 0 && mover->IsOnFloor()) {
        return true;
    }
    return a_player->m_hasHitGround;
}

// 0x801C3B8C
void IThink_IP_Player::UpdateMovement(float a_dt) {
    GameObject* manager = GetManagerObject();
    if (m_scriptedState || manager == 0) {
        return;
    }
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    if (GetFloatHeight() <= 0.0f) {
        SetGravityOff(false);
    } else {
        SetGravityOff(true);
    }
    bool touched = false;
    Vector3 position = GetPlayerObject()->m_frame->modelling.pos;
    if (!m_groundBelow.m_isSet || DistanceAcross(m_groundBelow.m_value, position) > 0.2f) {
        float height = ManagerIn(GetManagerObject())->GetGroundHeight(position.x, position.z);
        m_groundBelow.m_value = Vector3(position.x, height, position.z);
        m_groundBelow.m_isSet = true;
    }
    float ground = m_groundBelow.m_value.y;
    if ((IsFlying() || GetFloatHeight() > 0.0f) && !HasOverAnim()) {
        mover->SetFlags(0);
        ReleaseAir(a_dt);
        if (m_explodeStage == 0) {
            float error = GetFloatHeight() - (position.y - ground);
            if (fabsf(error) > 0.02f) {
                float accel = m_params.m_moveTuning[IP_TUNE_LIFT_PER_HEIGHT] * fabsf(error);
                if (error > 0.0f) {
                    accel = a_dt * (accel + m_params.m_moveTuning[IP_TUNE_LIFT_UP]);
                } else {
                    accel = a_dt * -(accel + m_params.m_moveTuning[IP_TUNE_LIFT_DOWN]);
                    accel *= ManagerIn(manager)->m_scrollSpeedMultiplier;
                }
                accel *= Blend(1.2f, 0.8f, GetSkill());
                // Not used further: only the compare with 0.5 is left of it
                float capped = fabsf(error) > 0.5f ? 0.5f : fabsf(error);
                // don't push it past where it's going
                float ahead = 0.2f * m_velocity.y;
                if (error > 0.0f && ahead > error) {
                    accel = 0.0f;
                } else if (error < 0.0f && ahead < error) {
                    accel = 0.0f;
                }
                float speed =
                    Greater(m_params.m_moveTuning[IP_TUNE_STEER_SPEED_LIMIT], sqrtf(m_velocity.LengthSquared()));
                float bumped = 1.0f - m_bumpSpeedLeft / 15.0f;
                if (accel < 0.0f) {
                    float limit = GetMaxFallSpeed();
                    bool rising = bumped > 0.0f;
                    bool fast = m_air.m_amount > 0.0f;
                    if (!fast) {
                        fast = sqrtf(m_velocity.x * m_velocity.x + m_velocity.z * m_velocity.z) > limit;
                    }
                    if (fast && !rising && m_movedRightFrames == 0) {
                        accel = 0.0f;
                    }
                }
                if (bumped > 0.0f) {
                    accel *= 2.5f * (1.0f + bumped);
                }
                m_liftAccel = accel / a_dt;
                m_velocity.y += accel;
                LimitLength(m_velocity, speed);
            }
        }
        if (m_explodeStage != 0 && m_explodeStage != 5) {
            Vector3 forward = GetPlayerObject()->m_frame->modelling.at;
            if (m_explodeSpin.m_time > 0.0f || Dot(forward, Vector3(0.0f, 1.0f, 0.0f)) >= 0.98f) {
                float turnSpeed = 0.017453292f * m_params.m_moveTuning[IP_TUNE_EXPLODE_TURN_RATE];
                sin(0.017453292f * m_params.m_moveTuning[IP_TUNE_EXPLODE_TURN_RATE] * unk7E8.m_time);
                Matrix matrix = GetPlayerObject()->m_frame->modelling;
                m_explodeSpin.Update(a_dt, &matrix, &turnSpeed);
                RwMatrixOptimize(&matrix, 0);
                PlaceObject(GetPlayerObject(), &matrix);
            }
        }
        if (m_isHitByDebris) {
            Matrix matrix = GetPlayerObject()->m_frame->modelling;
            float turnSpeed = 18.849556f;
            m_debrisSpin.Update(a_dt, &matrix, &turnSpeed);
            RwMatrixOptimize(&matrix, 0);
            PlaceObject(GetPlayerObject(), &matrix);
        }
        if (m_explodeStage == 0 && GetManagerObject() != 0) {
            IThink_IP_Manager* manager = ManagerIn(GetManagerObject());
            if (m_velocity.x <= manager->m_playerSpeed * manager->m_scrollSpeedMultiplier) {
                IThink_IP_Manager* scrollManager = ManagerIn(GetManagerObject());
                m_velocity.x += a_dt * (scrollManager->m_playerAcceleration * scrollManager->m_scrollSpeedMultiplier);
            }
        }
        unk898 = false;
        MoveByVelocity(a_dt);
        Vector3 zero(0.0f, 0.0f, 0.0f);
        MovePointTowards(&m_velocity, &zero, GetDrag(a_dt));
        bool landed = false;
        if (GetFloatHeight() <= 0.0f && unk898) {
            landed = true;
        }
        if (IsStopped(this) || landed) {
            if (!m_isPlayerOnGround) {
                touched = true;
            }
        } else {
            SetAirborne(true);
        }
    } else if (IsStopped(this) && !m_isPlayerOnGround) {
        touched = true;
    }
    if (touched) {
        Land();
    }
    KeepOnScreen(a_dt);
}

// 0x801C496C
AnimControllerEntry* IThink_IP_Player::GetOverAnim() {
    return m_overAnim.m_isSet ? &m_anims[m_overAnim.m_value] : 0;
}

// 0x801C4998
bool IThink_IP_Player::HasOverAnim() {
    return m_overAnim.m_isSet;
}

// Upright, facing along x (toward the finish)
static inline void StandUpright(IThink_IP_Player* a_player) {
    LookAlong(a_player->GetPlayerObject(), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f));
}

// 0x801C49A0
void IThink_IP_Player::Land() {
    m_animController.FadeOutAll(0.01f);
    m_overAnim.m_isSet = false;
    StandUpright(this);
    m_overAnim.m_isSet = false;
    m_air.Empty();
    m_hasHitGround = false;
    SetZeroVector(m_landVelocity);
    m_landVelocity = m_velocity;
    StopFlying();
    CallScriptFunction(GetPlayerObject(), "OnGroundCollide");
}

// 0x801C4A68
void IThink_IP_Player::StopFlying() {
    ClearVelocity();
    SetGravityPull(this, true);
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    if (mover != 0) {
        Vector3 zero(0.0f, 0.0f, 0.0f);
        SetMoverVelocity(mover, zero);
        Vector3 gravity(GetIPPlayer()->m_gravity);
        SetMoverGravity(mover, gravity);
        mover->SetGravityEnabled(true);
        m_isMoverGravityOn = true;
    }
    SetAirborne(false);
    m_isPumpAnimWanted = false;
    m_isPumpAnimStarted = false;
    SetZeroVector(m_turnDirection);
}

// 0x801C4BB8
float IThink_IP_Player::GetScreenPosX() {
    Plane left = GetScreenLeft();
    Plane right = GetScreenRight();
    Vector3 center = GetIPPlayer()->GetCenter();
    float toLeft;
    float toRight;
    if (IntersectPlane(left, center, Vector3(-1.0f, 0.0f, 0.0f), toLeft) &&
        IntersectPlane(right, center, Vector3(1.0f, 0.0f, 0.0f), toRight)) {
        return toLeft / (toLeft + toRight);
    }
    return 0.5f;
}

// 0x801C4D50
float IThink_IP_Player::GetRoomRight() {
    Vector3 center;
    center = GetIPPlayer()->GetCenter();
    return GetRoomRightOf(center);
}

// 0x801C4DAC
float IThink_IP_Player::GetRoomRightOf(const Vector3& a_position) {
    float margin = m_params.m_rightMargin + GetRadius();
    GameObject* camera = GetCamera();
    return camera->m_frame->modelling.pos.x + m_params.m_rightLimit - a_position.x - margin;
}

// 0x801C4E20
float IThink_IP_Player::GetRoomAbove(const Vector3& a_position) {
    Plane top = GetScreenTop();
    float margin = m_params.m_topMargin + GetRadius();
    float toTop;
    if (IntersectPlane(top, a_position, Vector3(0.0f, 1.0f, 0.0f), toTop)) {
        return toTop - margin;
    }
    return 0.0f;
}

// 0x801C4F1C
void IThink_IP_Player::SetAirborne(bool a_isAirborne) {
    bool grounded = !a_isAirborne;
    if (m_isPlayerOnGround != grounded) {
        m_bumpSpeedLeft = 15.0f;
        m_isPlayerOnGround = grounded;
    }
}

// 0x801C4F48
void IThink_IP_Player::CheckLeftScreen(bool a_isExploded) {
    Vector3 center = GetIPPlayer()->GetCenter();
    Plane left = GetScreenLeft();
    float toLeft;
    if (IntersectPlane(left, center, Vector3(-1.0f, 0.0f, 0.0f), toLeft) && toLeft < -m_params.m_leftScreenDistance) {
        if (a_isExploded) {
            IP_CallScriptWithFlag(GetPlayerObject(), "OnPlayerLeftScreen", true);
            PutBackOnScreen();
        } else {
            IP_CallScriptWithFlag(GetPlayerObject(), "OnPlayerLeftScreen", false);
        }
        StartRunIn();
    }
}

// 0x801C50B4
void IThink_IP_Player::KeepOnScreen(float a_dt) {
    GameObject* object = GetPlayerObject();
    if (object->m_zones[0] == 0 || (object->m_zones[0]->m_flags & ZONE_DRAWN) != ZONE_DRAWN) {
        return;
    }
    IMoveBiPed* mover = GetBiPed(object);
    if (mover == 0) {
        return;
    }
    Vector3 center = GetIPPlayer()->GetCenter();
    float offLine = GetPlayerObject()->m_frame->modelling.pos.z;
    offLine -= GetIPPlayer()->m_startPos.z;
    if (m_isPlayerOnGround) {
        if (offLine < -0.05f) {
            offLine += 0.05f;
        } else if (offLine > 0.05f) {
            offLine -= 0.05f;
        } else {
            offLine = 0.0f;
        }
    }
    if (fabsf(offLine) > 0.01f && m_explodeStage == 0) {
        if (IsJumping()) {
            AnimClip* overAnim = m_anims[IP_ANIM_JUMP].m_anim;
            if (LengthOf(overAnim) > 0.0f) {
                float matrix = 0.05f * a_dt / LengthOf(overAnim);
                offLine = ClampToRange(offLine, -matrix, matrix);
            }
        }
        mover->MoveBy(Vector3(0.0f, 0.0f, -offLine));
    }
    if (m_explodeStage == 0) {
        float roomRight = GetRoomRightOf(center);
        if (roomRight < 0.0f) {
            mover->MoveBy(Vector3(roomRight, 0.0f, 0.0f));
        }
        float roomAbove = GetRoomAbove(center);
        if (roomAbove < 0.0f) {
            mover->MoveBy(Vector3(0.0f, roomAbove, 0.0f));
        }
        CheckLeftScreen(false);
    }
    if (!m_overAnim.m_isSet) {
        return;
    }
    Vector3 direction = m_landVelocity;
    if (m_overAnim == IP_ANIM_UNUSED_12) {
        direction.x = -direction.x;
        direction.z = -direction.z;
    }
    direction.y = 0.0f;
    if (IsZero(direction)) {
        direction.x = 1.0f;
    }
    NormalizeVector(direction);
    RenderMatrix matrix;
    matrix = GetRenderMatrix(GetPlayerObject());
    Vector3 up(matrix.m_matrix.up);
    Vector3 forward(matrix.m_matrix.at);
    if (m_standUpStage == 0) {
        float angle = acosf(Clamp(Dot(up, Vector3(0.0f, 1.0f, 0.0f)), -1.0f, 1.0f));
        AnimControllerEntry* overAnim = GetOverAnim();
        float duration;
        if (overAnim != 0 && LengthOf(overAnim->m_anim) > 0.0f) {
            duration = m_params.m_otherTuning[IP_TUNE_ANIM_SHARE] * LengthOf(overAnim->m_anim);
        } else {
            duration = 0.01f;
        }
        m_standUpSpeed = fabsf(angle / (0.2f * duration));
        m_standUpStage = 1;
    } else if (m_standUpStage == 2 && m_faceTurnStage == 0) {
        float angle = acosf(Clamp(Dot(forward, direction), -1.0f, 1.0f));
        AnimControllerEntry* overAnim = GetOverAnim();
        float duration;
        if (overAnim != 0 && LengthOf(overAnim->m_anim) > 0.0f) {
            duration = m_params.m_otherTuning[IP_TUNE_ANIM_SHARE] * LengthOf(overAnim->m_anim);
        } else {
            duration = 0.01f;
        }
        m_faceTurnSpeed = fabsf(angle / (0.8f * duration));
        m_faceTurnStage = 1;
    }
    bool apply = true;
    if (m_faceTurnStage == 1) {
        if (TurnTowardsAboutY(&matrix.m_matrix, &Vector3(direction), a_dt * m_faceTurnSpeed)) {
            m_faceTurnStage = 2;
            forward = matrix.m_matrix.at;
            if (!(IsNear(direction, forward, 0.05f) &&
                  IsNear(Vector3(0.0f, 1.0f, 0.0f), up, 0.05f))) {
                apply = false;
                LookAlong(GetPlayerObject(), direction, Vector3(0.0f, 1.0f, 0.0f));
            }
        }
    }
    Vector3 axis(0.0f, 0.0f, 1.0f);
    if (m_standUpStage == 1) {
        if (TurnTowards(&matrix.m_matrix, &Vector3(up), &Vector3(0.0f, 1.0f, 0.0f), &axis, a_dt * m_standUpSpeed)) {
            m_standUpStage = 2;
        }
    }
    if (apply) {
        RwMatrixOptimize(&matrix.m_matrix, 0);
        PlaceObject(GetPlayerObject(), &matrix.m_matrix);
    }
}

// 0x801C59FC
void IThink_IP_Player::PutBackOnScreen() {
    Plane left = GetScreenLeft();
    float newX = GetPlayerObject()->m_frame->modelling.pos.x;
    float toLeft;
    Vector3 position = GetPlayerObject()->m_frame->modelling.pos;
    position.x = newX;
    position.z = 0.0f;
    if (IntersectPlane(left, position, Vector3(-1.0f, 0.0f, 0.0f), toLeft)) {
        newX -= toLeft;
    }
    newX -= 4.0f * GetRadius();
    float newY = ManagerIn(GetManagerObject())->GetGroundHeight(newX, 0.0f);
    newY += 2.0f * GetRadius();
    GameObject* object = GetPlayerObject();
    World* world = object->m_world;
    if (world != 0) {
        RenderMatrix matrix = GetRenderMatrix(object);
        matrix.m_matrix.pos.x = newX;
        matrix.m_matrix.pos.y = newY;
        matrix.m_matrix.pos.z = 0.0f;
        world->MoveObject(object, object->m_zones[0], &matrix.m_matrix);
    }
}

// 0x801C5BD4
// Lets all the air out and hands it back to its mover
void IThink_IP_Player::StartRunIn() {
    m_air.Empty();
    SetGravityOff(false);
    SetExploding(false);
    GetIPPlayer()->StopReleaseEffect();
    m_overAnim.m_isSet = false;
    m_air.Empty();
    m_hasHitGround = false;
    SetZeroVector(m_landVelocity);
    SetJumping(false);
    StopFlying();
    m_bumpTime = 0.0f;
    m_bumpAnim.m_isSet = false;
    LookAlong(GetPlayerObject(), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f));
    ClearVelocity();
    m_animController.FadeOutAll(0.01f);
    SetRunInSequence(1, false);
}

// 0x801C5D54
// Takes off with a pump once far enough across the screen (by itself if further still)
void IThink_IP_Player::UpdateRunIn(float a_dt) {
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    GetIPPlayer()->GetCenter();
    if (!mover->IsOnFloor() && m_sequenceTime < 2.0f) {
        return;
    }
    if (IsFlying()) {
        SetAirborne(false);
    }
    bool jump = false;
    float across = GetScreenPosX();
    if (across >= m_params.m_autoTakeOffAt) {
        jump = true;
    } else if (across >= m_params.m_takeOffAt) {
        if (IsPadControlled()) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0 && pad->JustPressed(IP_ACTION_PUMP) && Pump()) {
                jump = true;
            }
        } else if (m_bot != 0 && m_bot->IsClearOfPosts(1.2f) && m_bot->GetsItRight() && Pump()) {
            jump = true;
        }
    } else if (across < -0.25f && m_sequenceTime > 2.5f) {
        PutBackOnScreen();
        return;
    }
    if (jump) {
        m_invincibleElapsed = 0.0f;
        m_invincibleTime = 0.0f;
        mover->SetFlags(0);
        mover->SetSpeed(0.0f);
        SetRunInSequence(0, false);
    } else {
        mover->SetTopSpeed(GetRunSpeed());
        mover->SetTarget(&Vector3(1.0f, 0.0f, 0.0f));
        mover->SetFlags(MOVE_STATE_TO_TARGET);
        mover->AddScriptFlags(MOVE_OPT_DIRECTION);
        if (!IsInvincible()) {
            SetInvincible(1.0f);
        }
    }
}

// 0x801C6260
// Scaled with the scroll speed
float IThink_IP_Player::GetRunSpeed() {
    GameObject* manager = GetManagerObject();
    return manager != 0 ? m_topSpeed * ManagerIn(manager)->m_scrollSpeedMultiplier : m_topSpeed;
}

// 0x801C62AC
Plane IThink_IP_Player::GetScreenTop() {
    return ManagerIn(GetManagerObject())->GetViewPlane(VIEW_PLANE_TOP);
}

// 0x801C62F0
Plane IThink_IP_Player::GetScreenRight() {
    return ManagerIn(GetManagerObject())->GetViewPlane(VIEW_PLANE_MINUS_X);
}

// 0x801C6334
Plane IThink_IP_Player::GetScreenLeft() {
    return ManagerIn(GetManagerObject())->GetViewPlane(VIEW_PLANE_PLUS_X);
}

// 0x801C6378
GameObject* IThink_IP_Player::GetCamera() {
    GameObject* manager = GetManagerObject();
    return manager != 0 ? ManagerIn(manager)->GetCamera() : 0;
}

// Turns one row of a matrix about the up axis (given the angle's cosine and sine)
static inline void TurnRow(RwV3d& a_row, float a_cos, float a_sin) {
    float oldX = a_row.x;
    a_row.x = a_row.x * a_cos + a_row.z * a_sin;
    a_row.z = oldX * -a_sin + a_row.z * a_cos;
}

// 0x801C63B0
void IThink_IP_Player::TurnAboutAxis(float a_angle, int a_axis) {
    RenderMatrix matrix;
    matrix = ToRenderMatrix(GetPlayerObject()->m_frame->modelling);
    switch (a_axis) {
    case 0:
        TurnAboutX(matrix.m_matrix, a_angle);
        break;
    case 1: {
        Vector3 position = matrix.m_matrix.pos;
        AsVector3(matrix.m_matrix.pos) = g_origin;
        float sine = sinf(a_angle);
        float cosine = cosf(a_angle);
        TurnRow(matrix.m_matrix.right, cosine, sine);
        TurnRow(matrix.m_matrix.up, cosine, sine);
        TurnRow(matrix.m_matrix.at, cosine, sine);
        TurnRow(matrix.m_matrix.pos, cosine, sine);
        AsVector3(matrix.m_matrix.pos) = position;
        break;
    }
    case 2:
        TurnAboutZ(matrix.m_matrix, a_angle);
        break;
    }
    RwMatrixOptimize(&matrix.m_matrix, 0);
    PlaceObject(GetPlayerObject(), &matrix.m_matrix);
}

// 0x801C66E0
// Only ever called with false: nothing starts the flight after exploding
void IThink_IP_Player::SetExploding(bool a_isExploding) {
    if (a_isExploding) {
        m_explodeSpin.Restart();
        unk7E8.Restart();
    }
    m_explodeStage = a_isExploding ? 1 : 0;
    m_overInflatedTime = 0.0f;
    m_isPassingThrough = false;
    SetSolid(GetPlayerObject(), false, 0, 0);
}

// 0x801C6764
float IThink_IP_Player::GetRadius() {
    return GetIPPlayer()->GetRadius();
}

static inline float RadiusOf(const IPPlayer* a_player) {
    return a_player->m_bounds.m_radius;
}

// 0x801C6788
void IThink_IP_Player::MoveByVelocity(float a_dt) {
    Array<GameObjectHandle> touched(m_touching);
    m_touching.Resize(0);
    GameObject* object = GetPlayerObject();
    if (object->m_world->m_collisionWorld == 0 || object->m_collide == 0 || object->m_collide->m_object == 0) {
        return;
    }
    // Tested after it has been used (the original's order)
    if (GetPlayerObject()->m_world == 0) {
        return;
    }
    Vector3 change(m_velocity.x - m_lastVelocity.x, m_velocity.y - m_lastVelocity.y, m_velocity.z - m_lastVelocity.z);
    if (!IsZero(m_frameGravityVelocity)) {
        m_gravityVelocity += change - m_frameGravityVelocity;
        SetZeroVector(m_frameGravityVelocity);
    }
    m_lastVelocity = m_velocity;
    Vector3 from = GetIPPlayer()->GetCenter();
    Vector3 to = from + m_velocity * a_dt;
    GetIPPlayer()->GetRadius();
    if (IsZero(m_velocity)) {
        return;
    }
    m_movement = to - from;
    IP_Hit hit;
    IP_Optional<IP_Hit> best;
    float fraction = 1.0f;
    if ((m_explodeStage == 0 || m_explodeStage == 4) && FindHit(&from, &to, &touched, &hit) &&
        (hit.m_isInside || hit.m_fraction < fraction)) {
        fraction = hit.m_fraction;
        best.m_value = hit;
        best.m_isSet = true;
    }
    Vector3 position = from + m_movement * fraction;
    if (best.m_isSet) {
        HandleHit(&best.m_value);
        Vector3 back(-m_movement.x, -m_movement.y, -m_movement.z);
        if (back.LengthSquared() >= 1.0e-4f) {
            NormalizeVector(&back);
            position += back * 0.01f;
        }
    }
    float moveY = position.y - from.y;
    float moveX = position.x - from.x;
    float moveZ = position.z - from.z;
    if (m_explodeStage == 0) {
        moveZ = 0.0f;
    }
    MoveOnScreen(&Vector3(moveX, moveY, moveZ));
    if (m_isPlankton) {
        float moveY = from.y - RadiusOf(GetIPPlayer());
        moveY += 0.25f;
        float ground = ManagerIn(GetManagerObject())->GetGroundHeight(from.x, from.z);
        if (moveY < ground && !IsJumping()) {
            m_hasHitGround = true;
        }
    }
}

// 0x801C6DC4
void IThink_IP_Player::MoveOnScreen(Vector3* a_delta) {
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    if (mover == 0) {
        return;
    }
    if (m_explodeStage == 0 && !m_scriptedState) {
        Vector3 center = GetIPPlayer()->GetCenter();
        Vector3 ahead = center + *a_delta + Vector3(0.1f, 0.2f, 0.0f);
        if (a_delta->x > 0.0f) {
            float room = GetRoomRightOf(ahead);
            if (room < 0.0f) {
                a_delta->x = Greater(0.0f, a_delta->x + room);
            }
            m_movedRightFrames = 2;
        }
        if (a_delta->y > 0.0f) {
            float room = GetRoomAbove(ahead);
            if (room < 0.0f) {
                a_delta->y = Greater(0.0f, a_delta->y + room);
            }
        }
    }
    mover->MoveBy(*a_delta);
}

// 0x801C7060
bool IThink_IP_Player::FindHit(const Vector3* a_from, const Vector3* a_to,
                               const Array<GameObjectHandle>* a_touched,
                               IP_Hit* a_result) {
    ZoneCollisionWorld* world = GetPlayerObject()->m_world->m_collisionWorld;
    if (world == 0) {
        return false;
    }
    float radius = GetIPPlayer()->GetRadius();
    CollisionObject* found = 0;
    if (world->FindTouchingSphere(radius, a_from, GROUP_LEVEL_ONLY | GROUP_UNK200,
                                  reinterpret_cast<unsigned int>(GetPlayerObject()->m_zones[0]),
                                  &found)) {
        return HitFromInside(radius, a_from, found, a_touched, a_result);
    }
    unsigned int skip = reinterpret_cast<unsigned int>(GetPlayerObject()->m_zones[0]);
    CollisionHit hit;
    if (world->CastSphere(radius, a_from, a_to, &hit, GROUP_LEVEL_ONLY | GROUP_UNK200, skip)) {
        hit.m_triangle = -1;
        hit.unk20 = 0;
        return FillHit(a_from, &hit, a_touched, a_result, 0);
    }
    return false;
}

// 0x801C7174
// The player's sphere is already inside something
bool IThink_IP_Player::HitFromInside(float a_radius, const Vector3* a_from, CollisionObject* a_found,
                                     const Array<GameObjectHandle>* a_touched,
                                     IP_Hit* a_result) {
    if (a_found == 0) {
        return false;
    }
    CollisionHit hit;
    if (OwnerOf(a_found) != 0) {
        Vector3 direction = Normalized(a_found->m_center - *a_from);
        hit.m_point = *a_from + direction * a_radius;
        hit.m_normal = -direction;
    } else {
        hit.m_point = *a_from;
        hit.m_point.y -= a_radius;
        hit.m_normal = Vector3(0.0f, 1.0f, 0.0f);
    }
    hit.m_fraction = 0.0f;
    hit.m_triangle = -1;
    hit.unk20 = 0;
    hit.m_object = a_found;
    bool wasTouched = false;
    bool filled = FillHit(a_from, &hit, a_touched, a_result, &wasTouched);
    if (wasTouched) {
        return filled;
    }
    return SlideAlong(&hit.m_normal, a_result);
}

// 0x801C73DC
// The speed is kept
bool IThink_IP_Player::SlideAlong(const Vector3* a_normal, IP_Hit* a_result) {
    float into = -Dot(m_velocity, *a_normal);
    if (into >= 0.0f) {
        float speed = sqrtf(m_velocity.LengthSquared());
        m_velocity += *a_normal * into;
        if (sqrtf(m_velocity.LengthSquared()) > 1.0e-6f) {
            NormalizeVector(m_velocity);
            m_velocity *= speed;
        }
    }
    float length = sqrtf(m_movement.LengthSquared());
    m_movement = *a_normal;
    NormalizeVector(m_movement);
    m_movement *= length;
    a_result->m_fraction = 1.0f;
    a_result->m_isInside = true;
    return true;
}

// 0x801C7A2C
bool IThink_IP_Player::FillHit(const Vector3* a_from, const CollisionHit* a_hit,
                               const Array<GameObjectHandle>* a_touched,
                               IP_Hit* a_result, bool* a_wasTouched) {
    GameObject* object = 0;
    if (a_hit->m_object != 0 && a_hit->m_object->m_collide != 0) {
        object = a_hit->m_object->m_collide->m_owner;
    }
    float fraction;
    if (object != 0) {
        bool wasTouched = false;
        if (a_touched->Find(object->m_handle) != -1) {
            wasTouched = true;
        }
        if (a_wasTouched != 0) {
            *a_wasTouched = wasTouched;
        }
        if (!wasTouched) {
            a_result->m_object = object;
            a_result->m_point = a_hit->m_point;
            a_result->m_normal = a_hit->m_normal;
            fraction = 0.95f * a_hit->m_fraction;
            a_result->m_from = *a_from;
        } else {
            return SlideAlong(&a_hit->m_normal, a_result);
        }
    } else {
        fraction = 0.95f * a_hit->m_fraction;
        if (!IsJumping()) {
            m_hasHitGround = true;
        }
    }
    a_result->m_fraction = fraction;
    a_result->m_isInside = false;
    return true;
}

// speed * scale + add, the gain limited by what's left in *a_left (and taken from it)
static inline float BounceSpeed(float a_speed, float a_scale, float a_add, float* a_left) {
    float result = a_speed * a_scale + a_add;
    float gain = result - a_speed;
    if (gain > 0.0f) {
        if (gain > *a_left) {
            gain = *a_left;
        }
        result = a_speed + gain;
        *a_left -= gain;
    }
    return result;
}

static inline bool BeginEvent(GameObject* a_object, const char* a_name) {
    IScript* script = a_object->m_script;
    if (script != 0 && gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject())) {
        gmCallScript::Thread()->m_user = reinterpret_cast<int>(a_object);
        return true;
    }
    return false;
}

// 0x801C7BB0
// The speed gain is the params' unless the script's OnObjectCollide returns 0
void IThink_IP_Player::BounceOffObject(GameObject* a_object, const Vector3* a_point,
                                       Vector3 a_normal) {
    a_normal.z = 0.0f;
    NormalizeVector(a_normal);
    Vector3 direction = a_normal;
    Vector3 before = m_velocity;
    // Not used (the original works out the two lengths and never uses them either; the rest of the
    // formula is a guess)
    float facing = fabsf(Dot(direction, before)) / (Length(direction) * Length(before));
    bool respond = true;
    if (BeginEvent(GetPlayerObject(), "OnObjectCollide")) {
        gmCallScript::AddParamUser(a_object->m_script->GetUserObject());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &a_point->x));
        const Vector3& change = before - m_velocity;
        gmCallScript::AddParamFloat(Length(change));
        // End leaves it unset if the script returns nothing
#if AVOID_UB
        int answer = 1;
#else
        int answer;
#endif
        gmCallScript::SetReturnInt(answer);
        gmCallScript::End();
        if (answer == 0) {
            respond = false;
        }
    }
    float newSpeed;
    if (respond) {
        newSpeed = BounceSpeed(Length(before), m_params.m_bounceScale, m_params.m_bounceAdd, &m_bumpSpeedLeft);
    } else {
        newSpeed = BounceSpeed(Length(before), 1.0f, 0.5f, &m_bumpSpeedLeft);
    }
    float length = direction.Magnitude();
    if (length == 0.0f) {
        direction.x = direction.y = direction.z = 0.0f;
    } else {
        direction *= 1.0f / length;
    }
    AddPush(&(direction * newSpeed), false);
    if (Dot(a_normal, Vector3(0.0f, 1.0f, 0.0f)) >= 0.97f && fabsf(m_velocity.x) < 0.25f) {
        Vector3 push(0.25f - fabsf(m_velocity.x), 0.0f, 0.0f);
        //! @bug: both branches push right: on top of an object, a drift of 0.1 left becomes 0.05 right,
        //! where the push left would have made it 0.25 left
        if (m_velocity.x < 0.0f) {
#if FIX_BUGS
            push.x = -push.x;
#endif
            AddPush(&push, false);
        } else {
            AddPush(&push, false);
        }
    }
    if (respond && a_object->GetType() == GOT_ANIM_CONTROL_OBJECT) {
        GameObject* level = GetManagerObject();
        if (level != 0 && ManagerIn(level) != 0) {
            float impact = Length(before);
            ManagerIn(level)->ShakeObject(impact, a_object);
        }
    }
}

static inline float SpeedOf(const IThink_IP_Player* a_player) {
    return Length(a_player->m_velocity);
}

static inline void AddTouched(Array<GameObjectHandle>& a_touched, GameObject* a_object) {
    if (a_touched.Find(a_object->m_handle) == -1) {
        a_touched.Add(a_object->m_handle);
    }
}

// 0x801C8740
void IThink_IP_Player::BumpPlayer(GameObject* a_other, const Vector3* a_point,
                                  const Vector3* a_from, const Vector3* a_otherCenter) {
    IThink_IP_Player* otherThink;
    if (a_other->m_collide == 0 || (otherThink = static_cast<IThink_IP_Player*>(a_other->m_think)) == 0) {
        return;
    }
    Vector3 oldVelocity = m_velocity;
    Vector3 otherOldVelocity = otherThink->m_velocity;
    Vector3 direction = m_velocity;
    Vector3 otherDirection = otherOldVelocity;
    NormalizeVector(direction);
    NormalizeVector(otherDirection);
    Vector3 normal = *a_otherCenter - *a_from;
    NormalizeVector(normal);
    float speed = SpeedOf(this);
    float otherSpeed = SpeedOf(otherThink);
    ShareBump(speed, &normal, &direction, otherThink);
    otherThink->ShareBump(otherSpeed, &-normal, &otherDirection, this);
    AddTouched(m_touching, otherThink->GetPlayerObject());
    AddTouched(otherThink->m_touching, GetPlayerObject());
    IP_CallScriptOnCollide(GetPlayerObject(), "OnPlayerCollide", otherThink->GetPlayerObject(), *a_point,
                           sqrtf((oldVelocity - m_velocity).LengthSquared()));
    IP_CallScriptOnCollide(otherThink->GetPlayerObject(), "OnPlayerCollide", GetPlayerObject(), *a_point,
                           sqrtf((otherOldVelocity - otherThink->m_velocity).LengthSquared()));
    if (m_bot != 0) {
        m_bot->OnPlayerBumped(otherThink);
    }
    if (otherThink->m_bot != 0) {
        otherThink->m_bot->OnPlayerBumped(this);
    }
    if (m_collideSoundCooldown.TryGoOff()) {
        IP_CallScriptOnCollide(GetPlayerObject(), "OnPlayerCollideSoundActivate", otherThink->GetPlayerObject(),
                               *a_point, sqrtf((oldVelocity - m_velocity).LengthSquared()));
        if (otherThink->m_collideSoundCooldown.m_isReady) {
            otherThink->m_collideSoundCooldown.m_isReady = false;
            otherThink->m_collideSoundCooldown.m_timeLeft = otherThink->m_collideSoundCooldown.m_period;
        }
    }
}

// 0x801C93A8
void IThink_IP_Player::HandleHit(const IP_Hit* a_hit) {
    if (a_hit->m_object == 0) {
        return;
    }
    GameObjectHandle handle(a_hit->m_object);
    if (m_touching.Find(handle) == -1) {
        m_touching.Add(handle);
    }
    if (a_hit->m_object->GetType() == GOT_IP_PLAYER) {
        IPPlayer* player = static_cast<IPPlayer*>(a_hit->m_object);
        Vector3 center = player->GetCenter();
        BumpPlayer(player, &a_hit->m_point, &a_hit->m_from, &center);
    } else {
        BounceOffObject(a_hit->m_object, &a_hit->m_point, Vector3(a_hit->m_normal));
    }
}

// 0x801C9514
void IThink_IP_Player::ShareBump(float a_speed, const Vector3* a_normal, const Vector3* a_direction,
                                 IThink_IP_Player* a_other) {
    float squareness = fabsf(Dot(*a_normal, *a_direction));
    Vector3 push = *a_normal * squareness * a_speed;
    float length = sqrtf(push.LengthSquared());
    float boosted = length * m_params.m_bumpScale + m_params.m_bumpAdd;
    float gain = boosted - length;
    if (gain > 0.0f) {
        if (gain > m_bumpSpeedLeft) {
            gain = m_bumpSpeedLeft;
        }
        boosted = length + gain;
        m_bumpSpeedLeft -= gain;
    }
    NormalizeVector(push);
    push *= boosted;
    a_other->AddPush(&push, false);
    AddPush(&-push, false);
}

// 0x801C9868
// At most 15 fast; also starts the bump animation
void IThink_IP_Player::AddPush(const Vector3* a_push, bool a_keepsSpeed) {
    if (m_isPlayerOnGround) {
        return;
    }
    Vector3 before;
    before.x = m_velocity.x;
    before.y = m_velocity.y;
    before.z = m_velocity.z;
    m_velocity += *a_push;
    float speed = sqrtf(m_velocity.LengthSquared());
    if (a_keepsSpeed && speed > sqrtf(before.LengthSquared()) && speed > 1.0e-6f) {
        NormalizeVector(m_velocity);
        m_velocity *= Length(before);
    }
    if (Length(m_velocity) > 15.0f) {
        NormalizeVector(m_velocity);
        m_velocity *= 15.0f;
    }
    float change = Distance(before, m_velocity);
    if (Dot(*a_push, GetPlayerObject()->m_frame->modelling.at) < 0.0f) {
        StartBumpAnim(change, IP_ANIM_FLOAT_BUMP_UP);
    } else {
        StartBumpAnim(change, IP_ANIM_FLOAT_BUMP_DOWN);
    }
}

// 0x801CA0CC
void IThink_IP_Player::StartBumpAnim(float a_strength, int a_anim) {
    const AnimControllerEntry& entry = m_anims[a_anim];
    float duration = entry.m_anim != 0 ? entry.m_anim->m_duration : 0.0f;
    if (m_bumpTime > 0.0f) {
        float remaining = m_bumpStrength * (m_bumpTime / duration);
        m_bumpStrength = a_strength + remaining;
    } else {
        m_bumpStrength = a_strength;
    }
    m_bumpTime = duration;
    m_bumpAnim.m_value = a_anim;
    m_bumpAnim.m_isSet = true;
}

// 0x801CA12C
// Scaled with the scroll speed
float IThink_IP_Player::GetMaxFallSpeed() {
    float speed = m_params.m_moveTuning[IP_TUNE_MAX_FALL_SPEED];
    speed *= ManagerIn(GetManagerObject())->m_scrollSpeedMultiplier;
    return speed;
}

// 0x801CA170
float IThink_IP_Player::GetFloatHeight() {
    if (m_hasHitGround) {
        return 0.0f;
    }
    float fill = m_air.GetFill();
    if (fill <= 0.05f) {
        if (!m_isPlayerOnGround) {
            return 0.05f;
        }
        return 0.0f;
    }
    float radius = GetIPPlayer()->GetRadius();
    return fill * (m_params.m_maxFloatHeight - radius) + radius;
}

// 0x801CA204
float IThink_IP_Player::GetDrag(float a_dt) {
    float fullScale = m_params.m_moveTuning[IP_TUNE_DRAG_FULL];
    float scale = Blend(1.0f, fullScale, m_air.GetShownFill());
    float perSpeed = m_params.m_moveTuning[IP_TUNE_DRAG_PER_SPEED];
    float base = m_params.m_moveTuning[IP_TUNE_DRAG];
    return scale * (a_dt * (perSpeed * Length(m_velocity) + base));
}

// 0x801CA374
bool IThink_IP_Player::Pump() {
    m_sincePump = 0.0f;
    if (m_pumpWait > 0.0f) {
        return false;
    }
    if (IsJumping()) {
        return false;
    }
    m_releaseTime = 0.0f;
    m_pumpWait = m_params.m_pumpDelay;
    float skillScale = Blend(1.2f, 0.8f, GetSkill());
    m_air.Pump(skillScale * m_params.m_pumpAmount);
    m_isPumpAnimWanted = true;
    m_isPumpAnimStarted = false;
    if (m_isPlayerOnGround && !IsJumping()) {
        SetJumping(true);
        Vector3 forward = GetPlayerObject()->m_frame->modelling.at;
        NormalizeVector(forward);
        const Vector3& runVelocity = forward * GetBiPed(GetPlayerObject())->GetSpeed();
        m_velocity = runVelocity * 0.75f;
    } else if (!m_isPlayerOnGround && m_isGravityOn && m_velocity.y < 0.0f) {
        m_velocity.y -= m_gravityVelocity.y;
        if (m_velocity.y > 0.0f) {
            m_velocity.y = 0.0f;
        }
    }
    CallScriptFunction(GetPlayerObject(), "OnPump");
    return true;
}

// 0x801CA63C
void IThink_IP_Player::SetJumping(bool a_isJumping) {
    if (m_isJumping == a_isJumping) {
        return;
    }
    m_hasHitGround = false;
    ClearVelocity();
    if (a_isJumping) {
        m_turnDirection = Vector3(1.0f, 0.0f, 0.0f);
    }
    m_isJumping = a_isJumping;
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    IAnimate* animate = AnimOf(GetPlayerObject());
    if (a_isJumping) {
        m_isAnimStarted = false;
        if (animate != 0 && mover != 0) {
            m_animController.FadeOutAll(0.01f);
            animate->AnimBlender::m_rootFlags = ROOT_STILL | ROOT_HELD;
            mover->AddScriptFlags(MOVE_OPT_ROOT_MOVE);
        }
        m_velocity.y = m_params.m_moveTuning[IP_TUNE_JUMP_SPEED];
    } else {
        if (!IsFlying()) {
            m_air.Empty();
        }
        if (animate != 0 && mover != 0) {
            animate->AnimBlender::m_rootFlags = 0;
            mover->ClearScriptFlags(MOVE_OPT_ROOT_MOVE);
        }
    }
}

// 0x801CA85C
bool IThink_IP_Player::IsJumping() {
    return m_isJumping;
}

// 0x801CA864
// a_rate is in radians a second
void IThink_IP_Player::TurnToFace(float a_dt, float a_rate, const Vector3* a_direction) {
    float turn = 1.0f;
    float tilt = 1.0f;
    Vector3 forward = GetPlayerObject()->m_frame->modelling.at;
    float across = sqrtf(a_direction->x * a_direction->x + a_direction->z * a_direction->z);
    if (across > 0.05f) {
        float yaw = GetTurnAngle2D(forward.x, forward.z, a_direction->x, a_direction->z);
        if (fabsf(yaw) > 0.15707964f) {
            if (yaw > 0.05f) {
                turn = -turn;
            }
            yaw = ClampToRange(turn * (-a_rate * a_dt), -yaw, yaw);
            TurnAboutAxis(yaw, 1);
        }
    }
    float forwardAcross = sqrtf(forward.x * forward.x + forward.z * forward.z);
    float directionAcross = sqrtf(a_direction->x * a_direction->x + a_direction->z * a_direction->z);
    float pitch = GetTurnAngle2D(forwardAcross, forward.y, directionAcross, a_direction->y);
    if (fabsf(pitch) > 0.15707964f) {
        if (GetPlayerObject()->m_frame->modelling.up.y < 0.0f) {
            tilt = -tilt;
        }
        pitch = ClampToRange(tilt * (-a_rate * a_dt), -pitch, pitch);
        TurnAboutAxis(pitch, 0);
    }
}

// 0x801CACEC
// Stages: up off the screen, out in depth, a loop, down to the ground, then off the screen
void IThink_IP_Player::UpdateExplodeFlight(float a_dt) {
    Vector3 center = GetIPPlayer()->GetCenter();
    m_air.SetReleaseValve(0.0f);
    switch (m_explodeStage) {
    case 1: {
        Plane top = GetScreenTop();
        TurnToFace(a_dt, 0.017453292f * m_params.m_moveTuning[IP_TUNE_EXPLODE_TURN_RATE], &Vector3(0.0f, 1.0f, 0.0f));
        float toEdge;
        if (IntersectPlane(top, center, Vector3(0.0f, 1.0f, 0.0f), toEdge) &&
            toEdge < -GetIPPlayer()->GetRadius()) {
            m_explodeStage++;
        }
        break;
    }
    case 2: {
        TurnToFace(a_dt, 0.017453292f * m_params.m_moveTuning[IP_TUNE_EXPLODE_TURN_RATE], &Vector3(0.0f, 0.0f, -1.0f));
        float depth = GetPlayerObject()->m_frame->modelling.pos.z;
        float nearZ = -fabsf(m_params.m_moveTuning[IP_TUNE_EXPLODE_NEAR_Z]);
        if (depth < nearZ) {
            m_explodeStage++;
            m_explodeTime = 0.0f;
            Vector3 position = GetPlayerObject()->m_frame->modelling.pos;
            position.z = nearZ;
            Plane left = GetScreenLeft();
            float toEdge;
            if (IntersectPlane(left, position, Vector3(-1.0f, 0.0f, 0.0f), toEdge)) {
                position.x -= toEdge;
                position.x += m_params.m_moveTuning[IP_TUNE_EXPLODE_RETURN_X];
                GameObject* object = GetPlayerObject();
                if (object->m_world != 0) {
                    Matrix matrix = object->m_frame->modelling;
                    AsVector3(matrix.pos) = position;
                    object->m_world->MoveObject(object, object->m_zones[0], &matrix);
                }
            }
            m_air.Empty();
        }
        break;
    }
    case 3: {
        if (m_explodeTime > 0.0f || GetRoomAbove(GetIPPlayer()->GetCenter()) > 1.2f) {
            m_explodeTime += a_dt;
        }
        float loop = m_explodeTime * m_params.m_moveTuning[IP_TUNE_EXPLODE_LOOP_RATE];
        if (loop > 1.0f) {
            m_explodeStage++;
        } else {
            float angle = loop * 3.1415927f * 2.0f + 4.712389f;
            float sine = sinf(angle);
            float cosine = cosf(angle);
            LookAlong(GetPlayerObject(), Vector3(cosine, sine, 0.0f), Vector3(-sine, cosine, 0.0f));
        }
        break;
    }
    case 4:
        TurnToFace(a_dt, 0.017453292f * m_params.m_moveTuning[IP_TUNE_EXPLODE_TURN_RATE], &Vector3(0.0f, -1.0f, 0.0f));
        if (m_hasHitGround) {
            m_explodeStage++;
        }
        break;
    case 5:
        CheckLeftScreen(true);
        break;
    }
}

// 0x801CB24C
void IThink_IP_Player::CheckObstacles() {
    GameObject* manager = GetManagerObject();
    World* world = g_world;
    if (manager == 0 || world == 0) {
        return;
    }
    bool touching = false;
    if (!IsInvincible()) {
        IThink_IP_Manager* think = ManagerIn(manager);
        Vector3 center = GetIPPlayer()->GetCenter();
        float radius = GetIPPlayer()->GetRadius();
        bool onGround = IsOnGround();
        for (unsigned int i = 0; i < think->m_obstacles.m_size; i++) {
            GameObject* object = LookUpHandle(think->m_obstacles.m_data[i]);
            if (object != 0 && object->m_collide != 0) {
                CollisionObject* collision = object->m_collide->m_object;
                if (object->m_render->m_drawnFrame == world->m_drawFrame) {
                    float testRadius = radius;
                    if (onGround && collision->m_kind == 1) {
                        testRadius = 0.5f * radius;
                    }
                    if (collision->TestSphere(&center.x, 0, testRadius)) {
                        if (!m_isTouchingObstacle) {
                            IP_CallScriptWithObject(GetPlayerObject(), "OnEntityCollide", object);
                        }
                        touching = true;
                    }
                }
            }
        }
    }
    m_isTouchingObstacle = touching;
}

// 0x801CB418
void IThink_IP_Player::UpdateSteering(float a_dt) {
    IMoveBiPed* mover = GetBiPed(GetPlayerObject());
    if (mover == 0) {
        return;
    }
    if (m_explodeStage != 0) {
        UpdateExplodeFlight(a_dt);
    } else if (m_scriptedState) {
        if (m_hasFinished && m_scriptedVelocity.x <= 0.1f) {
            m_scriptedVelocity.x = 0.1f;
        }
        if (IsFlying()) {
            Vector3 delta = m_scriptedVelocity * a_dt;
            MoveOnScreen(&delta);
        } else if (!IsZero(m_scriptedVelocity)) {
            mover->SetTopSpeed(GetRunSpeed());
            mover->SetTarget(&Vector3(1.0f, 0.0f, 0.0f));
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->AddScriptFlags(MOVE_OPT_DIRECTION);
        }
    } else if (!m_overAnim.m_isSet && !m_isHitByDebris) {
        if (!IsZero(m_turnDirection) && IsFlying()) {
            Matrix matrix = GetPlayerObject()->m_frame->modelling;
            float step = 0.017453292f * m_params.m_moveTuning[IP_TUNE_TILT_RATE] * a_dt;
            if (TurnTowards(&matrix, &Vector3(matrix.at), &Vector3(m_turnDirection),
                            &Vector3(0.0f, 1.0f, 0.0f), step)) {
                if (TurnTowards(&matrix, &Vector3(matrix.up),
                                &Vector3(-m_turnDirection.y, m_turnDirection.x, 0.0f), &m_turnDirection, step)) {
                    SetZeroVector(m_turnDirection);
                }
            }
            RwMatrixOptimize(&matrix, 0);
            PlaceObject(GetPlayerObject(), &matrix);
        }
        if (m_padIndex >= 0) {
            Viewport* view = ViewportAt(m_viewIndex);
            Camera* camera = view != 0 ? view->GetCamera() : 0;
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                if (camera != 0) {
                    SteerByPad(a_dt, camera, pad, mover);
                    if (pad->JustPressed(IP_ACTION_PUMP)) {
                        Pump();
                    }
                    if (pad->IsHeld(IP_ACTION_RELEASE) || pad->IsHeld(IP_ACTION_RELEASE_ALT)) {
                        m_air.SetReleaseValve(1.0f);
                    }
                }
            } else {
                mover->SetFlags(0);
            }
        } else if (m_botWaitTime <= 0.0f) {
            if (m_bot != 0) {
                if (m_isBotSteeringRound) {
                    RestoreTarget(mover);
                }
                SteerByBot(a_dt);
                if (m_isBotSteeringRound) {
                    SteerAroundWalls(mover, false, -1.0f);
                }
            }
        } else {
            m_botWaitTime -= a_dt;
        }
    }
}

// 0x801CBB44
IPPlayer* IThink_IP_Player::GetIPPlayer() {
    return static_cast<IPPlayer*>(IComponent::m_owner);
}

// 0x801CBB4C
// Looked up by name the first time
GameObject* IThink_IP_Player::GetManagerObject() {
    if (m_manager.m_value != 0) {
        GameObjectHandle handle = m_manager;
        GameObject* manager = GetObject(handle);
        if (manager != 0) {
            return manager;
        }
        return 0;
    } else if (m_params.m_managerName != 0) {
        GameObject* object = GetPlayerObject()->m_world->FindObject(m_params.m_managerName);
        m_manager = object->m_handle;
        return object;
    }
    return 0;
}

// 0x801CBBF0
void IThink_IP_Player::SteerByBot(float a_dt) {
    if (m_bot != 0 && !m_scriptedState) {
        m_bot->Update(a_dt);
        m_liftAccel = 0.0f;
        if (m_bot->m_wantsPump && Pump()) {
            m_bot->OnPumped();
        }
        if (IsFlying() && !m_isJumping) {
            SteerInAir(a_dt, m_bot->m_stickX, -m_bot->m_stickY);
            if (m_bot->m_wantsRelease) {
                m_air.SetReleaseValve(1.0f);
            }
        }
        IMoveBiPed* mover = GetBiPed(GetPlayerObject());
        if (mover != 0) {
            if (!IsZero(m_bot->m_runDirection)) {
                mover->SetTopSpeed(m_botRunSpeedScale * GetRunSpeed());
                mover->SetTarget(&m_bot->m_runDirection);
                mover->AddScriptFlags(MOVE_OPT_DIRECTION);
                mover->SetFlags(MOVE_STATE_TO_TARGET);
            } else if (m_bot->m_stopsMover) {
                mover->SetFlags(0);
            }
        }
    }
}

// 0x801CBF14
void IThink_IP_Player::UpdateFlyingAnims(float a_dt) {
    if (m_anims[IP_ANIM_FLOAT].m_anim != 0 &&
        (m_anims[IP_ANIM_FLOAT].m_anim != 0 ? m_anims[IP_ANIM_FLOAT].m_anim->m_morphAnim : 0) != 0) {
        m_morphAnim = &m_anims[IP_ANIM_FLOAT];
    }
    m_anims[IP_ANIM_FLOAT].SetWeight(1.0f);
    if (m_overAnim.m_isSet) {
        AnimControllerEntry* overAnim = GetOverAnim();
        if (overAnim != 0) {
            m_anims[IP_ANIM_FLOAT].SetWeight(-1.0f);
            float phase = 0.0f;
            if (StepAnimToEnd(overAnim, &m_isAnimStarted, &phase)) {
                m_overAnim.m_isSet = false;
                m_air.Empty();
                m_hasHitGround = false;
                SetZeroVector(m_landVelocity);
            } else if (phase < m_params.m_otherTuning[IP_TUNE_ANIM_SHARE]) {
                IMoveBiPed* mover = GetBiPed(GetPlayerObject());
                if (mover != 0 && (overAnim->m_anim != 0 ? overAnim->m_anim->m_duration : 0.0f) > 0.0f) {
                    float slide = Clamp(m_landVelocity.x * m_params.m_otherTuning[IP_TUNE_SLIDE_PER_SPEED],
                                        -m_params.m_otherTuning[IP_TUNE_MAX_SLIDE_SPEED],
                                        m_params.m_otherTuning[IP_TUNE_MAX_SLIDE_SPEED]);
                    mover->MoveBy(Vector3(slide * a_dt, 0.0f, 0.0f));
                }
            }
        }
    } else {
        if (m_explodeStage != 0) {
            if (m_isPlayerOnGround) {
                m_anims[IP_ANIM_IDLE].SetWeight(-1.0f);
            } else {
                m_anims[IP_ANIM_FLOAT].SetWeight(-1.0f);
                m_anims[IP_ANIM_FLOAT_EXPLODED].SetWeight(1.0f);
            }
        } else if (m_isPumpAnimWanted) {
            m_anims[IP_ANIM_FLOAT].SetWeight(-1.0f);
            if (StepAnimToEnd(&m_anims[IP_ANIM_FLOAT_INFLATE], &m_isPumpAnimStarted, 0)) {
                m_anims[IP_ANIM_FLOAT_INFLATE].SetWeight(1.0f);
                m_isPumpAnimWanted = false;
            }
        } else {
            if (m_stickX > 0.2f) {
                m_anims[IP_ANIM_FLOAT].SetWeight(-1.0f);
                m_anims[IP_ANIM_FLOAT_FORWARD].SetWeight(m_stickX);
            } else if (m_stickX < -0.2f) {
                m_anims[IP_ANIM_FLOAT].SetWeight(-1.0f);
                m_anims[IP_ANIM_FLOAT_BACKWARD].SetWeight(-m_stickX);
            }
            m_stickX = 0.0f;
        }
        if (m_bumpTime > 0.0f && m_bumpAnim.m_isSet) {
            m_anims[m_bumpAnim.m_value].SetWeight(Lesser(1.0f, m_bumpStrength / m_params.m_fullBumpSpeed));
        }
    }
}

// 0x801CC1C4
// Flying, jumping, or idle/walk/run by how fast it moved
void IThink_IP_Player::UpdateAnims(float a_dt, IMoveBiPed* a_mover, IAnimate* a_animate) {
    if (m_bumpTime > 0.0f) {
        m_bumpTime -= a_dt;
        if (m_bumpTime <= 0.0f) {
            m_bumpAnim.m_isSet = false;
        }
    }
    if ((IsFlying() && !m_isJumping) || m_overAnim.m_isSet) {
        UpdateFlyingAnims(a_dt);
        return;
    }
    if (m_morphAnim != 0) {
        m_animController.SetPlaySpeed(1.0f);
        m_morphAnim = 0;
    }
    float speed = sqrtf(GetIPPlayer()->GetMovement().LengthSquared());
    float rate;
    if (a_dt > 0.0f) {
        rate = speed / a_dt;
    } else {
        rate = 0.0f;
    }
    if (m_isJumping) {
        if (StepAnimToEnd(&m_anims[IP_ANIM_JUMP], &m_isAnimStarted, 0)) {
            m_anims[IP_ANIM_IDLE].SetWeight(1.0f);
            SetJumping(false);
        }
    } else if (m_animController.BlendBySpeed(rate, &m_anims[IP_ANIM_IDLE], &m_anims[IP_ANIM_WALK])) {
        if (rate > 0.01f) {
            m_anims[IP_ANIM_WALK].SetWeight(1.0f);
            m_anims[IP_ANIM_IDLE].SetWeight(-1.0f);
            a_animate->SetMotionSpeed(rate, BONE_SET_WALK);
        }
    } else if (!m_animController.BlendBySpeed(rate, &m_anims[IP_ANIM_WALK], &m_anims[IP_ANIM_RUN])) {
        if (m_animController.BlendBySpeed(rate, &m_anims[IP_ANIM_RUN], 0)) {
            a_animate->SetMotionSpeed(rate, BONE_SET_RUN);
        }
    }
}

// 0x801CC6B0
void IThink_IP_Player::OnDebrisCollision(bool a_isHit) {
    if (a_isHit == m_isHitByDebris) {
        return;
    }
    float speed = sqrtf(m_velocity.LengthSquared());
    if (speed > 1.0e-6f) {
        float strength = 1.5f + sqrtf(m_velocity.LengthSquared());
        NormalizeVector(m_velocity);
        const Vector3& push = -m_velocity * strength;
        AddPush(&push, true);
    }
    m_isHitByDebris = a_isHit;
    m_debrisTime = 0.0f;
}

// 0x801CCA9C
float IThink_IP_Player::GetSkill() {
    return GetCurveValue(0, true, m_difficulty);
}

// 0x801CCAC8
// Sets the velocity it moves at while the scripts move it
int gmfIP_SetScriptedVelocity(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, velocity, 0);
    part->m_scriptedVelocity = *velocity;
    return GM_OK;
}

// 0x801CCBBC
// Sets the air to a share of the over inflated amount
int gmfIP_SetPantInflationAsProportion(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    float proportion;
    switch (a_thread->ParamType(0)) {
    case GM_FLOAT:
        proportion = a_thread->Param(0).m_value.m_float;
        break;
    case GM_INT:
        proportion = a_thread->Param(0).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    part->m_air.SetInflationAsProportion(proportion);
    IPPlayer* player = part->GetIPPlayer();
    player->SetFill(part->m_air.GetShownFill());
    return GM_OK;
}

// 0x801CCCE4
// Its velocity
int gmfIP_GetVelocity(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->IsFlying()) {
        gmVector3_Push(a_thread, &part->m_velocity.x);
    } else {
        Vector3 velocity = *GetBiPed(part->GetPlayerObject())->GetActualVelocity();
        gmVector3_Push(a_thread, &velocity.x);
    }
    return GM_OK;
}

// 0x801CCEB8
// Takes over its movement, or hands it back
int gmfIP_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(value, 0);
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_scriptedState = value != 0;
    IMoveBiPed* mover = GetBiPed(part->GetPlayerObject());
    if (mover != 0) {
        mover->SetFlags(0);
    }
    ManagerIn(part->GetManagerObject())->CheckShowAllNets();
    return GM_OK;
}

// 0x801CD038
// Whether it's on the ground
int gmfIP_IsPlayerOnGround(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_isPlayerOnGround != 0);
    return GM_OK;
}

// The object's script string ("" if it has none)
static inline const char* ScriptString(GameObject* a_object, const char* a_key) {
    return a_object->m_script->GetString(a_key, "");
}

// 0x801CD124
// The m_pointAllocation of a trigger's first net; no script calls this
int gmfIP_GetPointZoneFromTrigger(gmThread* a_thread) {
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, trigger, 0);
    if (trigger == 0) {
        return GM_EXCEPTION;
    }
    World* world = part->GetPlayerObject()->m_world;
    if (world == 0) {
        return GM_EXCEPTION;
    }
    const char* netName = ScriptString(trigger, IP_GetNetKey(0).CStr());
    if (netName == 0 || strlen(netName) == 0) {
        return GM_EXCEPTION;
    }
    GameObject* net = world->FindObject(netName);
    if (net == 0) {
        return GM_EXCEPTION;
    }
    int points = GetScriptInt(net, g_ipPointAllocationKey, 0);
    if (points <= 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(points);
    return GM_OK;
}

// Named after their script functions (real); the gmf prefix is made up
gmFunctionEntry s_IP_PlayerLib[] = {
    {"IP_SetPantInflationAsProportion", gmfIP_SetPantInflationAsProportion},
    {"IP_SetScriptedVelocity", gmfIP_SetScriptedVelocity},
    {"IP_SetScriptedState", gmfIP_SetScriptedState},
    {"IP_GetPointZoneFromTrigger", gmfIP_GetPointZoneFromTrigger},
    {"IP_IsPlayerOnGround", gmfIP_IsPlayerOnGround},
    {"IP_GetVelocity", gmfIP_GetVelocity},
    {"IP_OnDebrisCollision", gmfIP_OnDebrisCollision},
    {"IP_IsInRunInSequence", gmfIP_IsInRunInSequence},
};

// 0x801CD2F0
// Knocks the player spinning
int gmfIP_OnDebrisCollision(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->OnDebrisCollision(true);
    return GM_OK;
}

// 0x801CD398
// Whether it's running back in
int gmfIP_IsInRunInSequence(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_IP_Player* part = ThinkOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->m_isInRunInSequence == 1) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801CD4B8
void BindIPPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_IP_PlayerLib, 8);
}

// 0x801CD4E8
int IThink_IP_Player::SetProperty(const char* a_name, const char* a_value) {
    return 0;
}
