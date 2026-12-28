// Hook, Line & Cheddar: The fishing line's think part: a state machine that lets a player get on,
// steer, load and release, brings players back, and runs the cheese and gold lines. With the
// scripts' functions for a line.
// The file name is made up (the original's isn't known). IThinkHLCLine (its state table's name) is
// real, and the gmf functions are named after their script functions; the other names are made up.
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCLine.h"
#include "engine/camera/CameraModeUtil.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCManager.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCLine.h"
#include "game/minigames/bonus/hooklineandcheddar/IThink_HLC_Manager.h"
#include "game/effects/FxP2P.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmVector3Lib.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/VectorSet.h"
#include "engine/math/Vector3Normalize.h"

inline Vector3 operator+(const RwV3d& a_first, const Vector3& a_second) {
    return Vector3(a_first.x + a_second.x, a_first.y + a_second.y, a_first.z + a_second.z);
}

extern signed char g_p2pStateFlag;

inline Vector3::Vector3() {}

// Limits: the reeling sound's volume, where speeds stop and the fades
#pragma explicit_zero_data on
float g_HLC_reelVolumeXMin = 0.0f;
float g_HLC_reelVolumeXMax = 1.0f;
float g_HLC_reelVolumeYMin = 0.0f;
float g_HLC_reelVolumeYMax = 1.0f;
float g_HLC_sinkStop = 0.0f;
float g_HLC_riseStop = 0.0f;
float g_HLC_swingStop = 0.0f;
float g_HLC_loadUpStop = 0.0f;
float g_HLC_loadDownStop = 0.0f;
float g_HLC_respawnStop = 0.0f;
float g_HLC_fadeOutMin = 0.0f;
float g_HLC_fadeOutMax = 1.0f;
float g_HLC_safetyFadeMin = 0.0f;
float g_HLC_safetyFadeMax = 1.0f;
float g_HLC_safetyStop = 0.0f;
float g_HLC_goldFadeMin = 0.0f;
float g_HLC_goldFadeMax = 1.0f;
#pragma explicit_zero_data off

// 0x80276FC0
// The first line made also makes the states
IThinkHLCLine::IThinkHLCLine() : IThink(0, UPDATE_BY_OWNER, 0) {
    m_offScreenSteps = 0;
    m_depth = 0.0f;
    m_z = 0.0f;
    m_hangOffset = g_origin;
    m_secondGizmoOffset = g_origin;
    m_timeSinceDetach = 0.0f;
    m_steerSpeed = 0.0f;
    m_velocity = g_origin;
    m_swayTime = 0.0f;
    m_isGentleLanding = false;
    m_dropScale = 0.0f;
    m_startPosition = g_origin;
    m_isSwingingBack = false;
    m_charge = 0.0f;
    m_isHooking = false;
    m_fadeTime = 0.0f;
    m_pauseTime = 0.0f;
    m_pauseDuration = 0.0f;
    m_reelSound = 0;
    m_chargeSound = 0;
    m_isPaused = false;
    m_isCheeseTaken = false;
    m_manager.m_value = 0;
    m_player.m_value = 0;
    m_lastPlayer.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThinkHLCLine")) == 0) {
        def = table->CreateDef("IThinkHLCLine", 0);
        typedef IThinkHLCLine Self;
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState("PlayerAttaching", new FSMState("PlayerAttaching",
                                                      (FSMBegin)&Self::EnterPlayerAttaching, 0,
                                                      (FSMStep)&Self::StepPlayerAttaching));
        def->AddState("PlayerAttached", new FSMState("PlayerAttached",
                                                     (FSMBegin)&Self::EnterPlayerAttached, 0,
                                                     (FSMStep)&Self::StepPlayerAttached));
        def->AddState("PlayerLoadingMoveDownWait", new FSMState("PlayerLoadingMoveDownWait",
                                                                (FSMBegin)&Self::EnterPlayerLoadingMoveDownWait, 0,
                                                                (FSMStep)&Self::StepPlayerLoadingMoveDownWait));
        def->AddState("PlayerLoadingMoveUp", new FSMState("PlayerLoadingMoveUp",
                                                          (FSMBegin)&Self::EnterPlayerLoadingMoveUp, 0,
                                                          (FSMStep)&Self::StepPlayerLoadingMoveUp));
        def->AddState("PlayerLoadingMoveDown", new FSMState("PlayerLoadingMoveDown",
                                                            (FSMBegin)&Self::EnterPlayerLoadingMoveDown, 0,
                                                            (FSMStep)&Self::StepPlayerLoadingMoveDown));
        def->AddState("PlayerLoaded", new FSMState("PlayerLoaded",
                                                   (FSMBegin)&Self::EnterPlayerLoaded, 0,
                                                   (FSMStep)&Self::StepPlayerLoaded));
        def->AddState("PlayerLoadedRelease", new FSMState("PlayerLoadedRelease",
                                                          (FSMBegin)&Self::EnterPlayerLoadedRelease, 0,
                                                          (FSMStep)&Self::StepPlayerLoadedRelease));
        def->AddState("PlayerDetachedMoveUp", new FSMState("PlayerDetachedMoveUp",
                                                           (FSMBegin)&Self::EnterPlayerDetachedMoveUp, 0,
                                                           (FSMStep)&Self::StepPlayerDetachedMoveUp));
        def->AddState("PlayerRespawn", new FSMState("PlayerRespawn",
                                                    (FSMBegin)&Self::EnterPlayerRespawn, 0,
                                                    (FSMStep)&Self::StepPlayerRespawn));
        def->AddState("FadeOut", new FSMState("FadeOut",
                                              (FSMBegin)&Self::EnterFadeOut, 0,
                                              (FSMStep)&Self::StepFadeOut));
        def->AddState("SafetyFadeIn", new FSMState("SafetyFadeIn",
                                                   (FSMBegin)&Self::EnterSafetyFadeIn, 0,
                                                   (FSMStep)&Self::StepSafetyFadeIn));
        def->AddState("SafetyPosition", new FSMState("SafetyPosition",
                                                     (FSMBegin)&Self::EnterSafetyPosition, 0,
                                                     (FSMStep)&Self::StepSafetyPosition));
        def->AddState("SafetyPause", new FSMState("SafetyPause",
                                                  (FSMBegin)&Self::EnterSafetyPause, 0,
                                                  (FSMStep)&Self::StepSafetyPause));
        def->AddState("SafetyLeave", new FSMState("SafetyLeave",
                                                  (FSMBegin)&Self::EnterSafetyLeave, 0,
                                                  (FSMStep)&Self::StepSafetyLeave));
        def->AddState("CheeseEntryEffect", new FSMState("CheeseEntryEffect",
                                                        (FSMBegin)&Self::EnterCheeseEntryEffect, 0,
                                                        (FSMStep)&Self::StepCheeseEntryEffect));
        def->AddState("CheeseIdle", new FSMState("CheeseIdle",
                                                 (FSMBegin)&Self::EnterCheeseIdle, 0,
                                                 (FSMStep)&Self::StepCheeseIdle));
        def->AddState("GoldFadeIn", new FSMState("GoldFadeIn",
                                                 (FSMBegin)&Self::EnterGoldFadeIn, 0,
                                                 (FSMStep)&Self::StepGoldFadeIn));
        def->AddState("GoldMoveUp", new FSMState("GoldMoveUp",
                                                 (FSMBegin)&Self::EnterGoldMoveUp, 0,
                                                 (FSMStep)&Self::StepGoldMoveUp));
    } else {
        def->m_refCount++;
    }
    Init(def);
}

