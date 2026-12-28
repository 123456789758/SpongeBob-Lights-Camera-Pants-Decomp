// Jellyfish Jamboree: A player's think part: a character with a net on a pole that catches
// jellyfish and slings them into the extractor or at others, steered by a pad or by the computer,
// the power-ups nothing gives, and the functions its script calls.
// The file name is made up (the original's isn't known). The script parts of the gmf names are real;
// the other names are made up.
#include "engine/macros.h"
#include "engine/input/Gamepad.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayerScriptCalls.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJWhirlpool.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayer.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJExtractor.h"
#include "game/util/Geometry2D.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/system/SBLevel.h"
#include "game/system/CallScriptFunction.h"
#include "game/rendering/Viewport.h"
#include "game/system/SBZone.h"
#include "game/UnlockIds.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Whirlpool.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "engine/system/GameLoop.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <string.h>
#include <new>
#include "gmVector3Lib.h"

#pragma explicit_zero_data on

// The default constructor is inlined in this file (OrientedBoxTests.cpp has the copy that's linked)
inline Vector3::Vector3() {}

// The pad buttons, numbered as Gamepad::m_buttonMap takes them
enum {
    JJ_BUTTON_SWIPE = 0x4E,   // A
    JJ_BUTTON_SLING = 0x4F,   // B
    JJ_BUTTON_SLING_2 = 0x50  // X
};

// The pad's button for a_button, through its button map
static inline int MapButton(const Gamepad* a_pad, int a_button) {
    return a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
}
// Gamepad::IsHeld changes the code here
static inline bool IsButtonHeld(const Gamepad* a_pad, int a_button) {
    return (a_pad->m_buttons & (1 << MapButton(a_pad, a_button))) != 0;
}
// The think part of the thread's object (NULL if it isn't a player)
static inline IThink_JJ_Player* GetThisPlayer(gmThread* a_thread) {
    GameObject* const object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_JJ_PLAYER) {
        return 0;
    }
    return static_cast<IThink_JJ_Player*>(object->m_think);
}

// 0x80187194
IThink_JJ_Player::IThink_JJ_Player()
    : m_hasLastNetPosition(false), m_hasLastPosition(false), m_whirlpoolStunTimeMin(0.0f), m_whirlpoolStunTimeMax(0.0f),
        m_launchSpreadMultiplier(0.0f), m_netRadiusCatch(0.0f),
      m_maxExtendTime(0.0f), m_telescopicPoleMaxScanRange(0.0f), m_telescopicPoleExtensionExtraLength(0.0f), m_netBlockExtrusionZAxis(0.0f), m_minNetSlingReleaseTime(0.0f), m_slingshotForceMultiplier(0.0f),
      m_botSwipeRateDelayMin(0.0f), m_botSwipeRateDelayMax(0.0f), m_lowerBotSpeedMultiplier(0.0f), m_animExtensionBegin(0.0f), m_animExtensionEnd(0.0f), m_acceptableReturnRangeXMin(0.0f),
      m_acceptableReturnRangeXMax(0.0f) {
    m_state = JJ_PLAYER_PLAYING;
    m_isTelescopicSwipe = false;
    m_netAction = JJ_NET_NONE;
    m_netActionTime = 0.0f;
    m_isReleasePending = false;
    m_isNetCatching = false;
    m_hasReached = false;
    m_isSwipeAtReach = false;
    m_isAnimStarted = false;
    m_extractor.m_value = 0;
    m_powerupTime = 0.0f;
    m_powerup = JJ_POWERUP_NONE;
    m_bot = 0;
    m_lastMove.x = 0.0f;
    m_lastMove.y = 0.0f;
    m_lastMove.z = 0.0f;
    m_swipeDelay = 0.0f;
    m_stunTime = 0.0f;
    m_stunDuration = 0.0f;
    m_freezePhase = 0.0f;
    m_hasFreezePhase = false;
    for (int i = 0; i < ARRAY_SIZE(m_aimHistory); i++) {
        m_aimHistory[i] = Vector3(0.0f, 0.0f, 0.0f);
    }
    m_aimIndex = 0;
}

// 0x80187328
IThink_JJ_Player::~IThink_JJ_Player() {
    if (m_bot != 0) {
        m_bot->~JJBot();
        MemFree(m_bot);
    }
}

