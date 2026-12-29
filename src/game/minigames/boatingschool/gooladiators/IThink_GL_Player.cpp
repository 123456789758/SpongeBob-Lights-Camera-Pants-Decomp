// Goo-ladiators: the rider's think part: steering in the arena, bumping, firing goo, being hit by
// it, falling off and being brought back by the hook. Also the rider's script functions.
// The file name is made up (the original's isn't known). The names are made up, except the script
// functions' and the script properties'.
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Player.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.h"
#include "game/minigames/boatingschool/gooladiators/GLPlayer.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Launcher.h"
#include "game/minigames/boatingschool/gooladiators/GLLauncher.h"
#include "game/util/Geometry2D.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/system/GameLoop.h"
#include "engine/objects/GameObject.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "game/rendering/Viewport.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/util/MotionUtil.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>
#include <string.h>
#include "gmVector3Lib.h"
#include <new>
#include "engine/sound/SoundManager.h"
#include "game/minigames/boatingschool/gooladiators/GL_ComputerPlayer.h"
#include "game/minigames/boatingschool/gooladiators/GL_ScriptCalls.h"
#include "game/minigames/boatingschool/gooladiators/GL_Util.h"
#include "game/system/GameObjectType.h"
#include "engine/scripts/ScriptValues.h"

extern gmType GM_VECTOR3;

// Named after their script functions (real); the gmf prefix is made up
static int gmfGL_RequestLinePickup(gmThread* a_thread);
static int gmfGL_Invalidate(gmThread* a_thread);
static int gmfGL_GetGooStream(gmThread* a_thread);
static int gmfGL_GetRingOutCollisionObject(gmThread* a_thread);
static int gmfGL_ShouldRingOutAwardFullPoints(gmThread* a_thread);
static int gmfGL_SetScriptedState(gmThread* a_thread);
static int gmfGL_ReturnToStartPos(gmThread* a_thread);
static int gmfGL_GetVelocity(gmThread* a_thread);
static int gmfGL_ApplyPinballImpulse(gmThread* a_thread);
extern gmFunctionEntry s_GL_PlayerLib[9];

// The script variables that hold the goo values
static const char s_gooForceName[] = "m_gooForce";
static const char s_gooLengthName[] = "m_gooLength";
static const char s_gooColourName[] = "m_gooColour";

static const char s_doneSignal[] = "Done";

#pragma explicit_zero_data on
// FLT_MAX until FindFloorHeight() finds it
float g_glFloorHeight = 3.4028235e38f;
// The defaults of the script properties of the same names
float g_glDefaultFireTimeAutoRelease = 1.0f;
float g_glDefaultFireWindupPitchMin = 0.5f;
float g_glDefaultFireWindupPitchMax = 4.0f;
float g_glDefaultFireTimeMax = 1.0f;
float g_glDefaultSoundRideMinSpeed = 0.05f;
float g_glDefaultSoundRideMaxSpeed = 5.0f;
float g_glDefaultSoundRideMinVolume = 0.1f;
float g_glDefaultSoundRideMaxVolume = 1.0f;
float g_glDefaultSoundRideMinPitch = 0.3f;
float g_glDefaultSoundRideMaxPitch = 5.0f;
float g_glDefaultSoundRamMinImpactSpeed = 0.05f;
float g_glDefaultSoundRamMaxImpactSpeed = 20.0f;
float g_glDefaultSoundRamMinVolume = 0.1f;
float g_glDefaultSoundRamMaxVolume = 1.0f;
float g_glDefaultGooStrengthMin = 0.5f;
float g_glDefaultGooStrengthMax = 1.0f;
float g_glDefaultGooLengthMin = 0.2f;
float g_glDefaultGooLengthMax = 1.0f;
// Limits of the values worked out below
float g_glMaxLeanWeight = 1.0f;
float g_glMaxImpulseShare = 1.0f;
float g_glMinBumpScale = 0.5f;
float g_glMinCharge = 0.0f;
float g_glMaxCharge = 1.0f;
float g_glMinGooSpeed = 0.0f;
float g_glMinHitAlong = 0.0f;
float g_glMaxHitAlong = 1.0f;
float g_glMinHitSide = -1.0f;
float g_glMaxHitSide = 1.0f;
float g_glMaxBumpStartWeight = 1.0f;
float g_glMinBumpWeight = 0.1f;
float g_glMaxBumpWeight = 1.0f;
float g_glMinStreamFraction = 0.0f;
float g_glMaxStreamFraction = 1.0f;
float g_glMinOtherFraction = 0.0f;
float g_glMaxOtherFraction = 1.0f;
#pragma explicit_zero_data reset

// The riding animation gets faster between these speeds
static const float s_minRideAnimSpeed = 4.0f;
static const float s_maxRideAnimSpeed = 10.0f;

// Numbers the pushes; the later one wins
unsigned int g_glPushCount;

inline Vector3::Vector3() {}

// Stops a looping sound and forgets it
static inline void ReleaseSound(SoundInstance*& a_sound) {
    if (a_sound != 0) {
        a_sound->SetCallback(0, 0);
        a_sound->Stop(0.0f, false);
        a_sound = 0;
    }
}

// The pad's button for a_button (through its map, if it has one)
static inline int MappedButton(Gamepad* a_pad, int a_button) {
    return a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
}

static inline float FloorLength(const GL_FloorVector& a_vector) {
    return sqrtf(a_vector.LengthSquared());
}

static inline void NormalizeOnFloor(GL_FloorVector& a_vector) {
    float length = FloorLength(a_vector);
    if (length == 0.0f) {
        a_vector.x = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
}

static inline bool IsZeroOnFloor(const GL_FloorVector& a_vector) {
    return a_vector.x == 0.0f && a_vector.z == 0.0f;
}

static inline GL_FloorVector OnFloor(const Vector3& a_vector) {
    return GL_FloorVector(a_vector.x, a_vector.z);
}

// NULL if the object isn't a rider
static inline IThink_GL_Player* GetRiderPartOf(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_GL_PLAYER) {
        return 0;
    }
    return static_cast<IThink_GL_Player*>(a_object->m_think);
}

// The rider a script function was called on
static inline IThink_GL_Player* GetThisRider(gmThread* a_thread) {
    return GetRiderPartOf((GameObject*)a_thread->ThisUser_NoChecks());
}

static inline void StartInvincibility(IThink_GL_Player* a_rider) {
    a_rider->SetInvincible(RandRange(a_rider->m_invincibleTimeMin, a_rider->m_invincibleTimeMax));
}

// 0x801506B8
IThink_GL_Player::IThink_GL_Player() : m_isWalking(false) {
    m_fireTimeAutoRelease = 0.0f;
    m_fireWindupPitchMin = 0.0f;
    m_fireWindupPitchMax = 0.0f;
    m_fireTimeMax = 0.0f;
    m_soundRideMinSpeed = 0.0f;
    m_soundRideMaxSpeed = 0.0f;
    m_soundRideMinVolume = 0.0f;
    m_soundRideMaxVolume = 0.0f;
    m_soundRideMinPitch = 0.0f;
    m_soundRideMaxPitch = 0.0f;
    m_soundRamMinImpactSpeed = 0.0f;
    m_soundRamMaxImpactSpeed = 0.0f;
    m_soundRamMinVolume = 0.0f;
    m_soundRamMaxVolume = 0.0f;
    m_gooStrengthMin = 0.0f;
    m_gooStrengthMax = 0.0f;
    m_gooLengthMin = 0.0f;
    m_gooLengthMax = 0.0f;
    m_gooChargeSoundName = 0;
    m_hasReadProperties = false;
    m_isStopping = false;
    m_faceDirection = Vector3(0.0f, 0.0f, 0.0f);
    m_walkDirection = Vector3(0.0f, 0.0f, 0.0f);
    m_time = 0.0f;
    m_lastGooHitTime = -100.0f;
    m_state = GL_RIDER_RIDING;
    m_isScripted = false;
    m_chargeTime = 0.0f;
    m_isCharging = false;
    m_isChargeStarted = false;
    m_isChargeInterrupted = false;
    unk6F8 = 0;
    m_isFireHeld = false;
    m_managerName = 0;
    m_launcherName = 0;
    m_drag = 1.0f;
    m_fireDelay = 0.0f;
    m_fireDelayLeft = 0.0f;
    m_hook.m_value = 0;
    m_managerObject.m_value = 0;
    m_launcher.m_value = 0;
    m_lastHit.m_value = 0;
    m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    m_padVelocity = Vector3(0.0f, 0.0f, 0.0f);
    m_heading = Vector3(0.0f, 0.0f, 0.0f);
    m_fireVelocity = Vector3(0.0f, 0.0f, 0.0f);
    m_maxFireSpeed = 3.4028235e38f;
    unk62C = 0.5f;
    m_fullBumpStrength = 8.0f;
    m_fullBumpSpeed = 8.0f;
    m_minCounterToFire = 0.2f;
    m_fallDepth = -1.6f;
    m_fallSpeed = -0.5f;
    m_fallen = 0.0f;
    m_isLaunchAnimStarted = false;
    m_stateStep = 0;
    m_computer = 0;
    m_isBumping = true;
    m_rideSound = 0;
    m_ramSoundDelay = 0.0f;
    m_chargeSound = 0;
    m_pushTime = 0.0f;
    ClearPush();
}

// 0x801508E4
IThink_GL_Player::~IThink_GL_Player() {
    if (m_computer != 0) {
        m_computer->~GL_ComputerPlayer();
        MemFree(m_computer);
    }
}