// 0x80278438
IThinkHLCLine::~IThinkHLCLine() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThinkHLCLine");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThinkHLCLine");
    }
}

// 0x80278568
IThink* CreateIThinkHLCLine(GameObject* a_object, ObjectData* a_data) {
    IThinkHLCLine* part = (IThinkHLCLine*)MemAlloc(sizeof(IThinkHLCLine), 0);
    new (part) IThinkHLCLine;
    part->SetOwner(a_object);
    BindHLCLineLib(g_scriptMachine);
    return part;
}

// 0x802785D4
void IThinkHLCLine::Release() {
    this->~IThinkHLCLine();
    MemFree(this);
}

// 0x80278618
void IThinkHLCLine::Update(float dt) {
    if (!m_isPaused) {
        m_timeSinceDetach += dt;
        m_swayTime += dt;
        m_fadeTime += dt;
        m_pauseTime += dt;
        m_lastVelocity = m_velocity;
        UpdateSounds();
        StepState(dt);
    }
}

// 0x802786B8
// Draws the line with its effect from its hang point to the top of the screen, in the line's tint
void IThinkHLCLine::DrawLine(IRender* a_render) {
    HLCLine* line = static_cast<HLCLine*>(a_render->IComponent::m_owner);
    IThinkHLCLine* part = static_cast<IThinkHLCLine*>(line->m_think);
    FxP2P* effect = line->m_lineEffect;
    g_p2pStateFlag = -1;
    IRender* render = line->m_render;
    RwRGBA white;
    white.red = 255;
    white.green = 255;
    white.blue = 255;
    white.alpha = 255;
    RwRGBA black;
    black.red = 0;
    black.green = 0;
    black.blue = 0;
    black.alpha = 0;
    if (render != 0 && render->IsTinted()) {
        white = *(RwRGBA*)line->m_render->m_tint;
    }
    effect->SetColors(&white, &white, &black);
    const Vector3& start = part->GetPosition();
    effect->SetStart((const RwV3d*)&start);
    const Vector3& end = part->GetTopPosition();
    effect->SetEnd((const RwV3d*)&end);
    effect->Update(0.01f);
    effect->Draw();
    g_p2pStateFlag = 0;
}

// 0x802787E8
// Finds its manager and puts it where its kind of line starts
bool IThinkHLCLine::Activate() {
    HLCLine* line = GetLineObject();
    m_manager = line->m_world->FindObject(line->m_managerName.CStr());
    GetManager()->AddLine(line);
    m_depth = RandRange(GetManagerObject()->m_minDepth, GetManagerObject()->m_maxDepth);
    m_z = GetManager()->ScreenToWorld(m_depth, Vector3(0.5f, 0.5f, 0.0f)).z;
    m_swayTime = RandRange(0.0f, 3.1415927f);
    if (line->m_kind == HLC_LINE_CHEESE) {
        float x = RandRange(GetManagerObject()->m_playAreaLeft, GetManagerObject()->m_playAreaRight);
        float y = RandRange(GetManagerObject()->m_playAreaTop, 0.5f);
        SetPositionXY(GetManager()->ScreenToWorld(m_depth, Vector3(x, y, 0.0f)));
        ChangeState("CheeseEntryEffect");
    } else if (line->m_kind == HLC_LINE_SAFETY) {
    } else if (line->m_kind == HLC_LINE_GOLD) {
        float x = RandRange(GetManagerObject()->m_playAreaLeft, GetManagerObject()->m_playAreaRight);
        SetPositionXY(GetManager()->ScreenToWorld(m_depth, Vector3(x, 1.1f, 0.0f)));
        ChangeState("GoldFadeIn");
    }
    return true;
}

// 0x80278B28
void IThinkHLCLine::Deactivate() {
    GetManager()->RemoveLine(IComponent::m_owner);
}

