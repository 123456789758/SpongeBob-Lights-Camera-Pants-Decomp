// Hook, Line & Cheddar: The fishing-line players' think part: a state machine for being attached to
// a line, loading it, being hooked, swimming and being blown away, and the computer players'
// choices. With the players' script functions.
// The file name is made up (the original's isn't known). IThinkHLCPlayer (its state table's name)
// is real, and the gmf functions are named after their script functions; the other names are made up.
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "game/minigames/bonus/hooklineandcheddar/IThink_HLC_PlayerPants.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/sound/SoundManager.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/input/Gamepad.h"
#include "engine/system/GameLoop.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdlib.h>

inline Vector3::Vector3() {}

// Limits: the computer's stick while swimming, and where the drift and the fall stop
float g_HLC_swimStickMin = -1.0f;
float g_HLC_swimStickMax = 1.0f;
#pragma explicit_zero_data on
float g_HLC_leftDriftStop = 0.0f;
float g_HLC_rightDriftStop = 0.0f;
float g_HLC_fallStop = 0.0f;
#pragma explicit_zero_data reset

static inline Vector3 operator-(const Vector3& a_first, const RwV3d& a_second)
{
    return Vector3(a_first.x - a_second.x, a_first.y - a_second.y, a_first.z - a_second.z);
}

// The pad button that loads the line and treads water
const int HLC_ACTION_BUTTON = 0x2D;  // A

// Whether a button (through the pad's map) is held, and whether it was just pressed
static inline int IsHeld(Gamepad* a_pad, int a_button)
{
    return a_pad->m_buttons & (1 << (a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button));
}
static inline int WasPressed(Gamepad* a_pad, unsigned char a_button)
{
    unsigned char code = a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
    bool pressed = (a_pad->m_buttons & (1 << code)) != 0;
    if (pressed) {
        pressed = !(a_pad->m_prevButtons & (1 << code));
    }
    return pressed;
}

// Where a value is between two others (0 to 1)
static inline float Unlerp(float a_low, float a_high, float a_value)
{
    return (a_value - a_low) / (a_high - a_low);
}

// How fast it's pulled up after a_time, speeding up over a_duration
static inline float PullSpeed(float a_time, float a_duration)
{
    float root = a_time * Lerp(2.5f, 5.0f, a_time / a_duration);
    return root * root;
}

static inline void PlayObjectSound(GameObject* a_object, const String& a_name)
{
    a_object->GetOrCreateSound()->Play(a_name, false, 0.0f);
}

// 0x802840BC
IThinkHLCPlayer::IThinkHLCPlayer()
{
    m_offScreenSteps = 0;
    m_lineDepth = 0.0f;
    m_lineZ = 0.0f;
    m_stick = g_origin;
    m_loadDelay = 0.0f;
    m_isButtonHeld = false;
    m_heldTime = 0.0f;
    m_cheesePoints = 0;
    m_velocity = g_origin;
    m_treadTime = 0.0f;
    m_isTreadingWater = false;
    m_hookedTime = 0.0f;
    m_isPaused = false;
    m_seesSeaMines = false;
    m_aiMode = -1;
    m_aiModeTime = 0.0f;
    m_reactionTime = 0.0f;
    m_wobbleTime = 0.0f;
    m_aiTarget = g_origin;
    m_isDodging = false;
    m_manager.m_value = 0;
    m_attachedLine.m_value = 0;
    m_hookingLine.m_value = 0;
    m_pants.m_value = 0;
    m_targetLine.m_value = 0;
    m_targetPlayer.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThinkHLCPlayer")) == 0) {
        def = table->CreateDef("IThinkHLCPlayer", 0);
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState(
            "LineAttaching",
            new FSMState(
                "LineAttaching", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineAttaching), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepLineAttaching)));
        def->AddState(
            "LineAttached",
            new FSMState(
                "LineAttached", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineAttached), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepLineAttached)));
        def->AddState(
            "LineLoading",
            new FSMState(
                "LineLoading", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineLoading), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepLineLoading)));
        def->AddState(
            "LineLoadingIdle",
            new FSMState(
                "LineLoadingIdle", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineLoadingIdle), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepLineLoadingIdle)));
        def->AddState(
            "LineLoaded",
            new FSMState(
                "LineLoaded", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineLoaded), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepLineLoaded)));
        def->AddState(
            "LineHookedPause",
            new FSMState(
                "LineHookedPause", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineHookedPause), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepLineHookedPause)));
        def->AddState(
            "LineHookedForceUp",
            new FSMState(
                "LineHookedForceUp", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineHookedForceUp),
                0, static_cast<FSMStep>(&IThinkHLCPlayer::StepLineHookedForceUp)));
        def->AddState(
            "LineRespawn",
            new FSMState(
                "LineRespawn", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterLineRespawn), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepLineRespawn)));
        def->AddState(
            "TreadWater",
            new FSMState(
                "TreadWater", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterTreadWater), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepTreadWater)));
        def->AddState(
            "BlowAway",
            new FSMState(
                "BlowAway", static_cast<FSMBegin>(&IThinkHLCPlayer::EnterBlowAway), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepBlowAway)));
        def->AddState(
            "AILineWanderingDumb",
            new FSMState(
                "AILineWanderingDumb",
                static_cast<FSMBegin>(&IThinkHLCPlayer::EnterAILineWanderingDumb), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepAILineWanderingDumb)));
        def->AddState(
            "AILineWanderingPersuingCheese",
            new FSMState(
                "AILineWanderingPersuingCheese",
                static_cast<FSMBegin>(&IThinkHLCPlayer::EnterAILineWanderingPersuingCheese), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepAILineWanderingPersuingCheese)));
        def->AddState(
            "AILineCheeseReaction",
            new FSMState(
                "AILineCheeseReaction",
                static_cast<FSMBegin>(&IThinkHLCPlayer::EnterAILineCheeseReaction), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepAILineCheeseReaction)));
        def->AddState(
            "AILineCheeseMovement",
            new FSMState(
                "AILineCheeseMovement",
                static_cast<FSMBegin>(&IThinkHLCPlayer::EnterAILineCheeseMovement), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepAILineCheeseMovement)));
        def->AddState(
            "AILineEvadeSeaMines",
            new FSMState(
                "AILineEvadeSeaMines",
                static_cast<FSMBegin>(&IThinkHLCPlayer::EnterAILineEvadeSeaMines), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepAILineEvadeSeaMines)));
        def->AddState(
            "AILineEvadeHooking",
            new FSMState(
                "AILineEvadeHooking",
                static_cast<FSMBegin>(&IThinkHLCPlayer::EnterAILineEvadeHooking), 0,
                static_cast<FSMStep>(&IThinkHLCPlayer::StepAILineEvadeHooking)));
    } else {
        def->m_refCount++;
    }
    Init(def);
    //! @bug: m_evadeDelay isn't set (the memory isn't cleared), so how long the computer player waits
    //! before it first tries to get out from under another player's loaded line depends on what was
    //! in that memory