// 0x8015099C
IThink_GL_Player* CreateIThink_GL_Player(GameObject* a_object, GLPlayerData* a_data) {
    IThink_GL_Player* rider = (IThink_GL_Player*)MemAlloc(sizeof(IThink_GL_Player), 0);
    new (rider) IThink_GL_Player;
    rider->SetOwner(a_object);
    rider->SetUp(a_data, true);
    memset(&rider->m_skill, 0, sizeof(rider->m_skill));
    rider->m_skill.m_steersRoundWalls = true;
    rider->m_skill.m_pauseTime = 0.0f;
    rider->m_managerName = a_data->m_managerName;
    rider->m_drag = a_data->m_drag;
    rider->m_launcherName = a_data->m_launcherName;
    rider->m_fireDelay = a_data->m_fireDelay;
    rider->m_maxFireSpeed = a_data->m_maxFireSpeed;
    rider->unk62C = a_data->unkE4;
    rider->m_fullBumpStrength = a_data->m_fullBumpStrength;
    rider->m_fullBumpSpeed = a_data->m_fullBumpSpeed;
    rider->m_minCounterToFire = a_data->m_minCounterToFire;
    rider->m_fallDepth = a_data->m_fallDepth;
    rider->m_fallSpeed = a_data->m_fallSpeed;
    rider->m_skill.m_itemDelay = a_data->m_itemDelay;
    rider->m_skill.m_itemRange = a_data->m_itemRange;
    rider->m_skill.m_edgeMargin = a_data->m_edgeMargin;
    rider->m_skill.unk14 = a_data->unk108;
    rider->m_skill.m_maxChaseTime = a_data->m_maxChaseTime;
    rider->m_skill.m_maxPauseTime = a_data->m_maxPauseTime;
    rider->m_skill.m_pauseInterval = a_data->m_pauseInterval;
    rider->m_skill.m_aimError = a_data->m_aimError;
    rider->m_skill.m_reactionTime = a_data->m_reactionTime;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_object->m_move);
    if (mover != 0 && mover->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    BindGLPlayerLib(g_scriptMachine);
    return rider;
}

// 0x80150B20
void IThink_GL_Player::Release() {
    this->~IThink_GL_Player();
    MemFree(this);
}

static inline const char* GetLauncherBoneName(IThink_GL_Player* a_rider) {
    return static_cast<GLPlayer*>(a_rider->GetOwnerObject())->m_launcherBoneName;
}

// 0x80150B64
// With no pad it gets a computer player
bool IThink_GL_Player::Activate() {
    bool result = IThinkPlayer::Activate();
    GameObject* manager = GetOwnerObject()->m_world->FindObject(m_managerName);
    if (manager != 0 && manager->GetType() == GOT_GL_MANAGER) {
        m_managerObject = manager->m_handle;
    }
    if (GetOwnerObject()->m_zones[0]->m_data->m_name != 0) {
        GameObject* launcher =
            GetOwnerObject()->m_world->CreateObject(m_launcherName, 0, GetOwnerObject()->m_zones[0]->m_data->m_name,
                                                    true);
        if (launcher != 0 && launcher->GetType() == GOT_GL_LAUNCHER) {
            GameObjectHandle handle = GetOwnerObject()->m_handle;
            static_cast<GLLauncher*>(launcher)->SetRider(handle);
            m_launcher = launcher->m_handle;
            const char* boneName = GetLauncherBoneName(this);
            if (GetOwnerObject()->GetOrCreateHierarchy()->FindBoneId(boneName) >= 0) {
                g_identityMatrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(launcher->m_frame, &g_identityMatrix, 0);
                GetOwnerObject()->GetOrCreateHierarchy()->AddChild(launcher->GetOrCreateHierarchy(), boneName);
            }
        }
    }
    SetState(m_state, true);
    Invalidate(true);
    if (!IsPadControlled()) {
        m_computer = (GL_ComputerPlayer*)MemAlloc(sizeof(GL_ComputerPlayer), 0);
        new (m_computer) GL_ComputerPlayer;
        GameObjectHandle handle = GetOwnerObject()->m_handle;
        m_computer->SetOwnerHandle(&handle);
        m_computer->Start();
    }
    return result;
}

// 0x80150D20
IThink_GL_Manager* IThink_GL_Player::GetManager() {
    GameObject* manager = Deref<GameObject>(m_managerObject);
    if (manager != 0) {
        return static_cast<IThink_GL_Manager*>(manager->m_think);
    }
    return 0;
}

// 0x80150D88
void IThink_GL_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x80150DA8
void IThink_GL_Player::SetHook(const GameObjectHandle* a_hook, float a_dropSpeed) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
    if (a_hook != 0) {
        SetState(GL_RIDER_HOOKED, false);
        m_hook = *a_hook;
    } else {
        SetState(GL_RIDER_DROPPING, false);
        m_hook.m_value = 0;
        if (mover != 0) {
            Vector3 drop(0.0f, -a_dropSpeed, 0.0f);
            mover->ApplyPhysicsImpulse(&drop);
        }
    }
    if (mover != 0) {
        mover->SetGravityEnabled(m_hook.m_value == 0);
    }
    m_velocity = Vector3(0.0f, 0.0f, 0.0f);
}