// 0x80278B5C
void IThinkHLCLine::CallScript(const String& a_name, GameObject* a_first, GameObject* a_second) {
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_name.CStr(), &script->m_table, script->GetUserObject(), false)) {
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

// 0x80278E40
void IThinkHLCLine::CallScriptWithInt(const String& a_name, GameObject* a_object, int a_value) {
    IScript* script = IComponent::m_owner->m_script;
    if (gmCallScript::BeginObject(a_name.CStr(), &script->m_table, script->GetUserObject(), false)) {
        if (a_object != 0) {
            gmCallScript::AddParamUser(a_object->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::AddParamInt(a_value);
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x80279100
HLCManager* IThinkHLCLine::GetManagerObject() {
    return static_cast<HLCManager*>(GetObject(m_manager));
}

// 0x80279138
IThink_HLC_Manager* IThinkHLCLine::GetManager() {
    GameObject* object = GetObject(m_manager);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThink_HLC_Manager*>(object->m_think);
}

// 0x80279184
GameObject* IThinkHLCLine::GetPlayerObject(bool a_current) {
    const GameObjectHandle& handle = a_current ? m_player : m_lastPlayer;
    return GetObject(handle);
}

// 0x802791D0
IThinkHLCPlayer* IThinkHLCLine::GetPlayer(bool a_current) {
    const GameObjectHandle& handle = a_current ? m_player : m_lastPlayer;
    GameObject* object = GetObject(handle);
    if (object == 0) {
        return 0;
    }
    return static_cast<IThinkHLCPlayer*>(object->m_think);
}

// 0x80279230
bool IThinkHLCLine::CheckOffScreen() {
    GameObject* object = IComponent::m_owner;
    IRender* model = object->m_render;
    unsigned int frame = object->m_world->m_drawFrame;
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

// 0x8027929C
bool IThinkHLCLine::HasPlayer() {
    return m_player.m_value != 0;
}

// 0x802792B0
bool IThinkHLCLine::CanAttach() {
    if (m_player.m_value != 0) {
        return false;
    }
    if (IsState((*this).GetCurrentState(), "FadeOut") || IsState((*this).GetNextState(), "FadeOut")) {
        return false;
    }
    if (IsHooking()) {
        return false;
    }
    if (IsState((*this).GetCurrentState(), "CheeseEntryEffect") ||
        IsState((*this).GetNextState(), "CheeseEntryEffect")) {
        return false;
    }
    return true;
}

// 0x80279480
void IThinkHLCLine::AttachPlayer(GameObject* a_player, bool a_attached, bool a_respawn) {
    HLCLine* line = GetLineObject();
    m_player = a_player;
    // Told to the script: 0 put on by code, 1 a gentle landing, 2 a fast one
    int landingType = 0;
    if (line->m_kind == HLC_LINE_CHEESE) {
        m_isCheeseTaken = true;
    }
    if (a_respawn) {
        ChangeState("PlayerRespawn");
    } else if (a_attached) {
        ChangeState("PlayerAttached");
    } else {
        IThinkHLCPlayer* part = HLC_GetPart<IThinkHLCPlayer>(m_player);
        landingType = part->IsTreading() ? 1 : 2;
        ChangeState("PlayerAttaching");
    }
    CallScriptWithInt("OnPlayerAttach", a_player, landingType);
}

// 0x80279648
void IThinkHLCLine::DetachPlayer(bool a_fade) {
    CallScript("OnPlayerDetach", GetPlayerObject(true), 0);
    m_lastPlayer = m_player;
    m_player.m_value = 0;
    m_timeSinceDetach = 0.0f;
    ChangeState(a_fade ? "FadeOut" : "PlayerDetachedMoveUp");
}

// 0x80279740
float IThinkHLCLine::GetTimeSinceDetach() {
    return m_timeSinceDetach;
}

// 0x80279748
void IThinkHLCLine::AddHookedPlayer(GameObject* a_player) {
    GameObjectHandle handle(a_player);
    if (m_hookedPlayers.Find(handle) == -1) {
        m_hookedPlayers.Add(handle);
    }
}

// 0x80279808
void IThinkHLCLine::RemoveHookedPlayer(GameObject* a_player) {
    m_hookedPlayers.Remove(GameObjectHandle(a_player));
}

// 0x802798C4
int IThinkHLCLine::GetHookedPlayerCount() {
    return m_hookedPlayers.m_size;
}

// 0x802798CC
bool IThinkHLCLine::IsHooking() {
    return m_isHooking != 0;
}

// 0x802798E0
bool IThinkHLCLine::IsLoading() {
    if (IsState((*this).GetCurrentState(), "PlayerLoadingMoveUp") ||
        IsState((*this).GetCurrentState(), "PlayerLoadingMoveDownWait") ||
        IsState((*this).GetCurrentState(), "PlayerLoadingMoveDown") ||
        IsState((*this).GetCurrentState(), "PlayerLoaded")) {
        return true;
    }
    return false;
}

// 0x80279A7C
bool IThinkHLCLine::CanLoad() {
    if (IsLoading()) {
        return false;
    }
    if (IsState((*this).GetCurrentState(), "PlayerRespawn")) {
        return false;
    }
    return true;
}

// 0x80279C8C
void IThinkHLCLine::StartLoading() {
    if (GetHeightAboveBottom() >= 1.0f) {
        ChangeState("PlayerLoadingMoveDownWait");
    } else {
        ChangeState("PlayerLoadingMoveUp");
    }
}

// 0x80279D4C
void IThinkHLCLine::ReleaseCharged(float a_chargeTime) {
    HLCLine* line = GetLineObject();
    CallScript("OnPlayerDetach", GetPlayerObject(true), 0);
    m_lastPlayer = m_player;
    m_player.m_value = 0;
    m_timeSinceDetach = 0.0f;
    float low = line->m_chargeRange.m_values[HLC_RANGE_MIN];
    float high = line->m_chargeRange.m_values[HLC_RANGE_MAX];
    if (a_chargeTime <= low) {
        m_charge = 0.0f;
    } else if (a_chargeTime >= high) {
        m_charge = 1.0f;
    } else {
        m_charge = (a_chargeTime - low) / (high - low);
    }
    m_isHooking = a_chargeTime >= line->m_hookCharge;
    if (m_isHooking) {
        CallScript("OnLoadReleaseHooking", GetPlayerObject(false), 0);
    }
    ChangeState("PlayerLoadedRelease");
}

// 0x80279F14
float IThinkHLCLine::GetHeightAboveBottom() {
    HLCManager* manager = static_cast<HLCManager*>(GetManagerObject());
    Vector3 bottom = HLC_GetPart<IThink_HLC_Manager>(m_manager)
                         ->ScreenToWorld(m_depth, Vector3(0.0f, manager->m_playAreaBottom, 0.0f));
    Vector3 hang = GetHangPosition();
    return fabsf(hang.y - bottom.y);
}

// 0x80279FFC
// Keeps its own z
void IThinkHLCLine::SetPositionXY(const Vector3& a_position) {
    HLCLine* line = GetLineObject();
    HLCAlignedMatrix matrix = line->GetMatrix();
    Vector3 position(a_position.x, a_position.y, m_z);
    matrix.pos.x = position.x;
    matrix.pos.y = position.y;
    matrix.pos.z = position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(line->m_frame, &matrix, 0);
}

// 0x8027A0E0
Vector3 IThinkHLCLine::GetPosition() {
    Vector3 position(RwFrameGetLTM(IComponent::m_owner->m_frame)->pos);
    return position;
}

// 0x8027A12C
Vector3 IThinkHLCLine::GetHangPosition() {
    return RwFrameGetLTM(IComponent::m_owner->m_frame)->pos + m_hangOffset;
}

// 0x8027A19C
float IThinkHLCLine::GetDepth(bool a_fromCamera) {
    return a_fromCamera ? m_depth : m_z;
}

// 0x8027A1B4
bool IThinkHLCLine::HasCheese() {
    if (GetLineObject()->m_kind != HLC_LINE_CHEESE) {
        return false;
    }
    return !m_isCheeseTaken;
}

// 0x8027A1DC
bool IThinkHLCLine::IsComingToSafety() {
    if (IsState((*this).GetCurrentState(), "SafetyFadeIn") ||
        IsState((*this).GetCurrentState(), "SafetyPosition") ||
        IsState((*this).GetCurrentState(), "SafetyPause")) {
        return true;
    }
    return false;
}

// 0x8027A320
void IThinkHLCLine::StartSafety(float a_duration, const Vector3& a_position) {
    SetPositionXY(a_position);
    m_pauseDuration = a_duration;
    ChangeState("SafetyFadeIn");
}

// 0x8027A468
bool IThinkHLCLine::HasWarned(const GameObjectHandle& a_handle) {
    return m_warnedPlayers.Find(a_handle) != -1;
}

// 0x8027A4C8
void IThinkHLCLine::AddWarned(const GameObjectHandle& a_handle) {
    if (m_warnedPlayers.Find(a_handle) == -1) {
        m_warnedPlayers.Add(a_handle);
    }
}

// 0x8027A58C
Vector3 IThinkHLCLine::GetTopPosition() {
    Vector3 screen = HLC_GetPart<IThink_HLC_Manager>(m_manager)->WorldToScreen(GetPosition());
    screen.y = -0.2f;
    return HLC_GetPart<IThink_HLC_Manager>(m_manager)->ScreenToWorld(m_depth, screen);
}

static inline void AddVectors(Vector3& a_sum, const RwV3d& a_first, const Vector3& a_second) {
    SetVector(a_sum, a_first.x + a_second.x, a_first.y + a_second.y, a_first.z + a_second.z);
}

// A speed after dt of slowing down
static inline float ApplyDrag(float a_speed, float a_drag, float dt) {
    return a_speed - dt * (a_speed * a_drag);
}

// How loud the reeling is for an amount of stick (below 0.5 it's always 0.2)
static inline float ReelVolume(float a_input) {
    if (a_input < 0.5f) {
        return 0.2f;
    }
    return a_input;
}

// 0x8027A6AC
// The stick's direction picks a top speed and a reel pitch (blended between the eight). The line
// speeds up that way and slows down by its drag
Vector3 IThinkHLCLine::Steer(float dt, bool a_noY) {
    HLCLine* line = GetLineObject();
    GameObject* player = GetObject(m_player);  // not used
    const Vector3& stick = HLC_GetPart<IThinkHLCPlayer>(m_player)->GetStick();
    Vector3 input = stick;
    Vector3 velocity = m_velocity;
    if (a_noY) {
        input.y = 0.0f;
        velocity.y = 0.0f;
    }
    if (fabsf(input.x) > 0.05f || fabsf(input.y) > 0.05f) {
        float angle = atan2f(input.x, input.y);
        float absAngle = fabsf(angle);
        float step = 0.78539819f;
        int sector = (int)(absAngle / step);
        float frac = absAngle - sector * step;
        int from;
        int to;
        float fraction;
        if (angle > 0.0f) {
            from = sector;
            to = sector + 1;
            fraction = 1.0f - frac / step;
        } else {
            int half = (int)(3.1415927f / step);
            from = half + (half - sector);
            to = from--;
            if (to > half * 2 - 1) {
                to = 0;
            }
            fraction = frac / step;
        }
        m_steerSpeed = Lerp(line->m_steerSpeeds.m_values[to], line->m_steerSpeeds.m_values[from],
                            fraction) * Length(input);
        Vector3 direction(input.x, input.y, input.z);
        SetUnitLength(direction);
        direction *= m_steerSpeed * Length(input);
        velocity += direction * line->m_steerAccel * dt;
        if (Length(velocity) > m_steerSpeed) {
            SetUnitLength(velocity);
            velocity *= m_steerSpeed;
        }
        float pitch = Lerp(line->m_reelPitches.m_values[to], line->m_reelPitches.m_values[from], fraction);
        if (fabsf(pitch) > 0.02f) {
            if (m_reelSound == 0) {
                m_reelSound = line->GetOrCreateSound()
                            ->Play(HLC_GetPart<IThinkHLCPlayer>(m_player)->m_soundPrefix + "reel", false, 0.0f);
            }
            float volume;
            if (fabsf(input.x) > fabsf(input.y)) {
                float volumeX = ReelVolume(fabsf(input.x));
                volume = volumeX < g_HLC_reelVolumeXMin
                             ? g_HLC_reelVolumeXMin
                             : (volumeX > g_HLC_reelVolumeXMax ? g_HLC_reelVolumeXMax : volumeX);
            } else {
                float volumeY = ReelVolume(fabsf(input.y));
                volume = volumeY < g_HLC_reelVolumeYMin
                             ? g_HLC_reelVolumeYMin
                             : (volumeY > g_HLC_reelVolumeYMax ? g_HLC_reelVolumeYMax : volumeY);
            }
            if (m_reelSound != 0) {
                m_reelSound->SetPitch(pitch);
                m_reelSound->SetVolume(volume);
            }
        } else if (m_reelSound != 0) {
            m_reelSound->Stop(0.15f, false);
            m_reelSound = 0;
        }
    } else if (m_reelSound != 0) {
        m_reelSound->Stop(0.15f, false);
        m_reelSound = 0;
    }
    if (0.0f != velocity.x) {
        float slowed = ApplyDrag(velocity.x, line->m_steerDrag, dt);
        velocity.x = slowed < -m_steerSpeed ? -m_steerSpeed : (slowed > m_steerSpeed ? m_steerSpeed : slowed);
    }
    if (velocity.y < 0.0f) {
        velocity.y = ApplyDrag(velocity.y, line->m_steerDrag, dt);
        velocity.y = velocity.y < g_HLC_sinkStop ? velocity.y : g_HLC_sinkStop;
    }
    if (velocity.y > 0.0f) {
        velocity.y = ApplyDrag(velocity.y, line->m_steerDrag, dt);
        velocity.y = velocity.y > g_HLC_riseStop ? velocity.y : g_HLC_riseStop;
    }
    Vector3 position;
    AddVectors(position, HLC_GetWorldPosition(IComponent::m_owner), velocity * dt);
    if (a_noY) {
        m_velocity.x = velocity.x;
    } else {
        m_velocity = velocity;
    }
    return position;
}

// 0x8027B148
// Stops the reeling sound once there's no player, and plays the charging sound while it's loaded
void IThinkHLCLine::UpdateSounds() {
    GameObject* object = IComponent::m_owner;
    if (HLC_GetPart<IThinkHLCPlayer>(m_player) == 0) {
        if (m_reelSound != 0) {
            m_reelSound->Stop(0.15f, false);
            m_reelSound = 0;
        }
    } else if (IsState((*this).GetCurrentState(), "PlayerLoaded")) {
        if (m_chargeSound == 0) {
            m_chargeSound = object->GetOrCreateSound()
                        ->Play(HLC_GetPart<IThinkHLCPlayer>(m_player)->m_soundPrefix + "charge", false, 0.0f);
        }
    } else if (m_chargeSound != 0) {
        m_chargeSound->Stop(0.15f, false);
        m_chargeSound = 0;
    }
}

// 0x8027B304
// It drops under the player's weight
void IThinkHLCLine::EnterPlayerAttaching() {
    HLCLine* line = GetLineObject();
    m_startPosition = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(GetPosition(), m_hangOffset, true, 0,
                                                                                 false, false);
    SetPositionXY(m_startPosition);
    m_isGentleLanding = HLC_GetPart<IThinkHLCPlayer>(m_player)->IsTreading();
    const HLCLineFall* fall = m_isGentleLanding ? &line->m_gentleFall : &line->m_fastFall;
    Vector3 screen = HLC_GetPart<IThink_HLC_Manager>(m_manager)->WorldToScreen(GetHangPosition());
    float speed;
    if (screen.y > 0.5f) {
        screen.y = 2.0f * (screen.y - 0.5f);
        m_dropScale = 1.0f - screen.y;
        speed = Greater(fall->m_values[HLC_FALL_DROP_SPEED] * m_dropScale, fall->m_values[HLC_FALL_MIN_DROP_SPEED]);
    } else {
        speed = fall->m_values[HLC_FALL_DROP_SPEED];
    }
    m_velocity = Vector3(0.0f, -speed, 0.0f);
    m_lastVelocity = m_velocity;
    m_isSwingingBack = false;
}

// 0x8027B61C
// It drops, then swings back up; once it's back the player's on it
void IThinkHLCLine::StepPlayerAttaching(float dt) {
    HLCLine* line = GetLineObject();
    const HLCLineFall* fall = m_isGentleLanding ? &line->m_gentleFall : &line->m_fastFall;
    Vector3 position = Steer(dt, true);
    if (m_isSwingingBack) {
        if (position.y >= m_swingBackY) {
            m_velocity.y = Greater(m_velocity.y - dt * (m_velocity.y * fall->m_values[HLC_FALL_TOP_DRAG]),
                                   g_HLC_swingStop);
        } else {
            m_velocity.y += fall->m_values[HLC_FALL_SWING_ACCEL] * dt;
        }
    } else {
        m_velocity.y += fall->m_values[HLC_FALL_BRAKE_ACCEL] * dt;
    }
    if (m_velocity.y > 0.0f && m_lastVelocity.y <= 0.0f) {
        if (m_dropScale == 0.0f || m_dropScale > 0.5f) {
            m_swingBackY = position.y + fall->m_values[HLC_FALL_SWING_HEIGHT];
        } else {
            m_swingBackY = position.y + 0.5f * fall->m_values[HLC_FALL_SWING_HEIGHT];
        }
        m_swingBackY = Lesser(m_swingBackY, HLC_GetPart<IThink_HLC_Manager>(m_manager)->GetTopLeft().y);
        m_isSwingingBack = true;
    }
    position.y += m_velocity.y * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_riddenSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true,
                                                                          &m_velocity, false, false);
    SetPositionXY(position);
    HLC_GetPart<IThinkHLCPlayer>(m_player)->SetPosition(GetHangPosition());
    if (m_isSwingingBack && position.y >= m_swingBackY && m_velocity.y < 1.5f) {
        ChangeState("PlayerAttached");
        HLC_GetPart<IThinkHLCPlayer>(m_player)->GetFSM().SetState("LineAttached", true, 0.0f);
    }
}

// 0x8027BB28
void IThinkHLCLine::EnterPlayerAttached() {
}

// 0x8027BB2C
void IThinkHLCLine::StepPlayerAttached(float dt) {
    HLCLine* line = GetLineObject();
    Vector3 position = Steer(dt, false);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_riddenSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, &m_velocity,
                                                                          false, false);
    SetPositionXY(position);
    HLC_GetPart<IThinkHLCPlayer>(m_player)->SetPosition(GetHangPosition());
}

// 0x8027BDC0
void IThinkHLCLine::EnterPlayerLoadingMoveUp() {
    m_velocity.y = GetLineObject()->m_loadUp.m_values[HLC_LOAD_SPEED];
    m_startPosition = GetPosition();
}

// 0x8027BE18
// Loading: up a unit, slowing at the top
void IThinkHLCLine::StepPlayerLoadingMoveUp(float dt) {
    HLCLine* line = GetLineObject();
    if (HLC_GetPart<IThinkHLCPlayer>(m_player)->IsLoadNearlyDone()) {
        ChangeState("PlayerLoadingMoveDown");
    }
    Vector3 position = Steer(dt, true);
    if (position.y < 1.0f + m_startPosition.y) {
        m_velocity.y += line->m_loadUp.m_values[HLC_LOAD_ACCEL] * dt;
    } else {
        m_velocity.y =
            Greater(m_velocity.y - dt * (line->m_loadUp.m_values[HLC_LOAD_DRAG] * fabsf(m_velocity.y)),
                    g_HLC_loadUpStop);
    }
    position.y += m_velocity.y * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_riddenSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, &m_velocity,
                                                                          false, false);
    SetPositionXY(position);
    HLC_GetPart<IThinkHLCPlayer>(m_player)->SetPosition(GetHangPosition());
}

// 0x8027C1BC
void IThinkHLCLine::EnterPlayerLoadingMoveDownWait() {
    m_velocity.y = 0.0f;
}

// 0x8027C1C8
// Too low to go down for loading: steered sideways only, until the player's ready
void IThinkHLCLine::StepPlayerLoadingMoveDownWait(float dt) {
    HLCLine* line = GetLineObject();
    if (HLC_GetPart<IThinkHLCPlayer>(m_player)->IsLoadNearlyDone()) {
        ChangeState("PlayerLoadingMoveDown");
    }
    Vector3 position = Steer(dt, true);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_riddenSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, &m_velocity,
                                                                          true, false);
    SetPositionXY(position);
    HLC_GetPart<IThinkHLCPlayer>(m_player)->SetPosition(GetHangPosition());
}

// 0x8027C504
void IThinkHLCLine::EnterPlayerLoadingMoveDown() {
    m_velocity.y = GetLineObject()->m_loadDown.m_values[HLC_LOAD_SPEED];
    m_startPosition = GetPosition();
}

// 0x8027C55C
// Loading: down a unit, until it stops
void IThinkHLCLine::StepPlayerLoadingMoveDown(float dt) {
    HLCLine* line = GetLineObject();
    Vector3 position = Steer(dt, true);
    if (position.y > m_startPosition.y - 1.0f) {
        m_velocity.y -= line->m_loadDown.m_values[HLC_LOAD_ACCEL] * dt;
    } else {
        m_velocity.y =
            Lesser(m_velocity.y + dt * (line->m_loadDown.m_values[HLC_LOAD_DRAG] * fabsf(m_velocity.y)),
                   g_HLC_loadDownStop);
    }
    position.y += m_velocity.y * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_riddenSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, &m_velocity,
                                                                          false, false);
    SetPositionXY(position);
    HLC_GetPart<IThinkHLCPlayer>(m_player)->SetPosition(GetHangPosition());
    if (fabsf(m_velocity.y) < 0.05f) {
        ChangeState("PlayerLoaded");
        HLC_GetPart<IThinkHLCPlayer>(m_player)->GetFSM().SetState("LineLoaded", true, 0.0f);
    }
}

// 0x8027C948
void IThinkHLCLine::EnterPlayerLoaded() {
}

// 0x8027C94C
// Steered by the player while it charges
void IThinkHLCLine::StepPlayerLoaded(float dt) {
    HLCLine* line = GetLineObject();
    Vector3 position = Steer(dt, false);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_riddenSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, &m_velocity,
                                                                          false, false);
    SetPositionXY(position);
    HLC_GetPart<IThinkHLCPlayer>(m_player)->SetPosition(GetHangPosition());
}