#if AVOID_UB || FIX_BUGS
    m_evadeDelay = 0.0f;
#endif
}

// 0x80285338
IThinkHLCPlayer::~IThinkHLCPlayer()
{
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThinkHLCPlayer");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThinkHLCPlayer");
    }
}

// 0x80285450
IThinkHLCPlayer* CreateIThinkHLCPlayer(GameObject* a_object, ObjectData* a_data)
{
    IThinkHLCPlayer* part = (IThinkHLCPlayer*)MemAlloc(sizeof(IThinkHLCPlayer), 0);
    new (part) IThinkHLCPlayer();
    part->SetOwner(a_object);
    part->SetUp(reinterpret_cast<IThinkPlayerData*>(a_data), true);
    part->IThink::m_updateFlags = UPDATE_BY_OWNER;
    BindHLCPlayerLib(g_scriptMachine);
    return part;
}

// 0x802854E0
void IThinkHLCPlayer::Release()
{
    this->~IThinkHLCPlayer();
    MemFree(this);
}

// 0x80285524
// Reads the pad or keeps up the computer's choice, then steps the state and effects. While paused
// it only animates
void IThinkHLCPlayer::Update(float dt)
{
    HLCPlayer* player = GetHLCPlayer();
    if (m_isPaused) {
        m_animController.BeginUpdate(player->m_animate);
        if (IsOnLine()) {
            m_anims[HLC_ANIM_LINE_IDLE].m_weight = 1.0f;
        } else if (IsHooked()) {
            m_anims[HLC_ANIM_LINE_HOOKED].m_weight = 1.0f;
        } else {
            m_anims[HLC_ANIM_SWIM_TREAD_WATER].m_weight = 1.0f;
        }
        m_animController.EndUpdate();
    } else {
        m_stick = g_origin;
        m_isButtonHeld = false;
        m_loadDelay -= dt;
        m_lastHeldTime = m_heldTime;
        m_heldTime += dt;
        m_treadTime -= dt;
        m_hookedTime += dt;
        m_aiModeTime -= dt;
        m_wobbleTime += dt;
        m_reactionTime -= dt;
        m_evadeDelay -= dt;
        if (IsPadControlled()) {
            Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
            if (pad != 0) {
                m_stick.x = (float)pad->GetAxis(0) / 127.0f;
                m_stick.y = -(float)pad->GetAxis(1) / 127.0f;
                m_isButtonHeld = IsHeld(pad, HLC_ACTION_BUTTON) > 0;
            }
        } else if (m_aiMode != HLC_AI_NONE) {
            if (m_aiModeTime <= 0.0f) {
                m_aiMode = HLC_AI_NONE;
            }
            if (m_aiMode == HLC_AI_ATTACK) {
                m_isButtonHeld = true;
            }
        }
        if (!m_isButtonHeld) {
            m_heldTime = 0.0f;
        }
        UpdateBlink(true, dt);
        StepState(dt);
        UpdateEffects(dt);
    }
}

// 0x802857C8
// Joins the game. The order of joining sets where on the screen it comes back
bool IThinkHLCPlayer::Activate()
{
    HLCPlayer* player = GetHLCPlayer();
    IThinkPlayer::Activate();
    m_manager = player->m_world->FindObject(player->m_managerName.m_chars);
    switch (GetManager()->GetPlayerCount()) {
    case 0:
        m_respawnScreenX = 0.2f;
        break;
    case 1:
        m_respawnScreenX = 0.4f;
        break;
    case 2:
        m_respawnScreenX = 0.6f;
        break;
    case 3:
        m_respawnScreenX = 0.8f;
        break;
    }
    GetManager()->AddPlayer(player);
    return true;
}

// 0x8028588C
void IThinkHLCPlayer::Deactivate()
{
    IThinkPlayer::Deactivate();
}

// 0x802858AC
void IThinkHLCPlayer::NameAnimations()
{
    m_anims[HLC_ANIM_LINE_IDLE].m_flags = ANIM_CYCLE;
    m_anims[HLC_ANIM_LINE_IDLE].m_name = "LineIdle";
    m_anims[HLC_ANIM_LINE_UP].m_flags = ANIM_CYCLE;
    m_anims[HLC_ANIM_LINE_UP].m_name = "LineUp";
    m_anims[HLC_ANIM_LINE_DOWN].m_flags = ANIM_CYCLE;
    m_anims[HLC_ANIM_LINE_DOWN].m_name = "LineDown";
    m_anims[HLC_ANIM_LINE_LOAD].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[HLC_ANIM_LINE_LOAD].m_name = "LineLoad";
    m_anims[HLC_ANIM_LINE_LOAD].m_blendOutTime = 0.1f;
    m_anims[HLC_ANIM_LINE_LOAD_IDLE].m_flags = ANIM_CYCLE;
    m_anims[HLC_ANIM_LINE_LOAD_IDLE].m_name = "LineLoadIdle";
    m_anims[HLC_ANIM_LINE_HOOKED].m_flags = ANIM_CYCLE;
    m_anims[HLC_ANIM_LINE_HOOKED].m_name = "LineHooked";
    m_anims[HLC_ANIM_SWIM_TREAD_WATER].m_flags = ANIM_CYCLE;
    m_anims[HLC_ANIM_SWIM_TREAD_WATER].m_name = "SwimTreadWater";
    m_anims[HLC_ANIM_BLOW_AWAY].m_flags = ANIM_CYCLE;
    m_anims[HLC_ANIM_BLOW_AWAY].m_name = "BlowAway";
}