// 0x80150E9C
void IThink_GL_Player::NameAnimations() {
    m_anims[GL_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[GL_ANIM_IDLE].m_name = "Idle";
    m_anims[GL_ANIM_RIDE_FORWARD].m_flags = ANIM_CYCLE;
    m_anims[GL_ANIM_RIDE_FORWARD].m_name = "RideForward";
    m_anims[GL_ANIM_RIDE_BACK].m_flags = ANIM_CYCLE;
    m_anims[GL_ANIM_RIDE_BACK].m_name = "RideBack";
    m_anims[GL_ANIM_RIDE_LEFT].m_flags = ANIM_CYCLE;
    m_anims[GL_ANIM_RIDE_LEFT].m_name = "RideLeft";
    m_anims[GL_ANIM_RIDE_RIGHT].m_flags = ANIM_CYCLE;
    m_anims[GL_ANIM_RIDE_RIGHT].m_name = "RideRight";
    m_anims[GL_ANIM_RING_OUT].m_flags = ANIM_CYCLE;
    m_anims[GL_ANIM_RING_OUT].m_name = "RingOut";
    m_anims[GL_ANIM_LIFE_LINE].m_flags = ANIM_CYCLE;
    m_anims[GL_ANIM_LIFE_LINE].m_name = "LifeLine";
    m_anims[GL_ANIM_LINE_DROP].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[GL_ANIM_LINE_DROP].m_name = "LineDrop";
    m_anims[GL_ANIM_LINE_DROP].m_blendOutTime = 0.25f;
    m_anims[GL_ANIM_BUMP_FORWARD].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[GL_ANIM_BUMP_FORWARD].m_name = "BumpForward";
    m_anims[GL_ANIM_BUMP_FORWARD].m_blendOutTime = 0.5f;
    m_anims[GL_ANIM_BUMP_LEFT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[GL_ANIM_BUMP_LEFT].m_name = "BumpLeft";
    m_anims[GL_ANIM_BUMP_LEFT].m_blendOutTime = 0.5f;
    m_anims[GL_ANIM_BUMP_RIGHT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[GL_ANIM_BUMP_RIGHT].m_name = "BumpRight";
    m_anims[GL_ANIM_BUMP_RIGHT].m_blendOutTime = 0.5f;
    m_anims[GL_ANIM_GOO_LAUNCH].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[GL_ANIM_GOO_LAUNCH].m_name = "GooLaunch";
}

// 0x80151034
void IThink_GL_Player::SetState(int a_state, bool a_force) {
    if (a_force || a_state != m_state) {
        m_stateStep = 0;
        switch (a_state) {
        case GL_RIDER_RIDING:
            break;
        case GL_RIDER_RINGOUT:
            if (GetOwnerObject()->m_collide != 0) {
                GetOwnerObject()->m_collide->Enable(false);
            }
            if (m_computer != 0) {
                if (m_push.m_type != GL_PUSH_NONE) {
                    m_computer->RememberTarget(&m_push.m_source);
                } else {
                    m_computer->RememberTarget(0);
                }
            }
            StopCharging(true);
            break;
        case GL_RIDER_HOOKED:
            m_fallen = 0.0f;
            switch (rand() % 3) {
            case 0:
                GetOwnerObject()->GetOrCreateSound()
                    ->Play(String("moat_rescue01"), false, 0.0f);
                break;
            case 1:
                GetOwnerObject()->GetOrCreateSound()
                    ->Play(String("moat_rescue02"), false, 0.0f);
                break;
            case 2:
            default:
                GetOwnerObject()->GetOrCreateSound()
                    ->Play(String("moat_rescue03"), false, 0.0f);
                break;
            }
            break;
        case GL_RIDER_DROPPING:
            if (GetOwnerObject()->m_collide != 0) {
                GetOwnerObject()->m_collide->Enable(true);
            }
            SetBumping(false);
            DropIntoRing();
            break;
        }
        m_state = a_state;
    }
}

// 0x80151240
void IThink_GL_Player::SetScriptedState(bool a_isScripted) {
    m_isScripted = a_isScripted;
    StopCharging(true);
    SetBumping(false);
}

// Neither invincible nor scripted
static inline bool IsReadyToAct(const IThink_GL_Player* a_rider) {
    bool ready = !a_rider->IsInvincible();
    if (ready) {
        ready = !a_rider->m_isScripted;
    }
    return ready;
}

// 0x80151280
// While it bumps, or riding and neither invincible nor scripted
bool IThink_GL_Player::CanBeHit() const {
    if (!m_isBumping) {
        bool ready = IsReadyToAct(this);
        if (m_state == GL_RIDER_RIDING && ready) {
            return true;
        }
        return false;
    }
    return true;
}

// 0x801512F4
// Turning it on pushes apart a rider it starts inside, and waits for the next frame
void IThink_GL_Player::SetBumping(bool a_isOn) {
    GameObject* const owner = GetOwnerObject();
    if (owner->m_collide != 0 && owner->m_collide->m_object != 0) {
        CollisionObject* box = owner->m_collide->m_object;
        if (!a_isOn) {
            box->m_group = GROUP_LEVEL_ONLY;
            box->m_blockMask &= ~GROUP_PLAYER;
            m_isBumping = false;
            return;
        }
        Array<CollisionObject*> colliders;
        GetManager()->CollectRiderColliders(&colliders, owner->m_handle);
        const Vector3* center = box->GetCenter();
        const Vector3* extent = box->GetExtent();
        bool isInside = false;
        for (unsigned int i = 0; i < colliders.m_size; i++) {
            if (colliders.m_data[i] != 0 && colliders.m_data[i]->TestBox(center, extent, 0)) {
                Vector3 offset = colliders.m_data[i]->m_center - box->m_center;
                offset.y = 0.0f;
                if (IsZero(offset)) {
                    offset.x = 1.0f;
                }
                Normalize(offset);
                offset *= 0.15f;
                Vector3 back(-offset.x, -offset.y, -offset.z);
                ApplyImpulse(&back, GL_IMPULSE_NONE, 0);
                if (colliders.m_data[i]->m_collide != 0) {
                    GameObject* other = colliders.m_data[i]->m_collide->IComponent::m_owner;
                    if (other->GetType() == GOT_GL_PLAYER && colliders.m_data[i]->m_collide->IComponent::m_owner != 0) {
                        GL_GetRiderPart(colliders.m_data[i]->m_collide->IComponent::m_owner)
                            ->ApplyImpulse(&offset, GL_IMPULSE_NONE, 0);
                    }
                }
                isInside = true;
                break;
            }
        }
        if (!isInside) {
            box->m_group = GROUP_PLAYER;
            box->m_blockMask |= GROUP_PLAYER;
            m_isBumping = true;
        }
    }
}

// 0x801516DC
void IThink_GL_Player::Update(float a_dt) {
    GameObject* owner = GetOwnerObject();
    IAnimate* animate = owner->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    m_time += a_dt;
    m_animController.BeginUpdate(animate);
    m_animController.SetPlaySpeed(1.0f);
    if (m_fireDelayLeft > 0.0f && !IsGooOut()) {
        m_fireDelayLeft -= a_dt;
    }
    if (m_ramSoundDelay > 0.0f) {
        m_ramSoundDelay -= a_dt;
    }
    switch (m_state) {
    default:
    case GL_RIDER_RIDING:
        StepControls(a_dt);
        StepRiding(a_dt);
        UpdateAnimations(mover, animate, a_dt);
        break;
    case GL_RIDER_HOOKED:
        StepHooked(a_dt);
        break;
    case GL_RIDER_RINGOUT:
        StepRingOut(a_dt);
        break;
    case GL_RIDER_DROPPING:
        StepDropping(a_dt);
        break;
    }
    m_animController.EndUpdate();
    if (m_push.m_type != GL_PUSH_NONE && IsPastEdge(0) && !IsGooOut()) {
        m_pushTime += a_dt;
    }
    UpdateBlink(false, a_dt);
    UpdateEffects(a_dt);
    UpdateRideSound(a_dt);
    IThink_GL_Launcher* launcher = GetLauncher();
    if (launcher != 0 && launcher->GetStream() != 0) {
        launcher->GetStream()->UpdateStream(a_dt);
    }
}

// 0x801518C8
void IThink_GL_Player::UpdateRideSound(float a_dt) {
    float speed = sqrtf(m_velocity.LengthSquared());
    if (m_state == GL_RIDER_RIDING && speed > m_soundRideMinSpeed) {
        if (m_rideSound == 0) {
            m_rideSound = GetOwnerObject()->GetOrCreateSound()->Play(m_soundPrefix + "bike", false, 0.0f);
            if (m_rideSound != 0) {
                m_rideSound->SetCallback(ClearSoundCallback, &m_rideSound);
            }
        }
        if (m_rideSound != 0) {
            float volume = RemapClamped(speed, m_soundRideMinSpeed, m_soundRideMaxSpeed,
                                        m_soundRideMinVolume,
                                        m_soundRideMaxVolume);
            float pitch = RemapClamped(speed, m_soundRideMinSpeed, m_soundRideMaxSpeed,
                                       m_soundRideMinPitch,
                                       m_soundRideMaxPitch);
            m_rideSound->SetVolume(volume);
            m_rideSound->SetPitch(pitch);
        }
    } else {
        ReleaseSound(m_rideSound);
    }
}

// 0x80151B14
// Turns to face the way it started, then rides again
void IThink_GL_Player::StepDropping(float a_dt) {
    KeepInvincible();
    m_anims[GL_ANIM_LINE_DROP].SetWeight(1.0f);
    const Vector3& facing = static_cast<GLPlayer*>(GetOwnerObject())->m_startFacing;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
    if (m_stateStep == 0) {
        if (mover != 0) {
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            mover->AddScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_UNSCALED);
            mover->SetTarget(&facing);
        }
        m_stateStep++;
    } else if (!mover->HasFlags(MOVE_STATE_TURN_TO_TARGET)) {
        StartInvincibility(this);
        SetState(GL_RIDER_RIDING, false);
    }
}

// 0x80151C64
void IThink_GL_Player::StepRingOut(float a_dt) {
    if (!HasFallen()) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
        if (mover != 0) {
            float sink = a_dt * m_fallSpeed;
            m_fallen += sink;
            Vector3 move(0.0f, sink, 0.0f);
            mover->MoveBy(&move, false);
        }
    }
    m_anims[GL_ANIM_RING_OUT].SetWeight(1.0f);
}

// 0x80151D00
bool IThink_GL_Player::HasFallen() const {
    return m_fallen < m_fallDepth;
}

// 0x80151D18
void IThink_GL_Player::StepRiding(float a_dt) {
    if (GetManager() != 0) {
        Array<CollisionObject*> colliders;
        if (!IsInvincible()) {
            GameObject* owner = GetOwnerObject();
            GetManager()->CollectRiderColliders(&colliders, owner->m_handle);
        }
        float timeLeft = a_dt;
        int i = 0;
        while (timeLeft >= 0.0f && i++ < 1) {
            timeLeft = MoveAndBounce(&colliders, false, timeLeft);
        }
    }
}

// 0x80151EA4
float IThink_GL_Player::GetBallRadius() const {
    GameObject* owner = GetOwnerObject();
    if (owner->m_collide != 0 && owner->m_collide->m_object != 0) {
        CollisionObject* box = owner->m_collide->m_object;
        return sqrtf(2.0f * (box->m_extent.x * box->m_extent.x));
    }
    return 0.0f;
}

// 0x80151FBC
// Past the arena's edge, or sunk below its floor
bool IThink_GL_Player::IsOutsideArena() const {
    if (g_glFloorHeight == 3.4028235e38f) {
        return false;
    }
    if (GetOwnerObject()->m_collide == 0) {
        return false;
    }
    CollisionObject* box = GetOwnerObject()->m_collide->m_object;
    if (box == 0) {
        return false;
    }
    IThink_GL_Player* self = const_cast<IThink_GL_Player*>(this);
    const Vector3& center = self->GetManager()->m_arenaCentre;
    float radius = self->GetManager()->GetRadius();
    float dx = box->m_center.x - center.x;
    float dz = box->m_center.z - center.z;
    if (sqrtf(dx * dx + dz * dz) > radius + 2.0f * GetBallRadius()) {
        return true;
    }
    return box->m_center.y - box->m_extent.y <= g_glFloorHeight - 0.000001f;
}

// 0x80152300
float IThink_GL_Player::MoveAndBounce(Array<CollisionObject*>* a_colliders, bool a_isRestReturned, float a_dt) {
    GameObject* owner = GetOwnerObject();
    CollisionWorld* collision = owner->m_world->m_collisionWorld;
    if (collision == 0 || owner->m_collide == 0 || owner->m_collide->m_object == 0) {
        return 0.0f;
    }
    Vector3 start = owner->m_collide->m_object->m_center;
    if (IsZero(m_velocity)) {
        return 0.0f;
    }
    float radius = GetBallRadius();
    Vector3 castEnd = start + m_velocity * a_dt;
    Vector3 velocity;
    velocity.x = m_velocity.x;
    velocity.y = m_velocity.y;
    velocity.z = m_velocity.z;
    float moveTime = a_dt;
    bool isBounced = false;
    CollisionHit hit;
    if (collision->CastSphereAgainst(radius, &start, &castEnd, &hit, a_colliders)) {
        isBounced = true;
        GameObject* hitObject = 0;
        if (hit.m_object->m_collide != 0) {
            hitObject = hit.m_object->m_collide->IComponent::m_owner;
        }
        if (hitObject != 0) {
            bool isSameObject = false;
            if (hit.m_fraction < 0.1f) {
                if (hitObject->m_handle == m_lastHit) {
                    isSameObject = true;
                }
            }
            m_lastHit = hitObject;
            if (!isSameObject) {
                moveTime = hit.m_fraction * a_dt;
                Vector3 otherCenter = hit.m_object->m_center;
                if (hitObject->GetType() == GOT_GL_PLAYER) {
                    Bump(hitObject, &start, &otherCenter);
                }
            }
        }
    } else {
        m_lastHit.m_value = 0;
    }
    Vector3 end = start + velocity * moveTime;
    if (isBounced) {
        Vector3 back(-velocity.x, -velocity.y, -velocity.z);
        if (back.LengthSquared() >= 0.0001f) {
            Normalize(back);
            end += back * 0.01f;
        }
    }
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
    Vector3 move(end.x - start.x, end.y - start.y, end.z - start.z);
    mover->MoveBy(&move, false);
    return a_isRestReturned ? a_dt - moveTime : 0.0f;
}

// Sets the launcher's force and length from a charge (0 to 1)
static inline void SetGooCharge(IThink_GL_Player* a_rider, float a_charge) {
    IThink_GL_Launcher* launcher = a_rider->GetLauncher();
    float force = Lerp(a_rider->m_gooStrengthMin, a_rider->m_gooStrengthMax, a_charge);
    float length = Lerp(a_rider->m_gooLengthMin, a_rider->m_gooLengthMax, a_charge);
    launcher->SetForce(false, force);
    launcher->m_length = length;
    launcher->m_charge = a_charge;
}

// 0x80152810
bool IThink_GL_Player::IsGooOut() {
    IThink_GL_Launcher* launcher = GetLauncher();
    return launcher != 0 ? launcher->IsFiring() : false;
}

// 0x80152844
void IThink_GL_Player::CallOnGooLaunchComplete() {
    m_fireVelocity = Vector3(0.0f, 0.0f, 0.0f);
    CallScript("OnGooLaunchComplete");
    if (m_computer != 0) {
        m_computer->ReconsiderTarget();
    }
}

// 0x8015289C
void IThink_GL_Player::DropIntoRing() {
    IThink_GL_Launcher* launcher = GetLauncher();
    if (launcher != 0) {
        launcher->Reset();
        Invalidate(true);
    }
    m_bump.Reset();
    ClearPush();
    CallScript("OnDropIntoRing");
}

// 0x80152910
void IThink_GL_Player::ThrowGoo(float a_charge) {
    SetGooCharge(this, a_charge);
    FireGoo(a_charge <= 0.0f);
}

// 0x801529B8
void IThink_GL_Player::FireGoo(bool a_isInstant) {
    float speed = sqrtf(m_velocity.LengthSquared());
    if (speed >= m_maxFireSpeed) {
        return;
    }
    if (m_fireDelayLeft > 0.0f) {
        return;
    }
    if (m_push.m_type != GL_PUSH_NONE && GetPushCounter() >= -m_minCounterToFire) {
        return;
    }
    IThink_GL_Launcher* launcher = GetLauncher();
    if (launcher != 0 && !launcher->IsFiring()) {
        m_fireVelocity = m_velocity;
        m_fireDelayLeft = m_computer != 0 ? m_computer->GetFireDelay(m_fireDelay) : m_fireDelay;
        m_isLaunchAnimStarted = false;
        launcher->Fire(a_isInstant);
        m_invincibleElapsed = 0.0f;
        unk2C = 0.0f;
        m_invincibleTime = 0.0f;
        SetBumping(true);
        CallScript("OnGooLaunch");
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
        if (mover != 0) {
            mover->SetFlags(0);
        }
    }
}

// 0x80152BF0
void IThink_GL_Player::ReadScriptProperties() {
    m_hasReadProperties = true;
    m_fireTimeAutoRelease = GetScriptFloat(GetOwnerObject(), "m_fireTimeAutoRelease", g_glDefaultFireTimeAutoRelease);
    m_fireWindupPitchMin = GetScriptFloat(GetOwnerObject(), "m_fireWindupPitchMin", g_glDefaultFireWindupPitchMin);
    m_fireWindupPitchMax = GetScriptFloat(GetOwnerObject(), "m_fireWindupPitchMax", g_glDefaultFireWindupPitchMax);
    m_fireTimeMax = GetScriptFloat(GetOwnerObject(), "m_fireTimeMax", g_glDefaultFireTimeMax);
    m_soundRideMinSpeed = GetScriptFloat(GetOwnerObject(), "m_soundRideMinSpeed", g_glDefaultSoundRideMinSpeed);
    m_soundRideMaxSpeed = GetScriptFloat(GetOwnerObject(), "m_soundRideMaxSpeed", g_glDefaultSoundRideMaxSpeed);
    m_soundRideMinVolume = GetScriptFloat(GetOwnerObject(), "m_soundRideMinVolume", g_glDefaultSoundRideMinVolume);
    m_soundRideMaxVolume = GetScriptFloat(GetOwnerObject(), "m_soundRideMaxVolume", g_glDefaultSoundRideMaxVolume);
    m_soundRideMinPitch = GetScriptFloat(GetOwnerObject(), "m_soundRideMinPitch", g_glDefaultSoundRideMinPitch);
    m_soundRideMaxPitch = GetScriptFloat(GetOwnerObject(), "m_soundRideMaxPitch", g_glDefaultSoundRideMaxPitch);
    m_soundRamMinImpactSpeed = GetScriptFloat(GetOwnerObject(), "m_soundRamMinImpactSpeed",
                                              g_glDefaultSoundRamMinImpactSpeed);
    m_soundRamMaxImpactSpeed = GetScriptFloat(GetOwnerObject(), "m_soundRamMaxImpactSpeed",
                                              g_glDefaultSoundRamMaxImpactSpeed);
    m_soundRamMinVolume = GetScriptFloat(GetOwnerObject(), "m_soundRamMinVolume", g_glDefaultSoundRamMinVolume);
    m_soundRamMaxVolume = GetScriptFloat(GetOwnerObject(), "m_soundRamMaxVolume", g_glDefaultSoundRamMaxVolume);
    m_gooStrengthMin = GetScriptFloat(GetOwnerObject(), "m_gooStrengthMin", g_glDefaultGooStrengthMin);
    m_gooStrengthMax = GetScriptFloat(GetOwnerObject(), "m_gooStrengthMax", g_glDefaultGooStrengthMax);
    m_gooLengthMin = GetScriptFloat(GetOwnerObject(), "m_gooLengthMin", g_glDefaultGooLengthMin);
    m_gooLengthMax = GetScriptFloat(GetOwnerObject(), "m_gooLengthMax", g_glDefaultGooLengthMax);
    const char* defaultSound = "goo_charger01";
    m_gooChargeSoundName = GetOwnerObject()->m_script->GetString("m_gooChargeSoundName", defaultSound);
}

// 0x80152E80
IThink_GL_Launcher* IThink_GL_Player::GetLauncher() {
    return static_cast<IThink_GL_Launcher*>(Deref<GameObject>(m_launcher)->m_think);
}

// 0x80152ED8
void IThink_GL_Player::StepControls(float a_dt) {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
    m_padVelocity = Vector3(0.0f, 0.0f, 0.0f);
    if (m_padIndex >= 0) {
        if (fn_80155CEC() && !m_isScripted) {
            ReadPad(a_dt);
        }
    } else if (m_skill.m_pauseTime <= 0.0f) {
        if (m_skill.m_steersRoundWalls) {
            RestoreTarget(mover);
        }
        StepComputer(a_dt);
        if (m_skill.m_steersRoundWalls) {
            SteerAroundWalls(mover, false, -1.0f);
        }
    } else {
        m_skill.m_pauseTime -= a_dt;
    }
    if (!IsZero(m_velocity)) {
        Vector3 brakeDirection = -m_velocity;
        Normalize(brakeDirection);
        float drag = GetDrag(a_dt);
        float deceleration = a_dt * mover->GetDeceleration();
        brakeDirection *= drag + deceleration;
        ApplyImpulse(&brakeDirection, GL_IMPULSE_BRAKE, 0);
    } else {
        TryClearPush(&g_origin);
    }
    bool isReady = IsReadyToAct(this);
    if (!m_isBumping && isReady) {
        SetBumping(true);
    }
    StepScripted(a_dt);
}

// 0x8015324C
void IThink_GL_Player::StepScripted(float a_dt) {
    if (!m_isScripted) {
        return;
    }
    bool canWalk = true;
    if (!m_isWalking || m_isStopping) {
        Brake(a_dt);
        canWalk = false;
        if (m_isStopping) {
            if (sqrtf(m_velocity.LengthSquared()) <= 0.000001f) {
                m_isStopping = false;
            }
        }
    }
    if (m_isWalking && canWalk) {
        Vector3 facing = FacingOf(GetOwnerObject());
        facing.y = 0.0f;
        Normalize(facing);
        Vector3 direction = m_walkTarget - PositionOf(GetOwnerObject());
        direction.y = 0.0f;
        float distance = Normalize(direction);
        bool isPast = Dot(m_walkDirection, direction) < 0.0f;
        if (distance < 0.2f || (isPast && distance < 0.35f)) {
            m_isWalking = false;
            if (IsZero(m_faceDirection)) {
                m_doneSignal.Send(s_doneSignal);
            }
        } else if (Dot(facing, direction) < 0.95f) {
            Brake(a_dt);
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            mover->AddScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_UNSCALED);
            mover->SetTarget(&direction);
        } else {
            float acceleration = GetAcceleration();
            float speed = RemapClamped(distance, 0.0f, 1.0f, 0.2f * acceleration, acceleration);
            m_heading = direction;
            Vector3 impulse = direction * a_dt * speed;
            ApplyImpulse(&impulse, GL_IMPULSE_STEER, 0);
            float limit = RemapClamped(2.0f * distance, 0.0f, m_topSpeed, 1.0f, m_topSpeed);
            float excess = sqrtf(m_velocity.LengthSquared()) - limit;
            if (excess > 0.0f) {
                const Vector3& brake = -direction * excess;
                ApplyImpulse(&brake, GL_IMPULSE_BRAKE, 0);
            }
        }
        m_walkDirection = direction;
        return;
    }
    if (!m_isWalking) {
        if (!IsZero(m_faceDirection)) {
            Vector3 facing = FacingOf(GetOwnerObject());
            facing.y = 0.0f;
            Normalize(facing);
            if (Dot(m_faceDirection, facing) >= 0.985f) {
                m_faceDirection = Vector3(0.0f, 0.0f, 0.0f);
                m_doneSignal.Send(s_doneSignal);
                return;
            }
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            mover->AddScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_UNSCALED);
            mover->SetTarget(&m_faceDirection);
        }
    }
}