// 0x8027CBE0
void IThinkHLCLine::EnterPlayerLoadedRelease() {
    m_velocity = g_origin;
}

// 0x8027CC00
// It shoots up, faster the longer it was charged
void IThinkHLCLine::StepPlayerLoadedRelease(float dt) {
    HLCLine* line = GetLineObject();
    float accel = Lerp(line->m_releaseMin.m_values[HLC_SPEEDUP_ACCEL], line->m_releaseMax.m_values[HLC_SPEEDUP_ACCEL],
                       m_charge);
    float maxSpeed = Lerp(line->m_releaseMin.m_values[HLC_SPEEDUP_MAX_SPEED],
                          line->m_releaseMax.m_values[HLC_SPEEDUP_MAX_SPEED], m_charge);
    m_velocity += Vector3(0.0f, accel, 0.0f) * dt;
    if (Length(m_velocity) > maxSpeed) {
        SetUnitLength(m_velocity);
        m_velocity *= maxSpeed;
    }
    SetPositionXY(HLC_GetWorldPosition(IComponent::m_owner) + m_velocity * dt);
}

// 0x8027D084
void IThinkHLCLine::EnterPlayerDetachedMoveUp() {
    m_velocity = g_origin;
}

// 0x8027D0A4
// Without a player: up and off the screen, then freed
void IThinkHLCLine::StepPlayerDetachedMoveUp(float dt) {
    HLCLine* line = GetLineObject();
    float accel = line->m_detachedRise.m_values[HLC_SPEEDUP_ACCEL];
    float maxSpeed = line->m_detachedRise.m_values[HLC_SPEEDUP_MAX_SPEED];
    m_velocity += Vector3(0.0f, accel, 0.0f) * dt;
    if (Length(m_velocity) > maxSpeed) {
        SetUnitLength(m_velocity);
        m_velocity *= maxSpeed;
    }
    Vector3 position = HLC_GetWorldPosition(IComponent::m_owner) + m_velocity * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_freeSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, 0, true, true);
    SetPositionXY(position);
    if (CheckOffScreen()) {
        QueueDestroy(line->m_world, line);
    }
}