// 0x802859BC
void IThinkHLCPlayer::CallScript(const String& a_name, GameObject* a_first, GameObject* a_second)
{
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_name.m_chars, &script->m_table, script->GetUserObject())) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x80285CA0
IThink_HLC_Manager* IThinkHLCPlayer::GetManager() const
{
    GameObject* object = GetObject(m_manager);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThink_HLC_Manager*>(object->m_think);
}

// 0x80285CEC
HLCLine* IThinkHLCPlayer::GetLineObject() const
{
    return static_cast<HLCLine*>(GetObject(m_attachedLine));
}

// 0x80285D24
IThinkHLCLine* IThinkHLCPlayer::GetLine() const
{
    GameObject* object = GetObject(m_attachedLine);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCLine*>(object->m_think);
}

// 0x80285D70
IThinkHLCLine* IThinkHLCPlayer::GetHookingLine() const
{
    GameObject* object = GetObject(m_hookingLine);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCLine*>(object->m_think);
}

// 0x80285DBC
GameObject* IThinkHLCPlayer::GetPantsObject() const
{
    return GetObject(m_pants);
}

// 0x80285DF4
IThink_HLC_PlayerPants* IThinkHLCPlayer::GetPants() const
{
    GameObject* object = GetObject(m_pants);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThink_HLC_PlayerPants*>(object->m_think);
}

// 0x80285E40
bool IThinkHLCPlayer::CheckOffScreen()
{
    IRender* model = GetHLCPlayer()->m_render;
    unsigned int frame = GetHLCPlayer()->m_world->m_drawFrame;
    if (frame == model->m_drawnFrame || !model->m_enabled) {
        m_offScreenSteps = 0;
        return false;
    }
    if (m_offScreenSteps < 5) {
        m_offScreenSteps++;
        return false;
    }
    m_offScreenSteps = 0;
    return true;
}

// 0x80285EAC
Vector3 IThinkHLCPlayer::GetStick()
{
    return m_stick;
}

// 0x80285EC8
bool IThinkHLCPlayer::IsButtonHeld() const
{
    return m_isButtonHeld != 0;
}

// 0x80285EDC
bool IThinkHLCPlayer::IsOnLine() const
{
    return m_attachedLine.m_value != 0;
}

// 0x80285EF0
bool IThinkHLCPlayer::CanAttach()
{
    if (m_attachedLine.m_value != 0) {
        return false;
    }
    if (IsState(GetCurrentState(), "BlowAway") || IsState(GetNextState(), "BlowAway")) {
        return false;
    }
    return true;
}

// 0x80285FF0
// Invincible for a while if it's respawning, and as long as it rides a gold line
void IThinkHLCPlayer::AttachToLine(GameObject* a_line, bool a_attached, bool a_respawn)
{
    HLCPlayer* player = GetHLCPlayer();
    m_attachedLine = a_line;
    m_lineDepth = HLC_GetPart<IThinkHLCLine>(m_attachedLine)->GetDepth(true);
    m_lineZ = HLC_GetPart<IThinkHLCLine>(m_attachedLine)->GetDepth(false);
    m_loadDelay = player->m_loadDelay;
    if (static_cast<HLCLine*>(GetLineObject())->m_kind == HLC_LINE_GOLD || a_respawn) {
        if (a_respawn) {
            float time = RandRange(m_invincibleTimeMin, m_invincibleTimeMax);
            m_invincibleElapsed = 0.0f;
            m_invincibleTime = time;
        } else {
            m_invincibleElapsed = 0.0f;
            m_invincibleTime = 1000.0f;
        }
    }
    if (a_respawn) {
        GetFSM().SetState("LineRespawn", true, 0.0f);
    } else if (a_attached) {
        GetFSM().SetState("LineAttached", true, 0.0f);
    } else {
        GetFSM().SetState("LineAttaching", true, 0.0f);
    }
}

// 0x8028628C
void IThinkHLCPlayer::DetachFromLine()
{
    m_attachedLine.m_value = 0;
    m_invincibleElapsed = 0.0f;
    unk2C = 0.0f;
    m_invincibleTime = 0.0f;
    GetFSM().SetState("TreadWater", true, 0.0f);
}

// 0x8028630C
bool IThinkHLCPlayer::IsHooked()
{
    if (IsState(GetCurrentState(), "LineHookedPause") || IsState(GetNextState(), "LineHookedPause") ||
        IsState(GetCurrentState(), "LineHookedForceUp")) {
        return true;
    }
    return false;
}

// 0x80286450
// Runs OnHooked and makes the pants that pull it up
void IThinkHLCPlayer::Hook(GameObject* a_line)
{
    HLCPlayer* player = GetHLCPlayer();
    m_hookingLine = a_line;
    CallScript("OnHooked", HLC_GetPart<IThinkHLCLine>(m_hookingLine)->GetPlayerObject(false), 0);
    GameObject* pants =
        player->m_world->CreateObject(player->m_pantsName.m_chars, 0, player->m_zones[0]->m_data->m_name, true);
    m_pants = pants;
    GetFSM().SetState("LineHookedPause", true, 0.0f);
}