// 0x80153BD4
float IThink_GL_Player::GetSkill() {
    return GetCurveValue(1, true, m_difficulty);
}

// 0x80153C00
void IThink_GL_Player::StepHooked(float a_dt) {
    m_anims[GL_ANIM_LIFE_LINE].SetWeight(1.0f);
    KeepInvincible();
    CallScriptFunction(GetOwnerObject(), "HookedStateUpdate");
}

// 0x80153C48
void IThink_GL_Player::KeepInvincible() {
    if (!IsInvincible()) {
        StartInvincibility(this);
    }
}

// Which way an object faces, as a unit vector
static inline void GetUnitFacing(GameObject* a_object, Vector3& a_facing) {
    a_facing = FacingOf(a_object);
    Normalize(a_facing);
}

static inline bool IsGooFiring(IThink_GL_Launcher* a_launcher) {
    return a_launcher != 0 ? a_launcher->IsFiring() : false;
}

// 0x80153CF8
void IThink_GL_Player::UpdateAnimations(IMoveBiPed* a_mover, IAnimate* a_animate, float a_dt) {
    if (m_anims[GL_ANIM_LINE_DROP].m_blend != 0) {
        m_anims[GL_ANIM_LINE_DROP].SetWeight(1.0f);
    }
    IThink_GL_Launcher* launcher = GetLauncher();
    if (IsGooFiring(launcher)) {
        if (!m_isLaunchAnimStarted) {
            m_animController.FadeOutAll(0.0f);
        }
        m_isLaunchAnimStarted = true;
        m_anims[GL_ANIM_GOO_LAUNCH].SetWeight(1.0f);
        return;
    }
    float speed = sqrtf(m_velocity.LengthSquared());
    if (m_bump.m_anim >= 0) {
        AnimInstance* blend = m_anims[m_bump.m_anim].GetBlend();
        float phase = blend != 0 ? blend->GetPhase() : 0.0f;
        if (phase < 0.97f) {
            float weight = m_bump.m_weight;
            if (weight > 0.8f) {
                weight = RemapClamped(sqrtf(m_velocity.LengthSquared()), 0.0f, 4.0f, 0.8f, weight);
            }
            m_anims[m_bump.m_anim].SetWeight(weight);
            if (weight >= 1.0f && m_bump.m_strength > m_fullBumpStrength) {
                return;
            }
        } else {
            m_bump.m_anim = -1;
        }
    }
    if (speed < 0.1f) {
        m_anims[GL_ANIM_IDLE].SetWeight(1.0f);
        return;
    }
    bool isStraight = true;
    m_animController.SetPlaySpeed(1.0f + (Clamp(speed, s_minRideAnimSpeed, s_maxRideAnimSpeed) - 4.0f) / 3.0f);
    Vector3 facing;
    GetUnitFacing(GetOwnerObject(), facing);
    float cosFacing = Dot(m_velocity, facing) / Length(m_velocity) / Length(facing);
    if (cosFacing <= 0.9f) {
        float angle = GetTurnAngle2D(m_velocity.x, m_velocity.z, facing.x, facing.z);
        float weight = 5.0f * ((0.9f - cosFacing) / 1.9f);
        weight = g_glMaxLeanWeight < weight ? g_glMaxLeanWeight : weight;
        if (angle < 0.0f) {
            m_anims[GL_ANIM_RIDE_LEFT].SetWeight(weight);
        } else {
            m_anims[GL_ANIM_RIDE_RIGHT].SetWeight(weight);
        }
        if (weight >= 1.0f) {
            isStraight = false;
        }
    }
    if (isStraight) {
        if (Dot(facing, m_velocity) < 0.0f) {
            m_anims[GL_ANIM_RIDE_BACK].SetWeight(1.0f);
        } else {
            m_anims[GL_ANIM_RIDE_FORWARD].SetWeight(1.0f);
        }
    }
}