// 0x8027D73C
void IThinkHLCLine::EnterPlayerRespawn() {
}

// 0x8027D740
// Bringing a player back: up to the top of the screen, then the player's on it
void IThinkHLCLine::StepPlayerRespawn(float dt) {
    HLCLine* line = GetLineObject();
    float accel = line->m_respawnRise.m_values[HLC_RISE_ACCEL];
    float maxSpeed = line->m_respawnRise.m_values[HLC_RISE_MAX_SPEED];
    float drag = line->m_respawnRise.m_values[HLC_RISE_DRAG];
    bool out = HLC_GetPart<IThink_HLC_Manager>(m_manager)->IsOutsidePlayArea(
        GetHangPosition(), HLC_GetPart<IThinkHLCPlayer>(m_player)->GetCollisionSize());
    if (out) {
        m_velocity += Vector3(0.0f, accel, 0.0f) * dt;
        if (Length(m_velocity) > maxSpeed) {
            SetUnitLength(m_velocity);
            m_velocity *= maxSpeed;
        }
    } else {
        m_velocity.y = Greater(m_velocity.y - dt * (m_velocity.y * drag), g_HLC_respawnStop);
    }
    Vector3 position = HLC_GetWorldPosition(IComponent::m_owner) + m_velocity * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_riddenSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, 0, true, true);
    SetPositionXY(position);
    HLC_GetPart<IThinkHLCPlayer>(m_player)->SetPosition(GetHangPosition());
    if (!out) {
        ChangeState("PlayerAttached");
        HLC_GetPart<IThinkHLCPlayer>(m_player)->CallScript("OnRespawnPlayerReady", 0, 0);
        HLC_GetPart<IThinkHLCPlayer>(m_player)->GetFSM().SetState("LineAttached", true, 0.0f);
    }
}