// 0x8028658C
bool IThinkHLCPlayer::CanLoad()
{
    if (m_loadDelay > 0.0f) {
        return false;
    }
    // The player has no "LineLoadingWait" or "LineLoadingMoveDown" state; the line's own CanLoad
    // stops a second load
    if (IsState(GetCurrentState(), "LineLoadingWait") ||
        IsState(GetCurrentState(), "LineLoadingMoveDown") ||
        IsState(GetCurrentState(), "LineLoaded") ||
        IsState(GetCurrentState(), "LineRespawn")) {
        return false;
    }
    return true;
}

// 0x80286740
void IThinkHLCPlayer::StartLoading()
{
    GetFSM().SetState("LineLoading", true, 0.0f);
}

// 0x802867A8
void IThinkHLCPlayer::ReleaseLine()
{
    m_attachedLine.m_value = 0;
    m_invincibleElapsed = 0.0f;
    unk2C = 0.0f;
    m_invincibleTime = 0.0f;
    GetFSM().SetState("TreadWater", true, 0.0f);
}

// 0x80286828
bool IThinkHLCPlayer::IsLoadNearlyDone()
{
    if (IsState(GetCurrentState(), "LineLoading") && GetAnimPhase(HLC_ANIM_LINE_LOAD) > 0.8f) {
        return true;
    }
    return false;
}

// 0x802868EC
float IThinkHLCPlayer::GetChargeTime()
{
    HLCPlayer* player = GetHLCPlayer();
    float held = m_heldTime;
    float delay = player->m_chargeDelay;
    if (held >= delay) {
        return held - delay;
    }
    // Just let go
    if (held == 0.0f && m_lastHeldTime >= delay) {
        return m_lastHeldTime - delay;
    }
    return 0.0f;
}

// 0x80286938
bool IThinkHLCPlayer::IsBlownAway()
{
    if (IsNotState(GetCurrentState(), "BlowAway") && IsNotState(GetNextState(), "BlowAway")) {
        return false;
    }
    return true;
}

// 0x80286A24
void IThinkHLCPlayer::BlowAway(GameObject* a_source)
{
    RwMatrixTag* matrix = RwFrameGetLTM(a_source->m_frame);
    Vector3 direction = Normalized(GetPosition() - matrix->pos);
    m_velocity = direction * 20.0f;
    CallScript("OnBlownAway", a_source, 0);
    GetFSM().SetState("BlowAway", true, 0.0f);
}

// 0x80286C3C
// Keeps the line's z
void IThinkHLCPlayer::SetPosition(const Vector3& a_position)
{
    HLCPlayer* player = GetHLCPlayer();
    Matrix matrix = player->GetMatrix();
    Vector3 position = a_position;
    position.z = m_lineZ;
    matrix.pos.x = position.x;
    matrix.pos.y = position.y;
    matrix.pos.z = position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(player->m_frame, &matrix, 0);
}

// 0x80286D20
Vector3 IThinkHLCPlayer::GetPosition()
{
    Transform matrix = *reinterpret_cast<const Transform*>(RwFrameGetLTM(GetHLCPlayer()->m_frame));
    Vector3 position(matrix.m_pos.x, matrix.m_pos.y, matrix.m_pos.z);
    return position;
}

// 0x80286D6C
Vector3 IThinkHLCPlayer::GetBonePosition(const String& a_bone)
{
    HLCPlayer* player = GetHLCPlayer();
    // FindBoneId's "not found" (-1) isn't checked, and would read outside the bones. Every player
    // model in the game has both of the bones asked for
#if AVOID_UB
    if (player->GetOrCreateHierarchy()->FindBoneId(a_bone.m_chars) < 0) {
        return GetPosition();
    }
#endif
    return player->m_animate->GetBonePosition(player->GetOrCreateHierarchy()->FindBoneId(a_bone.m_chars), false);
}

// 0x80286DD0
Vector2f IThinkHLCPlayer::GetCollisionSize() const
{
    CollisionObject* shape = GetHLCPlayer()->m_collide->m_object;
    return Vector2f(shape->m_extent.x, shape->m_extent.y);
}

// 0x80286DF0
float IThinkHLCPlayer::GetRespawnScreenX() const
{
    return m_respawnScreenX;
}

// 0x80286DF8
bool IThinkHLCPlayer::IsTreading() const
{
    return m_treadTime > 0.0f;
}

// 0x80286E10
void IThinkHLCPlayer::NoticeSeaMines(bool a_hasMines)
{
    // Decides once, when mines appear, whether to dodge them (by the difficulty)
    if (!m_seesSeaMines && a_hasMines) {
        m_seesSeaMines = true;
        float chance = GetCurveValue(0, true, m_difficulty);
        if (RandRange(0.0f, 1.0f) < chance) {
            m_aiMode = HLC_AI_EVADE_MINES;
            m_aiModeTime = 1000.0f;
        }
    }
    if (m_seesSeaMines && !a_hasMines) {
        m_seesSeaMines = false;
        if (m_aiMode == HLC_AI_EVADE_MINES) {
            m_aiMode = HLC_AI_NONE;
        }
    }
}

// 0x80286F00
void IThinkHLCPlayer::ConsiderEvadingHook(IThinkHLCPlayer* a_hooker)
{
    if (m_evadeDelay > 0.0f) {
        return;
    }
    float chance = GetCurveValue(1, true, m_difficulty);
    if (RandRange(0.0f, 1.0f) < chance) {
        m_hooker = a_hooker->GetHLCPlayer();
        m_aiMode = HLC_AI_EVADE_HOOKING;
        m_aiModeTime = 1000.0f;
        m_evadeDelay = 2.0f;
    } else {
        m_evadeDelay = 1.5f;
    }
}