// 0x801873F8
IThink_JJ_Player* CreateIThink_JJ_Player(GameObject* a_object, IThinkPlayerData* a_data) {
    IThink_JJ_Player* part = (IThink_JJ_Player*)MemAlloc(sizeof(IThink_JJ_Player), 0);
    new (part) IThink_JJ_Player;
    part->SetOwner(a_object);
    part->SetUp(a_data, true);
    memset(&part->m_botState, 0, sizeof(part->m_botState));
    part->m_botState.m_steersAroundWalls = true;
    part->m_botState.m_startDelay = 0.0f;
    if (a_object->m_move != 0 && a_object->m_move->GetType() == 3) {
        a_object->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    BindJJPlayerLib(g_scriptMachine);
    return part;
}

// 0x801874DC
void IThink_JJ_Player::Release() {
    this->~IThink_JJ_Player();
    MemFree(this);
}

// 0x80187520
bool IThink_JJ_Player::Activate() {
    bool activated = IThinkPlayer::Activate();
    SetState(m_state, true);
    return activated;
}

// 0x8018756C
void IThink_JJ_Player::ReadProperties() {
    if (!IsPadControlled()) {
        m_bot = (JJBot*)MemAlloc(sizeof(JJBot), 0);
        new (m_bot) JJBot;
        GameObjectHandle handle = IComponent::m_owner->m_handle;
        m_bot->SetPlayer(&handle);
        m_bot->Start();
    }
    m_whirlpoolStunTimeMin = GetScriptFloat(IComponent::m_owner, "m_whirlpoolStunTimeMin", 0.0f);
    m_whirlpoolStunTimeMax = GetScriptFloat(IComponent::m_owner, "m_whirlpoolStunTimeMax", 1.0f);
    m_launchSpreadMultiplier = GetScriptFloat(IComponent::m_owner, "m_launchSpreadMultiplier", 1.2f);
    m_netRadiusCatch = GetScriptFloat(IComponent::m_owner, "m_netRadiusCatch", 0.4f);
    m_maxExtendTime = GetScriptFloat(IComponent::m_owner, "m_maxExtendTime", 2.0f);
    m_telescopicPoleMaxScanRange = GetScriptFloat(IComponent::m_owner, "m_telescopicPoleMaxScanRange", 50.0f);
    m_telescopicPoleExtensionExtraLength =
        GetScriptFloat(IComponent::m_owner, "m_telescopicPoleExtensionExtraLength", 0.0f);
    m_netBlockExtrusionZAxis = GetScriptFloat(IComponent::m_owner, "m_netBlockExtrusionZAxis", 0.4f);
    m_minNetSlingReleaseTime = GetScriptFloat(IComponent::m_owner, "m_minNetSlingReleaseTime", 0.45f);
    m_slingshotForceMultiplier = GetScriptFloat(IComponent::m_owner, "m_slingshotForceMultiplier", 4.0f);
    m_botSwipeRateDelayMin = GetScriptFloat(IComponent::m_owner, "m_botSwipeRateDelayMin", 0.25f);
    m_botSwipeRateDelayMax = GetScriptFloat(IComponent::m_owner, "m_botSwipeRateDelayMax", 1.0f);
    m_lowerBotSpeedMultiplier = GetScriptFloat(IComponent::m_owner, "m_lowerBotSpeedMultiplier", 0.5f);
    m_animExtensionBegin = GetScriptFloat(IComponent::m_owner, "m_animExtensionBegin", 0.45f);
    m_animExtensionEnd = GetScriptFloat(IComponent::m_owner, "m_animExtensionEnd", 0.45f);
    m_maxExtendTime = GetScriptFloat(IComponent::m_owner, "m_maxExtendTime", 2.0f);
    m_acceptableReturnRangeXMin = GetScriptFloat(IComponent::m_owner, "m_acceptableReturnRangeXMin", -4.8f);
    m_acceptableReturnRangeXMax = GetScriptFloat(IComponent::m_owner, "m_acceptableReturnRangeXMax", 4.6f);
}

// 0x8018782C
void IThink_JJ_Player::FindFreezeEvent() {
    if (!m_hasFreezePhase && IsSetReady(m_animController)) {
        reinterpret_cast<AnimEventLookup*>(&m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG])
            ->FindEventTime("freeze_here", &m_freezePhase);
        m_freezePhase /= m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_anim != 0
                             ? m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_anim->m_duration
                             : 0.0f;
        m_hasFreezePhase = true;
    }
}

// 0x801878E4
void IThink_JJ_Player::Deactivate() {
    IThinkPlayer::Deactivate();
}