// 0x8027DFC0
void IThinkHLCLine::EnterFadeOut() {
    m_velocity = g_origin;
    m_fadeTime = 0.0f;
}

// 0x8027DFE8
// Fades out, then it's freed
void IThinkHLCLine::StepFadeOut(float dt) {
    HLCLine* line = GetLineObject();
    m_fadeTime = Clamp(m_fadeTime + dt, g_HLC_fadeOutMin, g_HLC_fadeOutMax);
    RwRGBA tint;
    tint.red = tint.green = tint.blue = 255;
    tint.alpha = (unsigned char)(255.0f * (1.0f - m_fadeTime));
    line->m_render->SetTint(true, (unsigned char*)&tint);
    if (m_fadeTime == 1.0f) {
        ChangeState("None");
        QueueDestroy(line->m_world, line);
    }
}

// 0x8027E18C
void IThinkHLCLine::EnterSafetyFadeIn() {
    m_fadeTime = 0.0f;
}

// 0x8027E198
// Fades in, then moves into position
void IThinkHLCLine::StepSafetyFadeIn(float dt) {
    HLCLine* line = GetLineObject();
    m_fadeTime = Clamp(m_fadeTime + dt, g_HLC_safetyFadeMin, g_HLC_safetyFadeMax);
    RwRGBA tint;
    tint.red = tint.green = tint.blue = 255;
    tint.alpha = (unsigned char)(255.0f * m_fadeTime);
    line->m_render->SetTint(true, (unsigned char*)&tint);
    if (m_fadeTime == 1.0f) {
        line->m_render->SetTint(false, (unsigned char*)&tint);
        ChangeState("SafetyPosition");
    }
}