// 0x80286FD4
bool IThinkHLCPlayer::IsNearX(const Vector3& a_point)
{
    if (a_point.x > HLC_GetWorldPosition(GetHLCPlayer()).x - 0.5f &&
        a_point.x < 0.5f + HLC_GetWorldPosition(GetHLCPlayer()).x) {
        return true;
    }
    return false;
}

// 0x80287164
int IThinkHLCPlayer::GetAIMode() const
{
    return m_aiMode;
}

// 0x8028716C
int IThinkHLCPlayer::ChooseAIMode()
{
    HLCPlayer* player = GetHLCPlayer();
    if (m_attachedLine.m_value != 0) {
        float roll = RandRange(0.0f, 1.0f);
        if (roll < 0.2f) {
            m_aiMode = HLC_AI_WANDER;
        } else if (roll >= 0.2f && roll < 0.75f) {
            m_aiMode = HLC_AI_CHEESE;
        } else {
            m_aiMode = HLC_AI_ATTACK;
        }
        m_aiModeTime = RandRange(player->m_aiModeTimes[m_aiMode].m_values[HLC_RANGE_MIN],
                                 player->m_aiModeTimes[m_aiMode].m_values[HLC_RANGE_MAX]);
    } else {
        m_aiMode = HLC_AI_NONE;
    }
    return m_aiMode;
}

// 0x80287298
float IThinkHLCPlayer::GetReactionTime() const
{
    return m_reactionTime;
}

// 0x802872A0
void IThinkHLCPlayer::SetTargetLine(const GameObjectHandle& a_line)
{
    m_targetLine = a_line;
}

// 0x802872AC
bool IThinkHLCPlayer::HasCheeseTarget()
{
    IThinkHLCLine* line = GetTargetLine();
    if (line == 0) {
        return false;
    }
    return line->HasCheese() != 0;
}

// 0x802872F0
bool IThinkHLCPlayer::IsAtTargetLine()
{
    IThinkHLCLine* line = GetTargetLine();
    Vector3 hang = line->GetHangPosition();
    Vector3 target(hang.x, hang.y, m_lineZ);
    return !(GetPosition().DistanceTo(target) > 0.5f);
}

// 0x802874A8
IThinkHLCLine* IThinkHLCPlayer::GetTargetLine() const
{
    GameObject* object = GetObject(m_targetLine);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCLine*>(object->m_think);
}

// 0x802874F4
bool IThinkHLCPlayer::CanAttack(IThinkHLCPlayer* a_other)
{
    if (a_other == 0) {
        return false;
    }
    if (this == a_other) {
        return false;
    }
    if (a_other->IsHooked()) {
        return false;
    }
    // Not one in the bottom part of the play area
    if (1.0f - Unlerp(HLC_GetPart<IThink_HLC_Manager>(a_other->m_manager)->GetBottomRight().y,
                      HLC_GetPart<IThink_HLC_Manager>(a_other->m_manager)->GetTopLeft().y,
                      a_other->GetPosition().y) > 0.77f) {
        return false;
    }
    return true;
}

// 0x80287768
void IThinkHLCPlayer::SetTargetPlayer(const GameObjectHandle& a_player)
{
    m_targetPlayer = a_player;
}

// 0x80287774
bool IThinkHLCPlayer::HasValidTarget()
{
    return CanAttack(GetTargetPlayer());
}

// 0x802877AC
bool IThinkHLCPlayer::IsReadyToStrike()
{
    GetTargetPlayer();
    if (!HLC_GetPart<IThinkHLCLine>(m_attachedLine)->IsLoading()) {
        return false;
    }
    if (GetChargeTime() < 2.0f) {
        return false;
    }
    return !(GetPosition().DistanceTo(GetStrikePosition()) > 0.25f);
}

// 0x802879E8
Vector3 IThinkHLCPlayer::GetStrikePosition() const
{
    IThinkHLCPlayer* other = GetTargetPlayer();
    Vector3 position = other->GetPosition();
    return Vector3(position.x, HLC_GetPart<IThink_HLC_Manager>(m_manager)->GetBottomRight().y + 1.3f, m_lineZ);
}

// 0x80287AC0
IThinkHLCPlayer* IThinkHLCPlayer::GetTargetPlayer() const
{
    GameObject* object = GetObject(m_targetPlayer);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCPlayer*>(object->m_think);
}

// 0x80287B0C
bool IThinkHLCPlayer::CanReachLine(IThinkHLCLine* a_line)
{
    if (a_line == 0) {
        return false;
    }
    if (HLC_GetPart<IThink_HLC_Manager>(m_manager)->IsOutsidePlayArea(a_line->GetHangPosition(), g_zeroVector2f)) {
        return false;
    }
    if (a_line->HasPlayer()) {
        return false;
    }
    if (!a_line->CanAttach()) {
        return false;
    }
    if (a_line->GetHangPosition().y - a_line->GetLineObject()->m_attachRadius >=
        HLC_GetWorldPosition(GetHLCPlayer()).y) {
        return false;
    }
    return true;
}

// 0x80287CD8
void IThinkHLCPlayer::SetSwimTarget(const GameObjectHandle& a_line)
{
    m_swimTarget = a_line;
}

// 0x80287CE4
bool IThinkHLCPlayer::CanReachSwimTarget()
{
    return CanReachLine(GetSwimTargetLine());
}

// 0x80287EB4
IThinkHLCLine* IThinkHLCPlayer::GetSwimTargetLine() const
{
    GameObject* object = GetObject(m_swimTarget);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCLine*>(object->m_think);
}