static inline float SpeedOf(const Vector3& a_vector) {
    return Length(a_vector);
}

static inline float LengthOfRwV(const RwV3d& a_vector) {
    return sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
}

// SetPush with the handle passed by value
static inline void SetPushFrom(IThink_GL_Player* a_rider, int a_type, GameObjectHandle a_source,
                               const IThink_GL_PlayerPush* a_otherPush, float a_speed, float a_otherSpeed) {
    a_rider->SetPush(a_type, &a_source, a_otherPush, a_speed, a_otherSpeed);
}

static inline void NormalizeNonZero(Vector3& a_vector) {
    if (!IsZero(a_vector)) {
        Normalize(a_vector);
    }
}

// 0x801544D0
// Shares their speeds out along the line between them, and tells the scripts
void IThink_GL_Player::Bump(GameObject* a_other, const Vector3* a_position,
                            const Vector3* a_otherPosition) {
    if (a_other->m_collide != 0) {
        IThink_GL_Player* rider = static_cast<IThink_GL_Player*>(a_other->m_think);
        Vector3 oldVelocity = m_velocity;
        Vector3 otherOldVelocity = rider->m_velocity;
        Vector3 direction = m_velocity;
        Vector3 otherDirection = rider->m_velocity;
        NormalizeNonZero(direction);
        NormalizeNonZero(otherDirection);
        Vector3 axis = *a_otherPosition - *a_position;
        NormalizeNonZero(axis);
        float speed = SpeedOf(m_velocity);
        float otherSpeed = SpeedOf(rider->m_velocity);
        ShareBump(&axis, &direction, rider, speed);
        const Vector3& back = -axis;
        rider->ShareBump(&back, &otherDirection, this, otherSpeed);
        m_lastHit = rider->GetOwnerObject()->m_handle;
        rider->m_lastHit = GetOwnerObject()->m_handle;
        GL_CallScriptObjectFloat(GetOwnerObject(), "OnPlayerCollide", rider->GetOwnerObject(),
                                 sqrtf((oldVelocity - m_velocity).LengthSquared()));
        GL_CallScriptObjectFloat(rider->GetOwnerObject(), "OnPlayerCollide", GetOwnerObject(),
                                 sqrtf((otherOldVelocity - rider->m_velocity).LengthSquared()));
        IThink_GL_PlayerPush push = m_push;
        SetPushFrom(this, GL_PUSH_BUMP, a_other->m_handle, &rider->m_push, speed, otherSpeed);
        SetPushFrom(rider, GL_PUSH_BUMP, GetOwnerObject()->m_handle, &push, otherSpeed, speed);
        if (m_ramSoundDelay <= 0.0f) {
            float impact = LengthOfRwV(oldVelocity - m_velocity) + LengthOfRwV(otherOldVelocity - rider->m_velocity);
            if (impact >= m_soundRamMinImpactSpeed) {
                float volume = RemapClamped(impact, m_soundRamMinImpactSpeed, m_soundRamMaxImpactSpeed,
                                            m_soundRamMinVolume, m_soundRamMaxVolume);
                if (volume > 0.05f) {
                    SoundInstance* sound = GetOwnerObject()->GetOrCreateSound()
                                             ->Play(m_soundPrefix + "ram", false, 0.0f);
                    if (sound != 0) {
                        sound->SetVolume(volume);
                    }
                }
                rider->m_ramSoundDelay = 0.2f;
                m_ramSoundDelay = 0.2f;
            }
        }
    }
}

// 0x80155254
void IThink_GL_Player::ShareBump(const Vector3* a_axis, const Vector3* a_direction,
                                 IThink_GL_Player* a_other, float a_speed) {
    Vector3 push = *a_axis * Dot(*a_axis, *a_direction) * a_speed;
    a_other->ApplyImpulse(&push, GL_IMPULSE_RIDER, 0);
    const Vector3& back = -push;
    ApplyImpulse(&back, GL_IMPULSE_RIDER, 0);
}

static inline void SetLength(Vector3& a_vector, float a_length) {
    SetUnitLength(a_vector);
    a_vector *= a_length;
}

static inline float DotOf(Vector3 a_first, Vector3 a_second) {
    return a_first.x * a_second.x + a_first.y * a_second.y + a_first.z * a_second.z;
}

// 0x8015531C
// Capped at 15, and at the top speed for steering. The hook ignores it.
void IThink_GL_Player::ApplyImpulse(const Vector3* a_impulse, int a_type, GameObject* a_source) {
    if (m_hook.m_value != 0) {
        return;
    }
    float oldSpeed = SpeedOf(m_velocity);
    Vector3 next;
    if (a_type == GL_IMPULSE_BRAKE && (next = m_velocity + *a_impulse, DotOf(next, m_velocity) < 0.0f)) {
        m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    } else {
        m_velocity += *a_impulse;
    }
    if (SpeedOf(m_velocity) > 15.0f) {
        SetLength(m_velocity, 15.0f);
    } else if (SpeedOf(m_velocity) > m_topSpeed && a_type == GL_IMPULSE_STEER) {
        float limit = oldSpeed > m_topSpeed ? oldSpeed : m_topSpeed;
        SetLength(m_velocity, limit);
    }
    switch (a_type) {
    case GL_IMPULSE_PINBALL:
    case GL_IMPULSE_RIDER: {
        float speed = LengthOfRwV(m_velocity);
        float ratio = speed / LengthOfRwV(*a_impulse);
        float share = g_glMaxImpulseShare < ratio ? g_glMaxImpulseShare : ratio;
        float scale = g_glMinBumpScale > 1.0f - share ? g_glMinBumpScale : 1.0f - share;
        // The impulse along the floor, less the share already in the velocity (z is read first)
        float impulseZ = a_impulse->z;
        float impulseX = a_impulse->x;
        impulseZ *= scale;
        impulseX *= scale;
        GL_FloorVector bump(impulseX, impulseZ);
        PlayBump(&bump);
        if (a_type == GL_IMPULSE_PINBALL) {
            SetPushVelocity();
            StopCharging(false);
            ReactToPinball(a_source);
        }
        break;
    }
    case GL_IMPULSE_BRAKE:
    case GL_IMPULSE_STEER:
        TryClearPush(a_impulse);
        break;
    }
    if (a_type != GL_IMPULSE_BRAKE && fn_80155CEC()) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
        if (mover != 0) {
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            mover->AddScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_UNSCALED);
            mover->SetTarget(&m_heading);
        }
    }
}

// 0x80155CEC
// Always true
bool IThink_GL_Player::fn_80155CEC() const {
    return true;
}