// 0x8027E2B0
void IThinkHLCLine::EnterSafetyPosition() {
}

// 0x8027E2B4
// Moves up into the screen, then pauses
void IThinkHLCLine::StepSafetyPosition(float dt) {
    HLCLine* line = GetLineObject();
    float accel = line->m_safetyRise.m_values[HLC_RISE_ACCEL];
    float maxSpeed = line->m_safetyRise.m_values[HLC_RISE_MAX_SPEED];
    float drag = line->m_safetyRise.m_values[HLC_RISE_DRAG];
    bool out = HLC_GetPart<IThink_HLC_Manager>(m_manager)->IsOutsidePlayArea(GetPosition(), g_zeroVector2f);
    if (out) {
        m_velocity += Vector3(0.0f, accel, 0.0f) * dt;
        if (Length(m_velocity) > maxSpeed) {
            SetUnitLength(m_velocity);
            m_velocity *= maxSpeed;
        }
    } else {
        m_velocity.y = Greater(m_velocity.y - dt * (m_velocity.y * drag), g_HLC_safetyStop);
    }
    Vector3 position = HLC_GetWorldPosition(IComponent::m_owner) + m_velocity * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_freeSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, 0, true, true);
    SetPositionXY(position);
    if (!out && m_velocity.y <= 0.05f) {
        ChangeState("SafetyPause");
    }
}

// 0x8027E964
void IThinkHLCLine::EnterSafetyPause() {
    m_velocity = g_origin;
    m_pauseTime = 0.0f;
}

// 0x8027E98C
// Sways in place for the time it was given
void IThinkHLCLine::StepSafetyPause(float dt) {
    HLCLine* line = GetLineObject();
    Vector3 position = GetPosition();
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_freeSway);
    SetPositionXY(position);
    if (m_pauseTime >= m_pauseDuration) {
        ChangeState("SafetyLeave");
    }
}