// 0x80187904
void IThink_JJ_Player::NameAnimations() {
    m_anims[JJ_PLAYER_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[JJ_PLAYER_ANIM_IDLE].m_name = "Idle";
    m_anims[JJ_PLAYER_ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[JJ_PLAYER_ANIM_WALK].m_name = "Walk";
    m_anims[JJ_PLAYER_ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[JJ_PLAYER_ANIM_RUN].m_name = "Run";
    m_anims[JJ_PLAYER_ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[JJ_PLAYER_ANIM_TURN].m_name = "Turn";
    m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_name = "NetSwipe";
    m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_blendInTime = 0.0f;
    m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_blendOutTime = 0.2f;
    m_anims[JJ_PLAYER_ANIM_SLING_IDLE].m_flags = ANIM_CYCLE;
    m_anims[JJ_PLAYER_ANIM_SLING_IDLE].m_name = "SlingIdle";
    m_anims[JJ_PLAYER_ANIM_SLING_PULL].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[JJ_PLAYER_ANIM_SLING_PULL].m_name = "SlingPull";
    m_anims[JJ_PLAYER_ANIM_SLING_PULL].m_blendInTime = 0.15f;
    m_anims[JJ_PLAYER_ANIM_SLING_PULL].m_blendOutTime = 0.1f;
    m_anims[JJ_PLAYER_ANIM_SLING_SHOT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[JJ_PLAYER_ANIM_SLING_SHOT].m_name = "SlingShot";
    m_anims[JJ_PLAYER_ANIM_SLING_SHOT].m_blendInTime = 0.15f;
    m_anims[JJ_PLAYER_ANIM_SLING_SHOT].m_blendOutTime = 0.15f;
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_name = "WhirlpoolFlung";
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_blendInTime = 0.1f;
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_blendOutTime = 0.15f;
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_IDLE].m_flags = ANIM_CYCLE;
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_IDLE].m_name = "WhirlpoolIdle";
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_IDLE].m_blendInTime = 0.2f;
    m_anims[JJ_PLAYER_ANIM_ZAPPED].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[JJ_PLAYER_ANIM_ZAPPED].m_name = "Zapped";
    m_anims[JJ_PLAYER_ANIM_ZAPPED].m_blendInTime = 0.05f;
    m_anims[JJ_PLAYER_ANIM_ZAPPED].m_blendOutTime = 0.05f;
    m_anims[JJ_PLAYER_ANIM_DANCE].m_flags = ANIM_CYCLE;
    m_anims[JJ_PLAYER_ANIM_DANCE].m_name = "Dance";
    m_anims[JJ_PLAYER_ANIM_DANCE].m_blendInTime = 0.2f;
}

// 0x80187AD4
void IThink_JJ_Player::SetState(int a_state, bool a_force) {
    if (a_force || a_state != m_state) {
        switch (m_state) {
        case JJ_PLAYER_SCRIPTED: {
            IMoveBiPed* mover =
                static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(0.0f);
            mover->SetFlags(0);
            break;
        }
        case JJ_PLAYER_ZAPPED:
            break;
        }
        switch (a_state) {
        case JJ_PLAYER_SCRIPTED: {
            IMoveBiPed* mover =
                static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(
                m_anims[JJ_PLAYER_ANIM_RUN].m_anim != 0 ? m_anims[JJ_PLAYER_ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
            mover->SetFlags(0);
            break;
        }
        }
        m_state = a_state;
    }
}

// 0x80187C08
void IThink_JJ_Player::Update(float a_dt) {
    JJPlayerObject()->m_hasMovedBones = false;
    if (m_powerup != JJ_POWERUP_NONE && m_powerupTime > 0.0f) {
        m_powerupTime -= a_dt;
        if (m_powerupTime <= 0.0f) {
            SetPowerup(JJ_POWERUP_NONE, 0.0f);
        }
    }
    if (m_swipeDelay > 0.0f) {
        m_swipeDelay -= a_dt;
    }
    if (m_extractor.m_value != 0) {
        switch (m_state) {
        case JJ_PLAYER_PLAYING:
        default:
            UpdateControls(a_dt);
            StepNetAction(a_dt);
            break;
        case JJ_PLAYER_RETURNING:
            if (!CanUnload(0)) {
                SetState(JJ_PLAYER_PLAYING, false);
            }
            break;
        case JJ_PLAYER_SCRIPTED:
            StepScripted(a_dt);
            break;
        case JJ_PLAYER_ZAPPED:
            break;
        }
    }
    if (IComponent::m_owner != 0) {
        IAnimate* animate = IComponent::m_owner->m_animate;
        IMoveBiPed* mover =
            static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
        m_animController.BeginUpdate(animate);
        UpdateAnimations(a_dt, mover, animate);
        m_animController.EndUpdate();
    }
    Vector3 position = PositionOf(IComponent::m_owner);
    if (m_hasLastPosition) {
        m_lastMove = position - m_lastPosition;
    } else {
        m_lastMove = Vector3(0.0f, 0.0f, 0.0f);
    }
    m_lastPosition = position;
    m_hasLastPosition = true;
    UpdateEffects(a_dt);
}

// 0x80187E68
void IThink_JJ_Player::SteerFromPad(Camera* a_camera, Gamepad* a_pad,
                                    IMoveBiPed* a_mover) {
    float stickX = a_pad->GetAxis(0) / 127.0f;
    float stickY = a_pad->GetAxis(1) / 127.0f;
    a_mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    RwMatrixTag* cameraMatrix = RwFrameGetLTM(a_camera->m_frame);
    Vector3 at(cameraMatrix->at);
    Vector3 right(cameraMatrix->right);
    Vector3 direction(0.0f, 0.0f, 0.0f);
    Vector3 flat;
    flat = at;
    flat.y = 0.0f;
    Normalize(flat);
    flat *= -stickY;
    direction += flat;
    flat = right;
    flat.y = 0.0f;
    Normalize(flat);
    flat *= -stickX;
    direction += flat;
    direction *= m_topSpeed;
    float playSpeed = m_animController.m_playSpeed;
    float speed = playSpeed * sqrtf(direction.LengthSquared());
    float maxSpeed = m_topSpeed * playSpeed;
    if (speed > maxSpeed) {
        speed = maxSpeed;
    }
    if (speed < m_topSpeed / 10.0f) {
        speed = 0.0f;
    }
    Normalize(direction);
    speed = LerpBySkill(speed, 0.8f * speed);
    a_mover->SetTopSpeed(speed);
    if (speed > 0.000001f) {
        bool turn = true;
        if (m_netAction == JJ_NET_SLING_PULL) {
            turn = false;
            SmoothAim(&direction);
        }
        a_mover->SetTarget(&direction);
        a_mover->AddScriptFlags(MOVE_OPT_DIRECTION);
        if (turn) {
            a_mover->SetFlags(MOVE_STATE_TO_TARGET);
        } else {
            a_mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        }
    } else {
        a_mover->SetFlags(0);
    }
}

// 0x80188550
void IThink_JJ_Player::SmoothAim(Vector3* a_direction) {
    bool isNewDirection = false;
    Vector3 sum;
    sum.x = sum.y = sum.z = 0.0f;
    for (int i = 0; i < ARRAY_SIZE(m_aimHistory); i++) {
        const Vector3& previous = m_aimHistory[i];
        if (!IsZero(previous) && Dot(previous, *a_direction) < 0.9f) {
            isNewDirection = true;
            break;
        }
        sum += previous;
    }
    if (isNewDirection) {
        m_aimHistory[0] = *a_direction;
        for (int i = 1; i < ARRAY_SIZE(m_aimHistory); i++) {
            m_aimHistory[i] = Vector3(0.0f, 0.0f, 0.0f);
        }
    } else {
        m_aimHistory[m_aimIndex++] = *a_direction;
        if (m_aimIndex >= ARRAY_SIZE(m_aimHistory)) {
            m_aimIndex = 0;
        }
        *a_direction = sum + *a_direction;
        Normalize(*a_direction);
    }
}

static inline bool IsSlingHeld(Gamepad* a_pad) {
    bool held;
    if (!(held = IsButtonHeld(a_pad, JJ_BUTTON_SLING))) {
        held = IsButtonHeld(a_pad, JJ_BUTTON_SLING_2);
    }
    return held;
}

// 0x80188800
void IThink_JJ_Player::UpdateControls(float a_dt) {
    IMoveBiPed* mover =
        static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
    if (m_padIndex >= 0) {
        ViewportManager* viewports = g_viewportManager;
        Viewport* viewport = viewports->GetViewport(m_viewIndex);
        Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        bool isFree = pad != 0 && !IsBusy();
        if (isFree) {
            if (camera != 0) {
                SteerFromPad(camera, pad, mover);
                if (pad->JustPressed(JJ_BUTTON_SWIPE) && !m_whirlpool.HasOccupant()) {
                    StartNetAction(0);
                }
                bool isSlingHeld = IsSlingHeld(pad);
                if (m_isReleasePending) {
                    ReleaseSling();
                } else if (isSlingHeld && !m_whirlpool.HasOccupant()) {
                    bool isPulling = true;
                    if (m_netAction == JJ_NET_SLING_PULL && m_maxExtendTime >= 0.0f
                        && m_netActionTime >= m_maxExtendTime) {
                        isPulling = false;
                        ReleaseSling();
                    }
                    if (isPulling) {
                        StartNetAction(1);
                    }
                } else if (!isSlingHeld) {
                    ReleaseSling();
                }
            }
        } else {
            mover->SetFlags(0);
        }
    } else {
        if (m_botState.m_startDelay <= 0.0f) {
            if (m_bot != 0) {
                if (m_botState.m_steersAroundWalls) {
                    RestoreTarget(mover);
                }
                UpdateBot(a_dt);
                if (m_botState.m_steersAroundWalls) {
                    SteerAroundWalls(mover, true, a_dt);
                }
            }
        } else {
            m_botState.m_startDelay -= a_dt;
        }
    }
}

// 0x80188AF4
bool IThink_JJ_Player::HasJellyfish() {
    return m_netJellyfish.m_size != 0;
}

// 0x80188B08
void IThink_JJ_Player::ReleaseAllJellyfish() {
    while (CanUnload(0)) {
        Vector3 position = PositionOf(IComponent::m_owner);
        const Vector3& netPosition = GetNetPosition();
        const Vector3& direction = netPosition - position;
        ReleaseJellyfish(&direction);
    }
}

// 0x80188BC8
GameObject* IThink_JJ_Player::ReleaseJellyfish(const Vector3* a_direction) {
    return m_netJellyfish.m_size != 0 ? ReleaseLastJellyfish(&m_netJellyfish, a_direction) : 0;
}

// Stripped from the game by the linker; its string comes before ReleaseLastJellyfish's in the pool
void IThink_JJ_Player::OnExtractorReturn() {
    CallScriptFunction(IComponent::GetOwner(), "OnExtractorReturn");
}

// Takes the last one off a_list
static inline GameObjectHandle PopBack(Array<GameObjectHandle>* a_list) {
    GameObjectHandle handle = a_list->m_data[a_list->m_size - 1];
    a_list->m_size--;
    return handle;
}

// 0x80188C04
GameObject* IThink_JJ_Player::ReleaseLastJellyfish(Array<GameObjectHandle>* a_jellyfish,
                                                   const Vector3* a_direction) {
    if (a_jellyfish->m_size == 0) {
        return 0;
    }
    GameObject* jellyfish = JJ_LookUp(PopBack(a_jellyfish));
    if (jellyfish != 0) {
        JJ_GetJellyfishThink(jellyfish)->SetNetted(GetJJPlayer(), false);
        JJ_GetJellyfishThink(jellyfish)->PlaceAt(GetNetPosition(), *a_direction);
        JJ_CallScriptWithTwoVectors(IComponent::GetOwner(), "OnJellyfishReleased", GetNetPosition(), *a_direction);
        return jellyfish;
    }
    return 0;
}

// 0x80188D4C
bool IThink_JJ_Player::TrackWhirlpool(GameObject* a_whirlpool, bool a_isInside, float a_dt) {
    if (IsUsingNet()) {
        return false;
    }
    bool tracked = m_whirlpool.Track(a_whirlpool, a_dt, a_isInside);
    if (m_whirlpool.HasArrived()) {
        CallScriptFunction(IComponent::m_owner, "OnWhirlpoolEnter");
        m_isAnimStarted = false;
    } else if (m_whirlpool.HasLeft()) {
        CallScriptFunction(IComponent::m_owner, "OnWhirlpoolExit");
    }
    return tracked;
}

// 0x80188E20
bool IThink_JJ_Player::CanUnload(IThink_JJ_Extractor* a_extractor) {
    if (a_extractor != 0 && m_netAction != JJ_NET_NONE) {
        return false;
    }
    if (a_extractor != 0) {
        GameObject* object = a_extractor->IComponent::m_owner;
        if (object != JJ_LookUp(m_extractor)) {
            return false;
        }
    }
    return m_netJellyfish.m_size != 0;
}

// 0x80188EC0
bool IThink_JJ_Player::IsUsingNet() {
    return m_netAction != JJ_NET_NONE;
}

// 0x80188ED4
void IThink_JJ_Player::StepNetAction(float a_dt) {
    if (m_netAction != JJ_NET_NONE) {
        switch (m_netAction) {
        case JJ_NET_SLING_PULL:
            StepSlingPull();
            break;
        case JJ_NET_SLING_SHOT:
            break;
        case JJ_NET_SWIPE:
        case JJ_NET_BLOCK:
            CatchJellyfish();
            break;
        }
        m_netActionTime += a_dt;
    }
}

// 0x80188F58
void IThink_JJ_Player::StepSlingPull() {
}

// JJ_LookUp for a handle that is already a copy
static inline GameObject* LookUpCopy(GameObjectHandle a_handle) {
    GameObject* object = LookUpHandle(a_handle);
    return object != 0 ? object : 0;
}

// 0x80188F5C
void IThink_JJ_Player::CatchJellyfish() {
    bool isSwiping = IsSwiping();
    // The swipe has got to its furthest point
    if (isSwiping && m_isSwipeAtReach) {
        m_hasReached = true;
    }
    if (GetNetRoom() == 0 || !m_isNetCatching) {
        return;
    }
    if (m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_blend == 0) {
        return;
    }
    SBLevel* world = static_cast<SBLevel*>(IComponent::m_owner->m_world);
    if (world != 0) {
        Vector3 netPosition = GetNetPosition();
        Vector3 from;
        if (!m_hasLastNetPosition) {
            from = netPosition;
        } else {
            from = m_lastNetPosition;
        }
        // Only one jellyfish is netted a frame
        bool isFirst = true;
        float netRadiusSq = GetNetRadiusSq();
        Vector3 scan = FacingOf(IComponent::m_owner);
        scan.y = 0.0f;
        Normalize(scan);
        scan *= m_telescopicPoleMaxScanRange;
        float scanWidthSq = 2.0f * netRadiusSq;
        for (unsigned int i = 0; i < world->m_jellyfish.m_size; i++) {
            GameObject* jellyfish = LookUpCopy(JJ_GetHandle(world->m_jellyfish, i));
            if (jellyfish != 0 && JJ_GetJellyfishThink(jellyfish)->CanBeNetted()) {
                Vector3 position = PositionOf(jellyfish);
                // The telescopic pole reaches for one ahead
                if (isSwiping && m_isSwipeAtReach && IsTelescopic(false) && isFirst &&
                    PointSegmentDistanceSq2D(from.x, from.z, from.x + scan.x, from.z + scan.z, position.x,
                                             position.z) <= scanWidthSq) {
                    float extraLength = m_telescopicPoleExtensionExtraLength;
                    JJ_ReachPole(GetJJPlayer(),
                                 extraLength + sqrtf((PositionOf(IComponent::m_owner) - position).LengthSquared()));
                }
                float distanceSq =
                    PointSegmentDistanceSq2D(from.x, from.z, netPosition.x, netPosition.z, position.x, position.z);
                if (isFirst && distanceSq <= netRadiusSq) {
                    JJ_GetJellyfishThink(jellyfish)->SetNetted(GetJJPlayer(), true);
                    m_netJellyfish.Add(jellyfish->m_handle);
                    if (isSwiping && IsTelescopic(false)) {
                        JJ_StopPole(GetJJPlayer());
                    }
                    isFirst = false;
                    JJ_CallScriptWithVectorObjectAndInt(IComponent::GetOwner(), "OnJellyfishNetted", GetNetPosition(),
                                                        jellyfish,
                                                        m_netJellyfish.m_size);
                } else {
                    JJ_GetJellyfishThink(jellyfish)->CallOnNetNear(distanceSq, GetJJPlayer());
                }
            }
        }
        if (isSwiping) {
            m_isSwipeAtReach = false;
        }
        m_lastNetPosition = netPosition;
        m_hasLastNetPosition = true;
    }
}

// 0x8018958C
float IThink_JJ_Player::GetSwipeReach(bool a_isSwipe) {
    if (a_isSwipe) {
        if (IsTelescopic(false)) {
            return JJ_GetMaxPoleLength(GetJJPlayer());
        }
        return JJPlayerObject()->m_poleLength;
    }
    return m_netBlockExtrusionZAxis;
}

// 0x801895F0
JJPlayer* IThink_JJ_Player::GetJJPlayer() {
    return static_cast<JJPlayer*>(IComponent::m_owner);
}

// 0x801895F8
GameObject* IThink_JJ_Player::GetManagerObject() {
    if (m_manager.m_value == 0) {
        const char* name = "OBJ_manager";
        name = IComponent::m_owner->m_script->GetString("m_managerObjectName", name);
        if (name != 0) {
            GameObject* object = IComponent::m_owner->m_world->FindObject(name);
            if (object != 0) {
                m_manager = object->m_handle;
                return object;
            }
        }
        return 0;
    }
    return JJ_LookUp(m_manager);
}

// 0x801896C0
float IThink_JJ_Player::GetNetRadiusSq() {
    float radius = GetSkill();
    radius = Lerp(1.2f * m_netRadiusCatch, m_netRadiusCatch, radius);
    return radius * radius;
}

// 0x80189704
float IThink_JJ_Player::GetLaunchSpeed(unsigned int a_index) {
    return m_launchSpreadMultiplier * a_index + m_slingshotForceMultiplier;
}

// 0x80189734
void IThink_JJ_Player::ReleaseSling() {
    if (m_netAction == JJ_NET_SLING_PULL) {
        if (m_netActionTime <= m_minNetSlingReleaseTime) {
            m_isReleasePending = true;
            return;
        }
        Vector3 facing = FacingOf(IComponent::m_owner);
        Normalize(facing);
        float pull = GetSlingPull();
        for (unsigned int i = 0; i < m_netJellyfish.m_size; i++) {
            GameObject* jellyfish = JJ_LookUp(m_netJellyfish.m_data[i]);
            if (jellyfish != 0) {
                JJ_GetJellyfishThink(jellyfish)->SetNetted(IComponent::m_owner, false);
                float speed = pull * GetLaunchSpeed(i);
                if (m_powerup == JJ_POWERUP_AUTO_TARGETER) {
                    GameObject* extractor = JJ_LookUp(m_extractor);
                    if (extractor != 0) {
                        JJ_GetJellyfishThink(jellyfish)->Launch(speed, GetJJPlayer(), GetNetPosition(), facing,
                                                                extractor);
                        JJ_GetJellyfishThink(jellyfish)->SetExtractor(extractor);
                    }
                } else {
                    JJ_GetJellyfishThink(jellyfish)->Launch(speed, GetJJPlayer(), GetNetPosition(), facing, 0);
                }
            }
        }
        m_netJellyfish.Resize(0);
        EndNetAction();
    }
    m_isReleasePending = false;
}

// 0x80189ADC
void IThink_JJ_Player::StartNetAction(int a_isSling) {
    if (m_netAction == JJ_NET_NONE) {
        switch (a_isSling) {
        case 1:
            if (m_netJellyfish.m_size != 0) {
                m_netAction = JJ_NET_SLING_PULL;
                CallScriptFunction(IComponent::m_owner, "OnNetExtendBegin");
            }
            break;
        case 0:
            if (m_swipeDelay <= 0.0f) {
                float delay = m_bot != 0 ? LerpBySkill(m_botSwipeRateDelayMax, m_botSwipeRateDelayMin) : 0.0f;
                m_swipeDelay = delay;
                if (GetNetRoom() == 0) {
                    CallScriptFunction(IComponent::m_owner, "OnNetSwipeFail");
                } else {
                    m_netAction = JJ_NET_SWIPE;
                    m_hasReached = false;
                    m_isSwipeAtReach = false;
                    IsTelescopic(true);
                    int count = m_netJellyfish.m_size;
                    JJ_CallScriptWithCount(IComponent::m_owner, "OnNetSwipeBegin", count);
                }
            }
            break;
        }
        if (m_netAction != JJ_NET_NONE) {
            m_netActionTime = 0.0f;
            m_isAnimStarted = false;
            m_isNetCatching = false;
            m_hasLastNetPosition = false;
        }
    }
}

// 0x80189C38
float IThink_JJ_Player::GetSlingPull() {
    if (m_anims[JJ_PLAYER_ANIM_SLING_PULL].m_blend != 0) {
        return m_anims[JJ_PLAYER_ANIM_SLING_PULL].GetPhase();
    }
    return Clamp(m_netActionTime / (m_anims[JJ_PLAYER_ANIM_SLING_PULL].m_anim != 0
                                    ? m_anims[JJ_PLAYER_ANIM_SLING_PULL].m_anim->m_duration
                                    : 0.0f),
                 0.0f, 1.0f);
}

// 0x80189CA4
void IThink_JJ_Player::EndNetAction() {
    if (m_netAction == JJ_NET_SWIPE) {
        JJ_DropPole(IComponent::m_owner);
        m_netAction = JJ_NET_NONE;
        JJ_CallScriptWithCount(IComponent::m_owner, "OnNetSwipeEnd", m_netJellyfish.m_size);
    } else if (m_netAction == JJ_NET_SLING_PULL) {
        float phase = GetSlingPull();
        m_animController.BeginUpdate(IComponent::m_owner->m_animate);
        m_anims[JJ_PLAYER_ANIM_SLING_SHOT].m_weight = 1.0f;
        m_animController.EndUpdate();
        m_isAnimStarted = true;
        m_netActionTime = 0.0f;
        SetAnimPhase(m_anims[JJ_PLAYER_ANIM_SLING_SHOT], 1.0f - phase);
        m_netAction = JJ_NET_SLING_SHOT;
        JJ_CallScriptWithProportion(IComponent::m_owner, "OnNetExtendRelease", phase);
    } else {
        m_netAction = JJ_NET_NONE;
    }
}

// 0x80189E14
void IThink_JJ_Player::StepScripted(float a_dt) {
}

// 0x80189E18
void IThink_JJ_Player::UpdateBot(float a_dt) {
    if (m_bot != 0) {
        IMoveBiPed* mover =
            static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
        bool isFree = !IsBusy();
        if (isFree) {
            float topSpeed = m_topSpeed;
            float skill = GetSkill();
            float minSpeed = topSpeed * m_lowerBotSpeedMultiplier;
            mover->SetTopSpeed(skill * (topSpeed - minSpeed) + minSpeed);
        }
        m_bot->Update(a_dt, isFree);
        if (m_isReleasePending) {
            ReleaseSling();
        } else if (m_bot->m_holdsSling) {
            bool isPulling = true;
            if (m_netAction == JJ_NET_SLING_PULL && m_maxExtendTime >= 0.0f && m_netActionTime >= m_maxExtendTime) {
                isPulling = false;
                ReleaseSling();
            }
            if (isPulling) {
                StartNetAction(1);
            }
        } else {
            ReleaseSling();
        }
        if (m_bot->m_pressSwipe && !m_whirlpool.HasOccupant()) {
            StartNetAction(0);
        }
    }
}

// 0x80189F98
unsigned char IThink_JJ_Player::IsBusy() {
    if (m_whirlpool.HasBeenInLongerThan(0.2f)) {
        return true;
    }
    if (JJPlayerObject()->m_isPoleOut) {
        return true;
    }
    if (m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_blend != 0) {
        return true;
    }
    GameObject* manager = GetManagerObject();
    if (manager != 0 && JJ_GetManagerThink(GetManagerObject())->IsBeatBoxOn(0)) {
        return true;
    }
    if (m_state == JJ_PLAYER_ZAPPED) {
        return true;
    }
    return m_netAction == JJ_NET_BLOCK;
}

// 0x8018A18C
void IThink_JJ_Player::UpdateAnimations(float a_dt, IMoveBiPed* a_mover, IAnimate* a_animate) {
    if (m_whirlpool.HasBeenInLongerThan(0.2f)) {
        if (m_whirlpool.m_isFlung) {
            if (!StepFlungAnim(a_dt)) {
                return;
            }
            GameObject* whirlpool = m_whirlpool.GetOccupant();
            if (whirlpool != 0) {
                JJ_GetWhirlpoolThink(whirlpool)->Expire();
            }
        } else {
            m_stunTime = m_stunDuration = 0.0f;
            m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_IDLE].m_weight = 1.0f;
            return;
        }
    }
    if (m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_blend != 0) {
        if (StepFlungAnim(a_dt)) {
            m_anims[JJ_PLAYER_ANIM_IDLE].m_weight = 1.0f;
        }
        return;
    }
    if (m_state == JJ_PLAYER_ZAPPED) {
        // The net empties early in the zap
        float weight = 0.0f;
        if (StepAnimToEnd(&m_anims[JJ_PLAYER_ANIM_ZAPPED], &m_isAnimStarted, &weight)) {
            m_anims[JJ_PLAYER_ANIM_IDLE].m_weight = 1.0f;
            SetState(JJ_PLAYER_PLAYING, false);
        }
        if (weight >= 0.15f) {
            ReleaseAllJellyfish();
        }
        return;
    }
    if (UpdateNetAnimations(a_dt)) {
        return;
    }
    GameObject* manager = GetManagerObject();
    if (manager != 0 && JJ_GetManagerThink(GetManagerObject())->IsBeatBoxOn(0)) {
        m_anims[JJ_PLAYER_ANIM_DANCE].m_weight = 1.0f;
        return;
    }
    float speed = Length(*a_mover->GetActualVelocity());
    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[JJ_PLAYER_ANIM_IDLE].m_weight = 1.0f;
        return;
    }
    AnimControllerEntry* moving = &m_anims[JJ_PLAYER_ANIM_RUN];
    if (m_animController.BlendBySpeed(speed, &m_anims[JJ_PLAYER_ANIM_IDLE], moving)) {
        if (speed > 0.001f) {
            m_anims[JJ_PLAYER_ANIM_RUN].m_weight = 1.0f;
            m_anims[JJ_PLAYER_ANIM_IDLE].m_weight = -1.0f;
            a_animate->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (!m_animController.BlendBySpeed(speed, moving, &m_anims[JJ_PLAYER_ANIM_RUN]) &&
               m_animController.BlendBySpeed(speed, &m_anims[JJ_PLAYER_ANIM_RUN], 0)) {
        a_animate->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

// 0x8018A6A4
bool IThink_JJ_Player::StepFlungAnim(float a_dt) {
    m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_weight = 1.0f;
    if (m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_blend != 0) {
        m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_blend->m_speed = 0.0f;
    }
    if (m_stunDuration <= 0.0f) {
        if (StepAnim(&m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG], a_dt, m_freezePhase) >= m_freezePhase) {
            m_stunTime = 0.0f;
            m_stunDuration = Lerp(m_whirlpoolStunTimeMin, m_whirlpoolStunTimeMax, GetSkill());
        }
    } else if (m_stunTime < m_stunDuration) {
        m_stunTime += a_dt;
    } else if (StepAnim(&m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG], a_dt, 1.0f) >= 1.0f) {
        m_anims[JJ_PLAYER_ANIM_WHIRLPOOL_FLUNG].m_weight = -1.0f;
        return true;
    }
    return false;
}

// 0x8018A788
bool IThink_JJ_Player::IsSwiping() {
    return m_netAction == JJ_NET_SWIPE;
}

// 0x8018A79C
bool IThink_JJ_Player::UpdateNetAnimations(float a_dt) {
    switch (m_netAction) {
    case JJ_NET_SWIPE:
    case JJ_NET_BLOCK: {
        bool isSwipe = m_netAction == JJ_NET_SWIPE;
        AnimControllerEntry* anim = &m_anims[JJ_PLAYER_ANIM_NET_SWIPE];
        if (StepAnimToEnd(anim, &m_isAnimStarted, 0)) {
            m_anims[JJ_PLAYER_ANIM_IDLE].m_weight = 1.0f;
            EndNetAction();
        } else {
            if (m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_blend != 0) {
                m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_blend->m_speed = 0.0f;
            }
            // The swipe fades in, plays up to m_animExtensionBegin, waits there for the pole and
            // goes on
            if (m_netActionTime <= 0.15f) {
                m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_weight = m_netActionTime / 0.15f;
                SetAnimPhase(m_anims[JJ_PLAYER_ANIM_NET_SWIPE], 0.0f);
                if (m_netAction == JJ_NET_BLOCK) {
                    m_isNetCatching = true;
                }
            } else {
                float end = 1.0f;
                m_isNetCatching = true;
                m_anims[JJ_PLAYER_ANIM_NET_SWIPE].m_weight = 1.0f;
                float speed = 1.0f;
                if (m_netAction == JJ_NET_SWIPE) {
                    speed = 2.0f;
                    speed = Lerp(speed, 0.8f * speed, GetSkill());
                }
                float reachPhase = m_animExtensionBegin;
                float endPhase = m_animExtensionEnd;
                if (isSwipe) {
                    if (IsTelescopic(false)) {
                        JJ_ExtendPole(IComponent::m_owner, a_dt, &speed);
                    }
                    if (!m_hasReached) {
                        end = reachPhase;
                    } else if (JJ_GetPoleLength(IComponent::m_owner) <= 0.000001f) {
                        end = 1.0f;
                        m_isSwipeAtReach = false;
                    } else {
                        end = endPhase;
                        if (JJPlayerObject()->m_reachedTarget) {
                            JJ_RetractPole(IComponent::m_owner);
                        }
                    }
                }
                if (m_anims[JJ_PLAYER_ANIM_NET_SWIPE].GetPhase() >= endPhase) {
                    m_isNetCatching = false;
                }
                if (StepAnim(anim, speed * a_dt, end) >= end && isSwipe && !m_hasReached) {
                    m_isSwipeAtReach = true;
                }
            }
        }
        if (m_anims[JJ_PLAYER_ANIM_NET_SWIPE].GetPhase() < 0.999999f) {
            return true;
        }
        break;
    }
    case JJ_NET_SLING_PULL:
        if (StepAnimToEnd(&m_anims[JJ_PLAYER_ANIM_SLING_PULL], &m_isAnimStarted, 0)) {
            m_anims[JJ_PLAYER_ANIM_SLING_IDLE].m_weight = 1.0f;
        }
        return true;
    case JJ_NET_SLING_SHOT: {
        if (StepAnimToEnd(&m_anims[JJ_PLAYER_ANIM_SLING_SHOT], &m_isAnimStarted, 0)) {
            m_anims[JJ_PLAYER_ANIM_IDLE].m_weight = 1.0f;
            EndNetAction();
        }
        if (m_anims[JJ_PLAYER_ANIM_SLING_SHOT].GetPhase() < 1.0f) {
            return true;
        }
        break;
    }
    }
    return false;
}

// 0x8018AAF0
float IThink_JJ_Player::GetSkill() {
    return GetCurveValue(0, true, m_difficulty);
}

// 0x8018AB1C
bool IThink_JJ_Player::IsTelescopic(bool a_isNewSwipe) {
    if (a_isNewSwipe || m_netAction == JJ_NET_NONE) {
        bool isTelescopic = m_powerup == JJ_POWERUP_TELESCOPIC;
        if (a_isNewSwipe) {
            m_isTelescopicSwipe = isTelescopic;
        }
        return isTelescopic;
    }
    return m_isTelescopicSwipe;
}

// 0x8018AB5C
void IThink_JJ_Player::SetPowerup(int a_powerup, float a_time) {
    int oldPowerup = m_powerup;
    bool isNew = oldPowerup != a_powerup;
    m_powerup = a_powerup;
    m_powerupTime = a_time;
    switch (oldPowerup) {
    case JJ_POWERUP_BEATBOX:
        if (GetManagerObject() != 0) {
            JJ_GetManagerThink(GetManagerObject())->SetBeatBox(false, GetJJPlayer());
        }
        break;
    default:
        break;
    }
    switch (a_powerup) {
    case JJ_POWERUP_TELESCOPIC:
        break;
    case JJ_POWERUP_BEATBOX:
        if (GetManagerObject() != 0) {
            JJ_GetManagerThink(GetManagerObject())->SetBeatBox(true, GetJJPlayer());
        }
        break;
    case JJ_POWERUP_NONE:
        if (isNew) {
            CallScriptFunction(IComponent::m_owner, "OnPowerupReset");
        }
        break;
    }
}

// 0x8018AEB8
Vector3 IThink_JJ_Player::GetExtractorPosition() {
    GameObject* extractor = GetExtractorObject();
    if (extractor != 0) {
        Vector3 position = PositionOf(extractor);
        return position;
    }
    return g_origin;
}

// 0x8018AF2C
Vector3 IThink_JJ_Player::GetNetPosition() {
    if (IComponent::m_owner->GetOrCreateHierarchy() != 0 && JJPlayerObject()->m_netStretchBone >= 0 &&
        IComponent::m_owner->m_animate != 0) {
        return IComponent::m_owner->m_animate->GetBonePosition(JJPlayerObject()->m_netStretchBone, false);
    }
    return g_origin;
}

// 0x8018AFB8
GameObject* IThink_JJ_Player::GetExtractorObject() {
    return JJ_LookUp(m_extractor);
}

// 0x8018B00C
// JJ_SetScriptedState(on): whether a script moves the player (and stops its extractor)
int gmfJJ_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_JJ_Player* part = GetThisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on != 0) {
        part->SetState(JJ_PLAYER_SCRIPTED, false);
    } else {
        part->SetState(JJ_PLAYER_PLAYING, false);
    }
    if (JJ_LookUp(part->m_extractor) != 0) {
        IThink_JJ_Extractor* extractor = JJ_GetExtractorThink(JJ_LookUp(part->m_extractor));
        extractor->m_scriptedState = on != 0;
    }
    return GM_OK;
}

// 0x8018B2E8
// JJ_SetExtractorObject(object): sets the player's extractor
int gmfJJ_SetExtractorObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    IThink_JJ_Player* part = GetThisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (object != 0) {
        part->m_extractor = object->m_handle;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Gets parameter a_index as a float (false if it isn't a number)
static inline bool GetNumberParam(gmThread* a_thread, int a_index, float& a_value) {
    if (a_thread->ParamType(a_index) == GM_INT) {
        a_value = a_thread->Param(a_index).m_value.m_int;
        return true;
    }
    if (a_thread->ParamType(a_index) == GM_FLOAT) {
        a_value = a_thread->Param(a_index).m_value.m_float;
        return true;
    }
    return false;
}

// 0x8018B3D0
// JJ_ApplyPowerup(name, time[, replace]): gives the player a power-up for time seconds; with replace
// 0, only if it has none. No data calls it
int gmfJJ_ApplyPowerup(gmThread* a_thread) {
    IThink_JJ_Player* part = GetThisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    int powerup;
    if (stricmp(name, "None") == 0) {
        powerup = JJ_POWERUP_NONE;
    } else if (stricmp(name, "Telescopic") == 0) {
        powerup = JJ_POWERUP_TELESCOPIC;
    } else if (stricmp(name, "Beatbox") == 0) {
        powerup = JJ_POWERUP_BEATBOX;
    } else if (stricmp(name, "AutoTargeter") == 0) {
        powerup = JJ_POWERUP_AUTO_TARGETER;
    } else {
        return GM_EXCEPTION;
    }
    float time;
    if (!GetNumberParam(a_thread, 1, time)) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 2) {
        GM_CHECK_INT_PARAM(replace, 2);
        if (replace == 0 && part->m_powerup != JJ_POWERUP_NONE) {
            return GM_OK;
        }
    }
    part->SetPowerup(powerup, time);
    return GM_OK;
}

// 0x8018B608
// JJ_ZapPlayer(): zaps the player, unless a whirlpool has it (or it's invincible, which nothing
// here makes it)
int gmfJJ_ZapPlayer(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_JJ_Player* part = GetThisPlayer(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (!part->m_whirlpool.HasOccupant() && part->m_state != JJ_PLAYER_ZAPPED && !part->IsInvincible()) {
        part->m_netAction = JJ_NET_NONE;
        part->m_netActionTime = 0.0f;
        part->m_isReleasePending = false;
        part->m_isNetCatching = false;
        JJ_DropPole(part->IComponent::m_owner);
        part->SetState(JJ_PLAYER_ZAPPED, false);
        IMoveBiPed* mover =
            static_cast<IMoveBiPed*>(part->IComponent::m_owner->m_move);
        if (mover != 0) {
            mover->SetFlags(0);
            mover->SetSpeed(0.0f);
        }
        part->m_isAnimStarted = false;
    }
    return GM_OK;
}

gmFunctionEntry s_JJ_PlayerLib[] = {
    {"JJ_SetScriptedState", gmfJJ_SetScriptedState},
    {"JJ_ZapPlayer", gmfJJ_ZapPlayer},
    {"JJ_ApplyPowerup", gmfJJ_ApplyPowerup},
    {"JJ_SetExtractorObject", gmfJJ_SetExtractorObject},
};

// 0x8018B7D8
void BindJJPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_JJ_PlayerLib, ARRAY_SIZE(s_JJ_PlayerLib));
}

// 0x8018B808
int IThink_JJ_Player::SetProperty(const char* a_name, const char* a_value) {
    return 0;
}