// 0x80155CF4
void IThink_GL_Player::StopCharging(bool a_isReset) {
    if (a_isReset) {
        m_isCharging = false;
        m_chargeTime = 0.0f;
        m_isChargeInterrupted = false;
        CallOnLauncherChargeEnd();
        return;
    }
    if (m_isCharging) {
        m_isChargeInterrupted = true;
    }
}

static inline bool IsBrakeHeld(Gamepad* a_pad) {
    bool isHeld = a_pad->IsHeld(GL_ACTION_BRAKE);
    if (!isHeld) {
        isHeld = a_pad->IsHeld(GL_ACTION_BRAKE_ALT);
    }
    return isHeld;
}

static inline void ApplySteering(IThink_GL_Player* a_rider, Vector3 a_impulse) {
    a_rider->ApplyImpulse(&a_impulse, GL_IMPULSE_STEER, 0);
}

static inline Camera* GetViewCamera(int a_view) {
    Viewport* view = ViewportAt(a_view);
    return view != 0 ? view->GetCamera() : 0;
}

static inline void SetNormalized(Vector3& a_out, const Vector3& a_vector) {
    a_out = a_vector;
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_out.x = a_out.y = a_out.z = 0.0f;
    } else {
        a_out *= 1.0f / length;
    }
}

// 0x80155D48
// Steers as the camera sees it, charges goo and brakes
void IThink_GL_Player::ReadPad(float a_dt) {
    Camera* camera = GetViewCamera(m_viewIndex);
    Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
    if (pad != 0) {
        float stickX = pad->GetAxis(0) / 127.0f;
        float stickY = pad->GetAxis(1) / 127.0f;
        if (camera != 0) {
            RwMatrixTag* matrix = RwFrameGetLTM(camera->m_frame);
            Vector3 direction(0.0f, 0.0f, 0.0f);
            Vector3 forward(matrix->at);
            Vector3 right(matrix->right);
            Vector3 flat;
            Vector3 unit;
            flat = forward;
            flat.y = 0.0f;
            SetNormalized(unit, flat);
            unit *= -stickY;
            direction += unit;
            flat = right;
            flat.y = 0.0f;
            SetNormalized(unit, flat);
            unit *= -stickX;
            direction += unit;
            Normalize(direction);
            m_padVelocity = direction * 1.0f * GetAcceleration();
            m_heading = direction;
            ApplySteering(this, m_padVelocity * a_dt);
        }
        bool isChargeHeld = (pad->m_buttons & (1 << MappedButton(pad, GL_ACTION_CHARGE))) != 0;
        bool isBrakeHeld = IsBrakeHeld(pad);
        UpdateCharge(isChargeHeld, a_dt);
        m_isFireHeld = isChargeHeld;
        if (isBrakeHeld) {
            Brake(a_dt);
        }
    }
}

// 0x80156384
// The faster it is, the less grip the brake has
void IThink_GL_Player::Brake(float a_dt) {
    float speed = sqrtf(m_velocity.LengthSquared());
    float grip = 1.0f;
    float excess = speed - 4.0f;
    if (excess > 4.0f) {
        grip = 1.0f - (float)log10(1.0f + 10.0f * excess / 14.0f);
    }
    if (grip > 0.0f) {
        float strength = 100.0f * grip;
        Vector3 direction = -m_velocity;
        Normalize(direction);
        direction *= strength * a_dt;
        ApplyImpulse(&direction, GL_IMPULSE_BRAKE, 0);
    }
}

// 0x801566A0
bool IThink_GL_Player::UpdateCharge(bool a_isHeld, float a_dt) {
    bool isThrown = false;
    bool canCharge = a_isHeld;
    if (a_isHeld && m_fireTimeAutoRelease >= 0.0f && m_chargeTime > m_fireTimeAutoRelease) {
        canCharge = false;
    }
    bool isCharging = false;
    if (canCharge && !m_isChargeInterrupted) {
        isCharging = true;
        m_isCharging = true;
        m_chargeTime += a_dt;
    } else if (m_isCharging && !m_isChargeInterrupted) {
        isThrown = true;
        ThrowGoo(GetCharge());
        m_isCharging = false;
    }
    if (isCharging) {
        m_isChargeStarted = true;
        float fraction = GetCharge();
        GL_CallScriptFloat(GetOwnerObject(), "OnLauncherCharging", fraction);
        if (m_chargeSound == 0 && m_gooChargeSoundName != 0) {
            m_chargeSound = GetOwnerObject()->GetOrCreateSound()->Play(String(m_gooChargeSoundName), false,
                                                                       0.0f);
            if (m_chargeSound != 0) {
                m_chargeSound->SetCallback(ClearSoundCallback, &m_chargeSound);
            }
        }
        if (m_chargeSound != 0) {
            float charge = GetCharge();
            m_chargeSound->SetPitch(charge * (m_fireWindupPitchMax - m_fireWindupPitchMin) + m_fireWindupPitchMin);
        }
    } else {
        CallOnLauncherChargeEnd();
    }
    if (!a_isHeld) {
        m_chargeTime = 0.0f;
        m_isChargeInterrupted = false;
        m_isCharging = false;
    }
    return isThrown;
}

// 0x80156874
void IThink_GL_Player::CallOnLauncherChargeEnd() {
    if (m_isChargeStarted) {
        ReleaseSound(m_chargeSound);
        CallScriptFunction(GetOwnerObject(), "OnLauncherChargeEnd");
    }
    m_isChargeStarted = false;
}

// 0x801568F4
float IThink_GL_Player::GetCharge() const {
    return Clamp(m_chargeTime / m_fireTimeMax, g_glMinCharge, g_glMaxCharge);
}

// 0x80156920
// Pushed away from the stream, at least by its touch strength
void IThink_GL_Player::PushByGoo(IThink_GL_Stream* a_stream) {
    if (a_stream != 0) {
        GL_FloorVector origin;
        GL_FloorVector along;
        a_stream->GetFloorSegment(&origin, &along);
        Vector3 position = PositionOf(GetOwnerObject());
        GL_FloorVector normal(-along.z, along.x);
        float fraction;
        float sideFraction;
        if (IntersectLines2D(fraction, sideFraction, origin.x, origin.z, along.x, along.z, position.x, position.z,
                             normal.x, normal.z) != 2) {
            GL_FloorVector nearest;
            if (fraction >= 0.0f && fraction <= 1.0f) {
                nearest = origin + along * fraction;
            } else if (fraction <= 0.0f) {
                nearest = origin;
            } else {
                nearest = origin + along;
            }
            GL_FloorVector away(position.x - nearest.x, position.z - nearest.z);
            if (IsZeroOnFloor(away)) {
                away = normal;
            }
            NormalizeOnFloor(away);
            float speed = a_stream->GetBaseSpeed();
            NormalizeOnFloor(along);
            float approachSpeed = speed * (along.x * away.x + along.z * away.z);
            float strength = g_glMinGooSpeed > approachSpeed ? g_glMinGooSpeed : approachSpeed;
            strength += a_stream->m_touchPush;
            GL_FloorVector push = away * strength;
            SetFloorVelocity(&push);
        }
    }
}

// Greater with its numbers by value, which this code needs
static inline float MaxOf(float a_first, float a_second) {
    return a_first > a_second ? a_first : a_second;
}

// 0x80156D20
// Flung along the goo, turned aside by how far from its middle it was hit
void IThink_GL_Player::HitByGoo(IThink_GL_Stream* a_stream) {
    if (a_stream != 0) {
        GameObject* shooter = GL_GetObject(a_stream->m_rider);
        if (shooter != 0) {
            Vector3 position = PositionOf(GetOwnerObject());
            GL_FloorVector origin;
            GL_FloorVector along;
            a_stream->GetFloorSegment(&origin, &along);
            GL_FloorVector normal(along.z, -along.x);
            if (!IsZeroOnFloor(normal)) {
                NormalizeOnFloor(normal);
            }
            float fraction;
            float sideDistance;
            if (IntersectLines2D(fraction, sideDistance, origin.x, origin.z, along.x, along.z, position.x, position.z,
                                 normal.x,
                                 normal.z) != 2) {
                float hitFraction = Clamp(fraction, g_glMinHitAlong, g_glMaxHitAlong);
                float sideOffset = Clamp(sideDistance / a_stream->m_radius, g_glMinHitSide, g_glMaxHitSide);
                sideOffset *= 0.6f;
                float angle = (float)acos(sideOffset) - 1.5707964f;
                float sine = sinf(angle);
                float cosine = cosf(angle);
                GL_FloorVector direction(along.z * sine + along.x * cosine, along.z * cosine - along.x * sine);
                NormalizeOnFloor(direction);
                GL_FloorVector push = OnFloor(GL_GetRiderPart(shooter)->m_fireVelocity);
                push += a_stream->GetPush(hitFraction);
                float pushSpeed = FloorLength(push);
                float share = fabsf((direction.x * push.x + direction.z * push.z) / pushSpeed);
                a_stream->GetCurveValue(GL_STREAM_CURVE_HIT, false, share);
                share = MaxOf(share, a_stream->m_minHitFactor);
                direction *= share * pushSpeed;
                float speed = Length(m_velocity);
                float otherSpeed = Length(GL_GetRiderPart(shooter)->m_velocity);
                SetFloorVelocity(&direction);
                Vector3 contact(0.0f, 0.0f, 0.0f);
                a_stream->GetTipPosition(reinterpret_cast<Vector3Inline*>(&contact));
                GL_CallScriptObjectVectorThreeFloats(GetOwnerObject(), "OnGooCollide", shooter, contact, hitFraction,
                                                     FloorLength(direction),
                                                     a_stream->GetCharge());
                IThink_GL_Player* shooterPart = GL_GetRiderPart(shooter);
                SetPushFrom(this, GL_PUSH_GOO, shooter->m_handle, &shooterPart->m_push, speed, otherSpeed);
                StopCharging(false);
                m_lastGooHitTime = m_time;
            }
        }
    }
}