// 0x8027EB68
void IThinkHLCLine::EnterSafetyLeave() {
}

// 0x8027EB6C
// Up and off the screen again, then freed
void IThinkHLCLine::StepSafetyLeave(float dt) {
    HLCLine* line = GetLineObject();
    float accel = line->m_safetyLeave.m_values[HLC_SPEEDUP_ACCEL];
    float maxSpeed = line->m_safetyLeave.m_values[HLC_SPEEDUP_MAX_SPEED];
    m_velocity += Vector3(0.0f, accel, 0.0f) * dt;
    if (Length(m_velocity) > maxSpeed) {
        SetUnitLength(m_velocity);
        m_velocity *= maxSpeed;
    }
    Vector3 position = HLC_GetWorldPosition(IComponent::m_owner) + m_velocity * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_freeSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, 0, true, true);
    SetPositionXY(position);
    if (CheckOffScreen()) {
        QueueDestroy(line->m_world, line);
    }
}

// 0x8027F204
void IThinkHLCLine::EnterCheeseEntryEffect() {
}

// 0x8027F208
void IThinkHLCLine::StepCheeseEntryEffect(float dt) {
}

// 0x8027F20C
void IThinkHLCLine::EnterCheeseIdle() {
}

// 0x8027F210
// A cheese line sways where it is
void IThinkHLCLine::StepCheeseIdle(float dt) {
    HLCLine* line = GetLineObject();
    Vector3 position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, GetPosition(),
                                                                           &line->m_freeSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, 0, false,
                                                                          false);
    SetPositionXY(position);
}

// 0x8027F414
void IThinkHLCLine::EnterGoldFadeIn() {
    m_fadeTime = 0.0f;
}

// 0x8027F420
// A gold line fades in, then comes up
void IThinkHLCLine::StepGoldFadeIn(float dt) {
    HLCLine* line = GetLineObject();
    m_fadeTime = Clamp(m_fadeTime + dt, g_HLC_goldFadeMin, g_HLC_goldFadeMax);
    RwRGBA tint;
    tint.red = tint.green = tint.blue = 255;
    tint.alpha = (unsigned char)(255.0f * m_fadeTime);
    line->m_render->SetTint(true, (unsigned char*)&tint);
    if (m_fadeTime == 1.0f) {
        line->m_render->SetTint(false, (unsigned char*)&tint);
        ChangeState("GoldMoveUp");
    }
}

// 0x8027F538
void IThinkHLCLine::EnterGoldMoveUp() {
}

// 0x8027F53C
// A gold line rises, and is freed once it's left the top of the screen
void IThinkHLCLine::StepGoldMoveUp(float dt) {
    HLCLine* line = GetLineObject();
    float accel = line->m_goldRise.m_values[HLC_SPEEDUP_ACCEL];
    float maxSpeed = line->m_goldRise.m_values[HLC_SPEEDUP_MAX_SPEED];
    m_velocity += Vector3(0.0f, accel, 0.0f) * dt;
    if (Length(m_velocity) > maxSpeed) {
        SetUnitLength(m_velocity);
        m_velocity *= maxSpeed;
    }
    Vector3 position = HLC_GetWorldPosition(IComponent::m_owner) + m_velocity * dt;
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->AddSway(m_swayTime, position, &line->m_freeSway);
    position = HLC_GetPart<IThink_HLC_Manager>(m_manager)->KeepInPlayArea(position, m_hangOffset, true, 0, true, true);
    SetPositionXY(position);
    if (HLC_GetPart<IThink_HLC_Manager>(m_manager)->WorldToScreen(position).y < 0.5f && CheckOffScreen()) {
        QueueDestroy(line->m_world, line);
    }
}

// 0x8027FC38
// HLC_Line_SetPositionXY(position)
int gmfHLC_Line_SetPositionXY(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, position, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    if (object->GetType() != GOT_HLC_LINE) {
        return GM_EXCEPTION;
    }
    IThinkHLCLine* part = static_cast<IThinkHLCLine*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->SetPositionXY(*position);
    return GM_OK;
}

// 0x8027FDD0
// HLC_Line_SetGizmoOffset(which, offset): 0 is where the player hangs
int gmfHLC_Line_SetGizmoOffset(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(which, 0);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, offset, 1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    if (object->GetType() != GOT_HLC_LINE) {
        return GM_EXCEPTION;
    }
    IThinkHLCLine* part = static_cast<IThinkHLCLine*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (which == 0) {
        part->m_hangOffset = *offset;
    } else if (which == 1) {
        part->m_secondGizmoOffset = *offset;
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x8027FF10
// HLC_Line_BeginCheeseBehaviour(): a cheese line starts swaying
int gmfHLC_Line_BeginCheeseBehaviour(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    if (object->GetType() != GOT_HLC_LINE) {
        return GM_EXCEPTION;
    }
    IThinkHLCLine* part = static_cast<IThinkHLCLine*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->ChangeState("CheeseIdle");
    return GM_OK;
}

// 0x8027FFDC
// HLC_Line_Pause(pause)
int gmfHLC_Line_Pause(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(pause, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    if (object->GetType() != GOT_HLC_LINE) {
        return GM_EXCEPTION;
    }
    IThinkHLCLine* part = static_cast<IThinkHLCLine*>(object->m_think);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_isPaused = pause == 1;
    return GM_OK;
}

gmFunctionEntry s_HLC_LineLib[] = {
    {"HLC_Line_SetPositionXY", gmfHLC_Line_SetPositionXY},
    {"HLC_Line_SetGizmoOffset", gmfHLC_Line_SetGizmoOffset},
    {"HLC_Line_BeginCheeseBehaviour", gmfHLC_Line_BeginCheeseBehaviour},
    {"HLC_Line_Pause", gmfHLC_Line_Pause},
};

// 0x802800B4
void BindHLCLineLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_HLC_LineLib, ARRAY_SIZE(s_HLC_LineLib));
}