// 0x80287F00
float IThinkHLCPlayer::SteerTowards(const Vector3& a_target, const Vector2f& a_limit, bool a_wave,
                                    const Vector2f& a_amplitude)
{
    RwMatrixTag* matrix = RwFrameGetLTM(GetHLCPlayer()->m_frame);
    Vector3 direction = Normalized(a_target - Vector3(matrix->pos));
    float weightX = a_wave ? fabsf(a_amplitude.x * (float)sin(m_wobbleTime)) : 1.0f;
    float weightY = a_wave ? fabsf(a_amplitude.y * (float)cos(m_wobbleTime)) : 1.0f;
    m_stick.x = Clamp(direction.x * weightX, -a_limit.x, a_limit.x);
    m_stick.y = Clamp(direction.y * weightY, -a_limit.y, a_limit.y);
    return HLC_GetWorldPosition(GetHLCPlayer()).DistanceTo(a_target);
}

// 0x8028831C
void IThinkHLCPlayer::EnterLineAttaching()
{
}

// 0x80288320
void IThinkHLCPlayer::StepLineAttaching(float dt)
{
    ShowAnim(HLC_ANIM_LINE_IDLE);
}

// 0x80288368
void IThinkHLCPlayer::EnterLineAttached()
{
}

// 0x8028836C
// Blends the idle, up and down animations by the stick
void IThinkHLCPlayer::StepLineAttached(float dt)
{
    m_animController.BeginUpdate(GetHLCPlayer()->m_animate);
    m_anims[HLC_ANIM_LINE_IDLE].m_weight = 1.0f;
    if (m_stick.y < 0.0f) {
        m_anims[HLC_ANIM_LINE_IDLE].m_weight = 1.0f - fabsf(m_stick.y);
        m_anims[HLC_ANIM_LINE_UP].m_weight = -1.0f;
        m_anims[HLC_ANIM_LINE_DOWN].m_weight = fabsf(m_stick.y);
    } else if (m_stick.y > 0.0f) {
        m_anims[HLC_ANIM_LINE_IDLE].m_weight = 1.0f - m_stick.y;
        m_anims[HLC_ANIM_LINE_DOWN].m_weight = -1.0f;
        m_anims[HLC_ANIM_LINE_UP].m_weight = m_stick.y;
    }
    m_animController.EndUpdate();
}

// 0x8028840C
void IThinkHLCPlayer::EnterLineLoading()
{
    HLCPlayer* player = GetHLCPlayer();
    PlayObjectSound(player, m_soundPrefix + "jump");
}

// 0x80288474
void IThinkHLCPlayer::StepLineLoading(float dt)
{
    ShowAnim(HLC_ANIM_LINE_LOAD);
    if (GetAnimPhase(HLC_ANIM_LINE_LOAD) > 0.95f) {
        GetFSM().SetState("LineLoadingIdle", true, 0.0f);
    }
}

// 0x8028852C
void IThinkHLCPlayer::EnterLineLoadingIdle()
{
    HLCPlayer* player = GetHLCPlayer();
    PlayObjectSound(player, m_soundPrefix + "pound");
}

// 0x80288594
void IThinkHLCPlayer::StepLineLoadingIdle(float dt)
{
    ShowAnim(HLC_ANIM_LINE_LOAD_IDLE);
}

// 0x802885DC
void IThinkHLCPlayer::EnterLineLoaded()
{
}