// 0x80157620
void IThink_GL_Player::ClearPush() {
    m_pushTime = 0.0f;
    m_push.m_velocity = g_origin;
    m_push.m_counter = g_origin;
    if (m_push.m_source.m_value != 0) {
        //! @bug: the player script defines .OnRingOutCollisionObjectChanged on the rider's object, but
        //! this calls a global function, so it never runs and its .SetBumped(false) never happens.
#if FIX_BUGS
        CallScriptFunction(GetOwnerObject(), "OnRingOutCollisionObjectChanged");
#else
        GL_CallGlobalScript("OnRingOutCollisionObjectChanged");
#endif
    }
    m_push.m_source.m_value = 0;
    m_push.m_type = GL_PUSH_NONE;
    m_push.m_order = 0;
    m_push.m_isPassedOn = false;
}

// 0x801576B4
// The type is the script's: 0 undefined, 1 bumped by a player, 2 squirted
void IThink_GL_Player::ReactToPinball(GameObject* a_pinball) {
    GameObject* source = 0;
    if (m_push.m_type != GL_PUSH_NONE) {
        source = GL_GetObject(m_push.m_source);
    }
    int type = 0;
    switch (m_push.m_type) {
    case GL_PUSH_NONE:
    default:
        type = 0;
        break;
    case GL_PUSH_BUMP:
        type = source != 0;
        break;
    case GL_PUSH_GOO:
        type = source != 0 ? 2 : 0;
        break;
    }
    if (a_pinball != 0) {
        if (source != 0) {
            GL_CallScriptIntTwoObjects(GetOwnerObject(), "OnPinballReact", type, a_pinball, source);
        } else {
            GL_CallScriptIntObject(GetOwnerObject(), "OnPinballReact", type, a_pinball);
        }
    }
}

// 0x801577D8
void IThink_GL_Player::SetPushVelocity() {
    m_push.m_velocity = m_velocity;
    m_push.m_counter = Vector3(0.0f, 0.0f, 0.0f);
}

// 0x80157804
// Keeps the better of its own push and the one the other rider had
void IThink_GL_Player::SetPush(int a_type, const GameObjectHandle* a_source,
                               const IThink_GL_PlayerPush* a_otherPush, float a_speed, float a_otherSpeed) {
    if (a_type == GL_PUSH_NONE) {
        ClearPush();
        return;
    }
    bool isSourceKept = false;
    if (a_type == GL_PUSH_BUMP) {
        bool isOwn = false;
        if (a_otherPush->m_source == GetOwnerObject()->m_handle) {
            isOwn = true;
        }
        if (!isOwn) {
            if (a_otherPush->m_type == GL_PUSH_GOO) {
                if (m_push.m_type != GL_PUSH_GOO) {
                    CopyPush(a_otherPush);
                    return;
                }
                if (m_push.m_order < a_otherPush->m_order) {
                    CopyPush(a_otherPush);
                    return;
                }
            } else if (a_otherPush->m_type == GL_PUSH_BUMP) {
                if (m_push.m_type == GL_PUSH_NONE) {
                    CopyPush(a_otherPush);
                    return;
                }
                if (m_push.m_type == GL_PUSH_BUMP) {
                    if (a_speed < a_otherSpeed) {
                        CopyPush(a_otherPush);
                        return;
                    }
                    isSourceKept = true;
                }
            }
        }
        if (m_push.m_type == GL_PUSH_GOO) {
            isSourceKept = true;
        }
    }
    m_pushTime = 0.0f;
    m_push.m_velocity = m_velocity;
    m_push.m_counter = Vector3(0.0f, 0.0f, 0.0f);
    if (!isSourceKept) {
        m_push.m_isPassedOn = false;
        m_push.m_order = g_glPushCount++;
        if (!(m_push.m_source == *a_source)) {
            //! @bug: never runs, as in ClearPush()
#if FIX_BUGS
            CallScriptFunction(GetOwnerObject(), "OnRingOutCollisionObjectChanged");
#else
            GL_CallGlobalScript("OnRingOutCollisionObjectChanged");
#endif
        }
        m_push.m_source = *a_source;
        m_push.m_type = a_type;
    }
}

// 0x80157998
void IThink_GL_Player::CopyPush(const IThink_GL_PlayerPush* a_push) {
    if (a_push->m_source.m_value != 0) {
        m_pushTime = 0.0f;
        m_push.m_velocity = m_velocity;
        if (!(m_push.m_source == a_push->m_source)) {
            //! @bug: never runs, as in ClearPush()
#if FIX_BUGS
            CallScriptFunction(GetOwnerObject(), "OnRingOutCollisionObjectChanged");
#else
            GL_CallGlobalScript("OnRingOutCollisionObjectChanged");
#endif
        }
        m_push.m_source = a_push->m_source;
        m_push.m_type = a_push->m_type;
        m_push.m_counter = Vector3(0.0f, 0.0f, 0.0f);
        m_push.m_order = a_push->m_order;
        m_push.m_isPassedOn = true;
    }
}

// 0x80157A44
bool IThink_GL_Player::IsPastEdge(float* a_keepTime) {
    Vector3 position = PositionOf(GetOwnerObject());
    if (GetManager()->IsInArena(&position)) {
        return false;
    }
    if (IsOutsideArena()) {
        if (a_keepTime != 0) {
            *a_keepTime = 3.0f;
        }
    } else if (a_keepTime != 0) {
        *a_keepTime = 0.25f;
    }
    return true;
}

// 0x80157B44
void IThink_GL_Player::TryClearPush(const Vector3* a_impulse) {
    if (m_push.m_type != GL_PUSH_NONE && HasLeftPush(a_impulse)) {
        float keepTime = 0.0f;
        if (IsPastEdge(&keepTime)) {
            if (m_pushTime >= keepTime) {
                ClearPush();
            }
        } else {
            ClearPush();
        }
    }
}

static inline float CosBetween(const Vector3& a_first, const Vector3& a_second) {
    return Dot(a_first, a_second) / Length(a_first) / Length(a_second);
}

// 0x80157BC8
// True once it moves, fast enough, another way than it was pushed
bool IThink_GL_Player::HasLeftPush(const Vector3* a_impulse) {
    if (sqrtf(m_velocity.LengthSquared()) < 0.000001f) {
        return true;
    }
    if (fabsf(GetTurnAngle2D(m_push.m_velocity.x, m_push.m_velocity.z, m_velocity.x, m_velocity.z)) >= 0.7853982f) {
        if (sqrtf(m_velocity.LengthSquared()) > 1.5f) {
            return true;
        }
    }
    if (CosBetween(m_push.m_velocity, m_velocity) < -0.25f) {
        return true;
    }
    if (Dot(*a_impulse, m_push.m_velocity) < 0.0f) {
        m_push.m_counter += *a_impulse;
        if (GetPushCounter() < -1.35f) {
            return true;
        }
    }
    return false;
}

// 0x801580D0
float IThink_GL_Player::GetPushCounter() const {
    return Dot(m_push.m_counter, m_push.m_velocity) / m_push.m_velocity.LengthSquared();
}

// 0x80158108
void IThink_GL_Player::SetFloorVelocity(const GL_FloorVector* a_velocity) {
    m_velocity.x = a_velocity->x;
    m_velocity.z = a_velocity->z;
    PlayBump(a_velocity);
}

// 0x80158138
void IThink_GL_Player::PlayBump(const GL_FloorVector* a_velocity) {
    if (!(FloorLength(*a_velocity) < 0.3f)) {
        Vector3 facing = FacingOf(GetOwnerObject());
        Normalize(facing);
        float angle = GetTurnAngle2D(facing.x, facing.z, -a_velocity->x, -a_velocity->z);
        float ratio = sqrtf(a_velocity->LengthSquared()) / m_fullBumpSpeed;
        float weight = g_glMaxBumpStartWeight < ratio ? g_glMaxBumpStartWeight : ratio;
        if (fabsf(angle) < 0.7853982f) {
            StartBumpAnimation(GL_ANIM_BUMP_FORWARD, weight, FloorLength(*a_velocity));
        } else if (fabsf(angle) >= 2.3561945f) {
            StartBumpAnimation(GL_ANIM_BUMP_FORWARD, weight, FloorLength(*a_velocity));
        } else if (angle < 0.0f) {
            StartBumpAnimation(GL_ANIM_BUMP_RIGHT, weight, FloorLength(*a_velocity));
        } else {
            StartBumpAnimation(GL_ANIM_BUMP_LEFT, weight, FloorLength(*a_velocity));
        }
    }
}

// 0x801588C4
// A repeat of the playing one adds what's left of it
void IThink_GL_Player::StartBumpAnimation(int a_anim, float a_weight, float a_strength) {
    float duration = m_anims[a_anim].m_anim != 0 ? m_anims[a_anim].m_anim->m_duration : 0.0f;
    float phase = m_anims[a_anim].m_blend != 0 ? m_anims[a_anim].m_blend->GetPhase() : 0.0f;
    float weight = 0.0f;
    float strength = 0.0f;
    if (m_bump.m_anim == a_anim) {
        float fraction = phase / duration;
        weight = m_bump.m_weight * fraction;
        strength = m_bump.m_strength * fraction;
    } else {
        m_bump.m_anim = a_anim;
    }
    m_bump.m_weight = Clamp(weight + a_weight, g_glMinBumpWeight, g_glMaxBumpWeight);
    m_bump.m_strength = strength + a_strength;
    if (m_anims[a_anim].m_blend != 0) {
        m_anims[a_anim].m_blend->SetPhase(0.0f);
    }
}

// 0x8015899C
// Each is pushed back against its own velocity plus its goo
void IThink_GL_Player::CollideStreams(IThink_GL_Stream* a_stream, IThink_GL_Player* a_other,
                                      IThink_GL_Stream* a_otherStream, const Vector3Inline& a_contact,
                                      float a_fraction, float a_otherFraction) {
    if (a_stream == 0 || a_other == 0 || a_otherStream == 0) {
        return;
    }
    GL_FloorVector velocity = OnFloor(m_velocity) + a_stream->GetPush(a_fraction);
    GL_FloorVector otherVelocity = OnFloor(a_other->m_velocity) + a_otherStream->GetPush(a_otherFraction);
    float bounce = a_stream->m_bounce;
    const GL_FloorVector& push = -velocity * bounce;
    SetFloorVelocity(&push);
    float otherBounce = a_otherStream->m_bounce;
    const GL_FloorVector& otherPush = -otherVelocity * otherBounce;
    a_other->SetFloorVelocity(&otherPush);
    GameObject* owner = GetOwnerObject();
    GameObject* otherOwner = a_other->GetOwnerObject();
    float fraction = Clamp(a_fraction, g_glMinStreamFraction, g_glMaxStreamFraction);
    float otherFraction = Clamp(a_otherFraction, g_glMinOtherFraction, g_glMaxOtherFraction);
    GL_CallScriptObjectVectorTwoFloats(owner, "OnStreamStreamCollide", otherOwner,
                                       reinterpret_cast<const Vector3&>(a_contact), fraction, otherFraction);
    ClearPush();
    a_other->ClearPush();
}

// 0x80158B80
float IThink_GL_Player::GetDrag(float a_dt) const {
    return a_dt * (4.0f * m_drag);
}

// 0x80158B94
float IThink_GL_Player::GetAcceleration() {
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetOwnerObject()->m_move);
    return mover != 0 ? mover->GetAcceleration() : 0.0f;
}

// 0x80158BD8
void IThink_GL_Player::Invalidate(bool a_isToScript) {
    IScript* script = GetOwnerObject()->GetOrCreateScript();
    IThink_GL_Launcher* launcher = GetLauncher();
    if (script == 0 || launcher == 0) {
        return;
    }
    if (a_isToScript) {
        script->SetFloat(s_gooForceName, launcher->m_force);
        script->SetFloat(s_gooLengthName, launcher->m_length);
        script->SetInt(s_gooColourName, launcher->m_colour);
    } else {
        launcher->SetForce(true, script->GetFloat(s_gooForceName, 0.0f));
        launcher->m_length = script->GetFloat(s_gooLengthName, 0.0f);
        launcher->m_colour = script->GetInt(s_gooColourName, 0);
    }
}

// 0x80158D14
void IThink_GL_Player::FindFloorHeight(const Vector3* a_position) const {
    if (g_glFloorHeight == 3.4028235e38f) {
        World* world = GetOwnerObject()->m_world;
        if (world != 0) {
            CollisionWorld* collision = world->m_collisionWorld;
            Vector3 end = *a_position + Vector3(0.0f, -100.0f, 0.0f);
            CollisionHit hit;
            if (collision->CastSegment(a_position, &end, &hit, GROUP_OBJECT, 0)) {
                g_glFloorHeight = hit.m_point.y;
            }
        }
    }
}

// 0x80158DA4
int IThink_GL_Player::SetProperty(const char* a_name, const char* a_value) {
    return 0;
}

// 0x80158DAC
// GL_Invalidate(): reads the goo values back from the script. A leftover, no script calls it
static int gmfGL_Invalidate(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_GL_Player* rider = GetRiderPartOf(object);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    rider->Invalidate(false);
    return GM_OK;
}

// 0x80158F14
// GL_GetGooStream(): the stream's object
static int gmfGL_GetGooStream(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_GL_Player* rider = GetThisRider(a_thread);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    if (rider->GetLauncher() != 0) {
        IThink_GL_Stream* stream = rider->GetLauncher()->GetStream();
        if (stream != 0) {
            a_thread->PushUser(stream->IComponent::m_owner->GetOrCreateScript()->GetUserObject());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801590B4
// GL_RequestLinePickup(): asks the manager for a hook; returns whether one comes
static int gmfGL_RequestLinePickup(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    bool isComing;
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_GL_Player* rider = GetRiderPartOf(object);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    IThink_GL_Manager* manager = rider->GetManager();
    if (manager != 0) {
        if (rider->m_state != GL_RIDER_RINGOUT) {
            isComing = manager->RequestLinePickup(rider->GetOwnerObject()->m_handle);
            if (isComing) {
                rider->SetState(GL_RIDER_RINGOUT, false);
            }
        } else {
            isComing = true;
        }
    } else {
        isComing = false;
    }
    a_thread->PushInt(isComing);
    return GM_OK;
}

// 0x8015924C
static int gmfGL_GetVelocity(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_GL_Player* rider = GetThisRider(a_thread);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    gmVector3_Push(a_thread, &rider->m_velocity.x);
    return GM_OK;
}

// 0x80159304
// GL_ApplyPinballImpulse(impulse, pinball)
static int gmfGL_ApplyPinballImpulse(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_GL_Player* rider = GetThisRider(a_thread);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    if (rider->m_isScripted) {
        return GM_OK;
    }
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, impulse, 0);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, pinball, 1);
    rider->ApplyImpulse(impulse, GL_IMPULSE_PINBALL, pinball);
    return GM_OK;
}

// 0x8015941C
// GL_GetRingOutCollisionObject(): what pushed it off
static int gmfGL_GetRingOutCollisionObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_GL_Player* rider = GetThisRider(a_thread);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    if (rider->m_push.m_type != GL_PUSH_NONE) {
        GameObject* source = GetObject(rider->m_push.m_source);
        if (source != 0 && source->m_script != 0) {
            a_thread->PushUser(source->m_script->GetUserObject());
            return GM_OK;
        }
    }
    return GM_OK;
}

// 0x80159568
static int gmfGL_ShouldRingOutAwardFullPoints(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_GL_Player* rider = GetThisRider(a_thread);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    switch (rider->m_push.m_type) {
    case GL_PUSH_BUMP:
        a_thread->PushInt(1);
        break;
    case GL_PUSH_GOO:
        a_thread->PushInt(rider->m_push.m_isPassedOn);
        break;
    case GL_PUSH_NONE:
    default:
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x801596A4
// GL_SetScriptedState(isScripted)
static int gmfGL_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_GL_Player* rider = GetThisRider(a_thread);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(scripted, 0);
    rider->SetScriptedState(scripted != 0);
    return GM_OK;
}

// 0x80159788
// GL_ReturnToStartPos(): returns the signal for when it is there
static int gmfGL_ReturnToStartPos(gmThread* a_thread) {
    IThink_GL_Player* rider = GetThisRider(a_thread);
    if (rider == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    GLPlayer* object = static_cast<GLPlayer*>(rider->GetOwnerObject());
    rider->m_isStopping = true;
    rider->m_walkTarget = object->m_startPosition;
    rider->m_isWalking = true;
    rider->m_walkDirection = object->m_startPosition - PositionOf(rider->GetOwnerObject());
    rider->m_walkDirection.y = 0.0f;
    rider->m_faceDirection = object->m_startFacing;
    rider->m_faceDirection.y = 0.0f;
    rider->m_doneSignal.Send("");
    a_thread->PushUser(rider->m_doneSignal.GetUserObject());
    return GM_OK;
}

// 0x80159914
void IThink_GL_Player::CallScriptFloat(const char* a_name, float a_value) {
    IScript* script = GetOwnerObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetOwnerObject();
            gmCallScript::AddParamFloat(a_value);
            gmCallScript::End();
        }
    }
}

// 0x80159B8C
void IThink_GL_Player::CallScript(const char* a_name) {
    IScript* script = GetOwnerObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetOwnerObject();
            gmCallScript::End();
        }
    }
}

gmFunctionEntry s_GL_PlayerLib[9] = {
    {"GL_RequestLinePickup", gmfGL_RequestLinePickup},
    {"GL_Invalidate", gmfGL_Invalidate},
    {"GL_GetGooStream", gmfGL_GetGooStream},
    {"GL_GetRingOutCollisionObject", gmfGL_GetRingOutCollisionObject},
    {"GL_ShouldRingOutAwardFullPoints", gmfGL_ShouldRingOutAwardFullPoints},
    {"GL_SetScriptedState", gmfGL_SetScriptedState},
    {"GL_ReturnToStartPos", gmfGL_ReturnToStartPos},
    {"GL_GetVelocity", gmfGL_GetVelocity},
    {"GL_ApplyPinballImpulse", gmfGL_ApplyPinballImpulse},
};

// 0x80159DBC
void BindGLPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_GL_PlayerLib, ARRAY_SIZE(s_GL_PlayerLib));
}

// 0x80159DEC
void IThink_GL_Player::StepComputer(float a_dt) {
    if (m_computer != 0) {
        m_computer->Update(a_dt);
        if (!m_isScripted) {
            m_heading = m_computer->m_heading;
            if (!IsZero(m_computer->m_wantedVelocity)) {
                Vector3 impulse = m_computer->m_wantedVelocity * a_dt;
                ApplyImpulse(&impulse, GL_IMPULSE_STEER, 0);
            }
            bool isChargeHeld = m_computer->m_wantsToCharge;
            if (m_computer->m_wantsToThrow) {
                if (!m_isCharging) {
                    isChargeHeld = true;
                } else {
                    isChargeHeld = false;
                }
            }
            if (isChargeHeld) {
                if (!m_isCharging && m_chargeTime > 0.0f) {
                    isChargeHeld = false;
                } else if (m_isChargeInterrupted) {
                    isChargeHeld = false;
                }
            }
            SetGooCharge(this, GetCharge());
            UpdateCharge(isChargeHeld, a_dt);
            if (m_computer->m_wantsToBrake) {
                Brake(a_dt);
            }
        }
    }
}

// 0x8015A048
GL_ComputerPlayer::~GL_ComputerPlayer() {
}