// 0x802885E0
// The computer moves under its target player, or wanders if it has none
void IThinkHLCPlayer::StepLineLoaded(float dt)
{
    HLCPlayer* player = GetHLCPlayer();
    if (!IsPadControlled()) {
        if (HLC_GetPart<IThinkHLCPlayer>(m_targetPlayer) != 0) {
            if (GetPosition().DistanceTo(GetStrikePosition()) > 0.25f) {
                SteerTowards(GetStrikePosition(), Vector2f(1.0f, 1.0f), true, Vector2f(1.0f, 1.0f));
            }
        } else {
            if (SteerTowards(m_aiTarget, Vector2f(0.5f, 0.5f), true, Vector2f(0.3f, 0.3f)) < 0.2f) {
                PickWanderTarget();
            }
        }
    }
    m_animController.BeginUpdate(player->m_animate);
    m_anims[HLC_ANIM_LINE_LOAD_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80288A24
// The pants start stretching down to it
void IThinkHLCPlayer::EnterLineHookedPause()
{
    HLCPlayer* player = GetHLCPlayer();
    GameObject* object = player;
    float startY = RwFrameGetLTM(player->m_frame)->pos.y;
    HLC_GetPart<IThink_HLC_PlayerPants>(m_pants)->Stretch(object, startY);
    m_velocity = g_origin;
    m_hookedTime = 0.0f;
    PlayObjectSound(object, "pants_stretch");
}

// 0x80288B18
// It rises faster and faster until the pants pull
void IThinkHLCPlayer::StepLineHookedPause(float dt)
{
    HLCPlayer* player = GetHLCPlayer();
    float speed = PullSpeed(m_hookedTime, 2.0f);
    m_velocity = Vector3(0.0f, MaxFloat(speed, m_velocity.y), 0.0f);
    SetPosition(HLC_GetWorldPosition(GetHLCPlayer()) + m_velocity * dt);
    m_animController.BeginUpdate(player->m_animate);
    m_anims[HLC_ANIM_LINE_HOOKED].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (m_hookedTime > player->m_hookedPauseTime) {
        GetFSM().SetState("LineHookedForceUp", true, 0.0f);
    }
}

// 0x80288D90
void IThinkHLCPlayer::EnterLineHookedForceUp()
{
    HLCPlayer* player = GetHLCPlayer();
    HLC_GetPart<IThink_HLC_PlayerPants>(m_pants)->Retract();
    PlayObjectSound(player, "pants_retract");
}

// 0x80288E3C
void IThinkHLCPlayer::StepLineHookedForceUp(float dt)
{
    HLCPlayer* player = GetHLCPlayer();
    float speed = PullSpeed(m_hookedTime, 0.75f);
    m_velocity = Vector3(0.0f, MaxFloat(speed, m_velocity.y), 0.0f);
    SetPosition(HLC_GetWorldPosition(GetHLCPlayer()) + m_velocity * dt);
    m_animController.BeginUpdate(player->m_animate);
    m_anims[HLC_ANIM_LINE_HOOKED].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80289064
void IThinkHLCPlayer::EnterLineRespawn()
{
}

// 0x80289068
void IThinkHLCPlayer::StepLineRespawn(float dt)
{
    ShowAnim(HLC_ANIM_LINE_IDLE);
}

// 0x802890B0
void IThinkHLCPlayer::EnterTreadWater()
{
    HLCPlayer* player = GetHLCPlayer();
    m_velocity = g_origin;
    m_treadTime = player->m_entryTreadTime;
    m_isTreadingWater = false;
}

// 0x802890E4
// A press treads water for a while (the computer keeps on while it heads for a line); else it falls
void IThinkHLCPlayer::StepTreadWater(float dt)
{
    HLCPlayer* player = GetHLCPlayer();
    if (IsPadControlled()) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0 && WasPressed(pad, HLC_ACTION_BUTTON) > 0) {
            m_treadTime = player->m_treadTime;
        }
    } else {
        IThinkHLCLine* line = HLC_GetPart<IThinkHLCLine>(m_swimTarget);
        if (line != 0) {
            m_treadTime = player->m_treadTime;
            RwMatrixTag* matrix = RwFrameGetLTM(GetHLCPlayer()->m_frame);
            m_stick.x = Clamp(line->GetPosition().x - matrix->pos.x, g_HLC_swimStickMin, g_HLC_swimStickMax);
        }
    }
    bool swimming = m_treadTime > 0.0f;
    if (swimming && !m_isTreadingWater) {
        CallScript("OnTreadWater", 0, 0);
        m_isTreadingWater = true;
    }
    if (!swimming && m_isTreadingWater) {
        CallScript("OnFreeFall", 0, 0);
        m_isTreadingWater = false;
    }
    if (m_stick.x == 0.0f || (m_stick.x > 0.0f && m_velocity.x < 0.0f) ||
        (m_stick.x < 0.0f && m_velocity.x > 0.0f)) {
        if (m_velocity.x < 0.0f) {
            m_velocity.x = MinFloat(m_velocity.x - dt * (m_velocity.x * player->m_waterDrag), g_HLC_leftDriftStop);
        }
        if (m_velocity.x > 0.0f) {
            m_velocity.x = MaxFloat(m_velocity.x - dt * (m_velocity.x * player->m_waterDrag), g_HLC_rightDriftStop);
        }
    }
    if (0.0f != m_stick.x) {
        float maxSpeed;
        float accel;
        if (swimming) {
            maxSpeed = player->m_swimMaxSpeed;
            accel = player->m_swimAccel;
        } else {
            maxSpeed = player->m_fallSteerMaxSpeed;
            accel = player->m_fallSteerAccel;
        }
        m_velocity.x = Clamp(dt * (accel * m_stick.x) + m_velocity.x, -maxSpeed, maxSpeed);
    }
    if (swimming) {
        m_velocity.y = MinFloat(m_velocity.y - dt * (m_velocity.y * player->m_treadFallDrag),
                                -player->m_treadSinkSpeed);
    } else {
        m_velocity.y = Clamp(m_velocity.y - player->m_fallAccel * dt, -player->m_maxFallSpeed, g_HLC_fallStop);
    }
    Vector3 next = HLC_GetWorldPosition(GetHLCPlayer()) + m_velocity * dt;
    next = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(next, g_origin, true, &m_velocity, true, true);
    SetPosition(next);
    m_animController.BeginUpdate(player->m_animate);
    if (m_anims[HLC_ANIM_LINE_LOAD].m_lastWeight > 0.0f) {
        m_animController.FadeOutAll(0.01f);
    }
    m_anims[HLC_ANIM_SWIM_TREAD_WATER].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80289714
void IThinkHLCPlayer::EnterBlowAway()
{
}

// 0x80289718
void IThinkHLCPlayer::StepBlowAway(float dt)
{
    HLCPlayer* player = GetHLCPlayer();
    SetPosition(HLC_GetWorldPosition(GetHLCPlayer()) + m_velocity * dt);
    m_animController.BeginUpdate(player->m_animate);
    m_anims[HLC_ANIM_BLOW_AWAY].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x802898FC
void IThinkHLCPlayer::EnterAILineWanderingDumb()
{
    PickWanderTarget();
}

// 0x80289AE8
void IThinkHLCPlayer::StepAILineWanderingDumb(float dt)
{
    if (SteerTowards(m_aiTarget, Vector2f(0.5f, 0.5f), true, Vector2f(0.3f, 0.3f)) < 0.2f) {
        PickWanderTarget();
    }
    StepLineAttached(dt);
}

// 0x80289D88
void IThinkHLCPlayer::EnterAILineWanderingPersuingCheese()
{
    PickWanderTarget();
}

// 0x80289F74
// The same as wandering
void IThinkHLCPlayer::StepAILineWanderingPersuingCheese(float dt)
{
    if (SteerTowards(m_aiTarget, Vector2f(0.5f, 0.5f), true, Vector2f(0.3f, 0.3f)) < 0.2f) {
        PickWanderTarget();
    }
    StepLineAttached(dt);
}

// 0x8028A214
void IThinkHLCPlayer::EnterAILineCheeseReaction()
{
    m_reactionTime = RandRange(GetHLCPlayer()->m_reactionTime.m_values[HLC_RANGE_MIN],
                               GetHLCPlayer()->m_reactionTime.m_values[HLC_RANGE_MAX]);
}

// 0x8028A29C
void IThinkHLCPlayer::StepAILineCheeseReaction(float dt)
{
}

// 0x8028A2A0
void IThinkHLCPlayer::EnterAILineCheeseMovement()
{
}

// 0x8028A2A4
void IThinkHLCPlayer::StepAILineCheeseMovement(float dt)
{
    Vector3 hang = HLC_GetPart<IThinkHLCLine>(m_targetLine)->GetHangPosition();
    Vector3 target = hang;
    target.z = m_lineZ;
    SteerTowards(target, Vector2f(1.0f, 1.0f), true, Vector2f(1.0f, 1.0f));
    StepLineAttached(dt);
}

// 0x8028A3DC
void IThinkHLCPlayer::EnterAILineEvadeSeaMines()
{
    m_isDodging = false;
}

// 0x8028A3E8
// Moves to the next lane when a sea mine is above it
void IThinkHLCPlayer::StepAILineEvadeSeaMines(float dt)
{
    HLCPlayer* player = GetHLCPlayer();
    HLCManager* managerObject = static_cast<HLCManager*>(GetObject(m_manager));
    IThink_HLC_Manager* manager = HLC_GetPart<IThink_HLC_Manager>(m_manager);
    if (!m_isDodging) {
        float reach = managerObject->m_mineHitRadius;
        Vector3 position = GetBonePosition(player->m_bones.m_hitBone);
        Vector3 top = position;
        top.y = top.y + 5.0f;
        for (int i = 0; i < manager->GetMineCount(); i++) {
            Vector3 mine = manager->GetMinePosition(i);
            if (position.x > mine.x - reach && position.x < mine.x + reach && mine.y > position.y && mine.y < top.y) {
                for (int j = 0; j < manager->GetLaneCount(); j++) {
                    float lane = manager->GetLaneX(j);
                    if (mine.x > lane - 0.2f && mine.x < 0.2f + lane) {
                        if (j - 1 >= 0) {
                            m_aiTarget = Vector3(manager->GetLaneX(j - 1), position.y, m_lineZ);
                            break;
                        }
                        if (j + 1 < manager->GetLaneCount()) {
                            m_aiTarget = Vector3(manager->GetLaneX(j + 1), position.y, m_lineZ);
                            break;
                        }
                    }
                }
                m_isDodging = true;
            }
        }
    }
    if (m_isDodging) {
        if (SteerTowards(m_aiTarget, Vector2f(1.0f, 1.0f), true, Vector2f(1.0f, 1.0f)) < 0.2f) {
            m_isDodging = false;
        }
    }
    StepLineAttached(dt);
}

// 0x8028A6F4
void IThinkHLCPlayer::EnterAILineEvadeHooking()
{
    m_isMovingAway = false;
}

// 0x8028A700
// Moves to the far side from the player that has its line loaded under it
void IThinkHLCPlayer::StepAILineEvadeHooking(float dt)
{
    IThinkHLCPlayer* other = static_cast<IThinkHLCPlayer*>(GetObject(m_hooker)->m_think);
    if (IsState(other->GetCurrentState(), "LineLoaded")) {
        if (!m_isMovingAway && IsNearX(HLC_GetWorldPosition(other->GetHLCPlayer()))) {
            RwMatrixTag* matrix = RwFrameGetLTM(GetHLCPlayer()->m_frame);
            m_aiTarget = Vector3(matrix->pos);
            Vector3 topLeft = HLC_GetPart<IThink_HLC_Manager>(m_manager)->GetTopLeft();
            Vector3 bottomRight = HLC_GetPart<IThink_HLC_Manager>(m_manager)->GetBottomRight();
            const Vector3& otherPosition = HLC_GetWorldPosition(other->GetHLCPlayer());
            if ((otherPosition.x - topLeft.x) / (bottomRight.x - topLeft.x) < 0.5f) {
                m_aiTarget.x = bottomRight.x;
            } else {
                m_aiTarget.x = topLeft.x;
            }
            m_isMovingAway = true;
        }
    } else {
        m_aiModeTime = 0.0f;
    }
    if (m_isMovingAway) {
        if (SteerTowards(m_aiTarget, Vector2f(1.0f, 1.0f), true, Vector2f(1.0f, 1.0f)) < 0.2f) {
            m_aiModeTime = 0.0f;
            m_isMovingAway = false;
        }
    }
    StepLineAttached(dt);
}

// 0x8028AB08
int gmfHLC_Player_IsAttachedToLine(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkHLCPlayer* part = static_cast<IThinkHLCPlayer*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_attachedLine.m_value != 0);
    return GM_OK;
}

// 0x8028AB8C
int gmfHLC_Player_GetCheesePoints(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkHLCPlayer* part = static_cast<IThinkHLCPlayer*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_cheesePoints);
    return GM_OK;
}

// 0x8028AC04
int gmfHLC_Player_SetCheesePoints(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(points, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkHLCPlayer* part = static_cast<IThinkHLCPlayer*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_cheesePoints = points;
    return GM_OK;
}

// 0x8028AC84
int gmfHLC_Player_Pause(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(pause, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkHLCPlayer* part = static_cast<IThinkHLCPlayer*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_isPaused = pause == 1;
    return GM_OK;
}

// 0x8028AD10
int gmfHLC_Player_GetAttachedLine(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThinkHLCPlayer* part = static_cast<IThinkHLCPlayer*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (GetObject(part->m_attachedLine) != 0) {
        GameObject* line = GetObject(part->m_attachedLine);
        a_thread->PushUser(line->m_script->GetUserObject());
    }
    return GM_OK;
}

gmFunctionEntry s_HLC_PlayerLib[] = {
    {"HLC_Player_IsAttachedToLine", gmfHLC_Player_IsAttachedToLine},
    {"HLC_Player_GetCheesePoints", gmfHLC_Player_GetCheesePoints},
    {"HLC_Player_SetCheesePoints", gmfHLC_Player_SetCheesePoints},
    {"HLC_Player_Pause", gmfHLC_Player_Pause},
    {"HLC_Player_GetAttachedLine", gmfHLC_Player_GetAttachedLine},
};

// 0x8028AE20
void BindHLCPlayerLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_HLC_PlayerLib, ARRAY_SIZE(s_HLC_PlayerLib));
}
