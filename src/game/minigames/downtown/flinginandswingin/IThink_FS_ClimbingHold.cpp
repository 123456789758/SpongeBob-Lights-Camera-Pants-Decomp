// Flingin' & Swingin': A climbing hold's think part: the states Idle, SlingshotLoad and
// SlingshotRelease and their animations, and what the players and the hold manager ask a hold.
// The file name is made up (the original's isn't known). IThink_FS_ClimbingHold is real (its state
// table's name); the other names are made up.
#include "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHold.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/WaypointGraph.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "gmCallScript.h"

// Inline here as in the original
inline Vector3::Vector3() {}

// 0x8013A62C
IThink_FS_ClimbingHold::IThink_FS_ClimbingHold() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_linkedHold() {
    m_isTaken = false;
    m_waypoint = -1;
    m_stateTime = 0.0f;
    m_linkedHold.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    bool made = !(def = table->FindDef("IThink_FS_ClimbingHold"));
    if (made) {
        def = table->CreateDef("IThink_FS_ClimbingHold", 0);
        typedef IThink_FS_ClimbingHold Self;
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState("Idle", new FSMState("Idle",
                                           (FSMBegin)&Self::EnterIdle, 0,
                                           (FSMStep)&Self::StepIdle));
        def->AddState("SlingshotLoad",
                      new FSMState("SlingshotLoad",
                                   (FSMBegin)&Self::EnterSlingshotLoad, 0,
                                   (FSMStep)&Self::StepSlingshotLoad));
        def->AddState("SlingshotRelease",
                      new FSMState("SlingshotRelease",
                                   (FSMBegin)&Self::EnterSlingshotRelease, 0,
                                   (FSMStep)&Self::StepSlingshotRelease));
    } else {
        def->m_refCount++;
    }
    Init(def);
    m_animController.SetBlendTimes(0.1f, 0.1f);
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = SetUpAnims;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
}

// 0x8013AB8C
IThink_FS_ClimbingHold::~IThink_FS_ClimbingHold() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThink_FS_ClimbingHold");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThink_FS_ClimbingHold");
    }
}

// 0x8013ACB0
IThink_FS_ClimbingHold* CreateIThink_FS_ClimbingHold(GameObject* a_object, ObjectData* a_data) {
    IThink_FS_ClimbingHold* think = (IThink_FS_ClimbingHold*)MemAlloc(sizeof(IThink_FS_ClimbingHold), 0);
    new (think) IThink_FS_ClimbingHold;
    think->SetOwner(a_object);
    return think;
}

// 0x8013AD14
void IThink_FS_ClimbingHold::Release() {
    this->~IThink_FS_ClimbingHold();
    MemFree(this);
}

// 0x8013AD58
void IThink_FS_ClimbingHold::Update(float a_dt) {
    StepState(a_dt);
}

static inline WaypointGraph* GetWaypoints(const FSClimbingHold* a_hold) {
    WaypointGraph* waypoints = a_hold->m_world->m_waypoints;
    return waypoints;
}

// 0x8013AD7C
bool IThink_FS_ClimbingHold::Activate() {
    FSClimbingHold* hold = GetHold();
    m_waypoint = GetWaypoints(hold)->FindNearestWaypoint(&GetPosition(), 0, -1, true);
    if (hold->m_isSlingshot) {
        m_linkedHold = hold->m_world->FindObject(hold->m_linkedHoldName.CStr());
    }
    if (hold->m_animate != 0) {
        hold->m_animate->m_controller = &m_animController;
        SetState("Idle", true, 0.0f);
    }
    return true;
}

// 0x8013AE64
void IThink_FS_ClimbingHold::Deactivate() {
}

// 0x8013AE68
// The animation controller's setup callback
void IThink_FS_ClimbingHold::SetUpAnims(void* a_data) {
    IThink_FS_ClimbingHold* think = static_cast<IThink_FS_ClimbingHold*>(a_data);
    think->m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    think->m_anims[ANIM_IDLE].m_name = "Idle";
    think->m_anims[ANIM_IDLE].m_blendInTime = 0.01f;
    think->m_anims[ANIM_IDLE].m_fadeOutTime = 0.01f;
    think->m_anims[ANIM_SLINGSHOT_LOAD].m_flags = ANIM_BLEND_OUT_AFTER;
    think->m_anims[ANIM_SLINGSHOT_LOAD].m_name = "SlingshotLoad";
    think->m_anims[ANIM_SLINGSHOT_LOAD].m_blendInTime = 0.01f;
    think->m_anims[ANIM_SLINGSHOT_LOAD].m_blendOutTime = 0.01f;
    think->m_anims[ANIM_SLINGSHOT_RELEASE].m_flags = ANIM_BLEND_OUT_AFTER;
    think->m_anims[ANIM_SLINGSHOT_RELEASE].m_name = "SlingshotRelease";
    think->m_anims[ANIM_SLINGSHOT_RELEASE].m_blendInTime = 0.01f;
    think->m_anims[ANIM_SLINGSHOT_RELEASE].m_blendOutTime = 0.01f;
}

// 0x8013AF08
void IThink_FS_ClimbingHold::CallScript(const String& a_name, GameObject* a_first, GameObject* a_second,
                                        bool a_isDelayed) {
    IScript* script = GetHold()->m_script;
    if (gmCallScript::BeginObject(a_name.CStr(), &script->m_table, script->GetUserObject(), a_isDelayed)) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(a_first->GetOrCreateScript()->GetUserObject());
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(a_second->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)GetHold();
        gmCallScript::End();
    }
}

// 0x8013B1EC
Vector3 IThink_FS_ClimbingHold::GetPosition() {
    Vector3 position(RwFrameGetLTM(GetHold()->m_frame)->pos);
    return position;
}

// 0x8013B238
void IThink_FS_ClimbingHold::Take() {
    if (!m_isTaken) {
        m_isTaken = true;
    }
}

// 0x8013B250
bool IThink_FS_ClimbingHold::IsTaken() {
    return m_isTaken;
}

// 0x8013B258
int IThink_FS_ClimbingHold::GetWaypoint() {
    return m_waypoint;
}

// 0x8013B260
void IThink_FS_ClimbingHold::StartSlingshotLoad() {
    SetState("SlingshotLoad", true, 0.0f);
}

// 0x8013B2C8
bool IThink_FS_ClimbingHold::IsSlingshotLoaded() {
    if (IsNotState(this->GetCurrentState(), "SlingshotLoad")) {
        return false;
    }
    AnimInstance* blend = m_anims[ANIM_SLINGSHOT_LOAD].m_blend;
    float phase = blend != 0 ? blend->GetPhase() : 0.0f;
    return phase >= 0.95f ? true : false;
}

// 0x8013B398
void IThink_FS_ClimbingHold::StartSlingshotRelease() {
    SetState("SlingshotRelease", true, 0.0f);
}

// 0x8013B400
void IThink_FS_ClimbingHold::StartIdle() {
    SetState("Idle", true, 0.0f);
}

// 0x8013B468
Vector3 IThink_FS_ClimbingHold::GetPegPosition() {
    GameObject* hold = GetHold();
    return hold->m_animate->GetBonePosition(hold->GetOrCreateHierarchy()->FindBoneId("obj_0010_peg_animated_2"), false);
}

// 0x8013B4C8
void IThink_FS_ClimbingHold::EnterIdle() {
}

// 0x8013B4CC
void IThink_FS_ClimbingHold::StepIdle(float a_dt) {
    m_animController.BeginUpdate(GetHold()->m_animate);
    m_anims[ANIM_IDLE].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// The limits of the two slingshot animations' phases
#pragma explicit_zero_data on
float g_fsMinLoadPhase = 0.0f;
float g_fsMaxLoadPhase = 1.0f;
float g_fsMinReleasePhase = 0.0f;
float g_fsMaxReleasePhase = 1.0f;
#pragma explicit_zero_data reset

// 0x8013B514
void IThink_FS_ClimbingHold::EnterSlingshotLoad() {
    m_stateTime = 0.0f;
}

// 0x8013B520
// Loads over one second
void IThink_FS_ClimbingHold::StepSlingshotLoad(float a_dt) {
    FSClimbingHold* hold = GetHold();
    m_stateTime += a_dt;
    float phase = Clamp(m_stateTime, g_fsMinLoadPhase, g_fsMaxLoadPhase);
    m_animController.BeginUpdate(hold->m_animate);
    m_anims[ANIM_SLINGSHOT_LOAD].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (m_anims[ANIM_SLINGSHOT_LOAD].m_blend != 0) {
        m_anims[ANIM_SLINGSHOT_LOAD].m_blend->m_speed = 0.0f;
    }
    if (m_anims[ANIM_SLINGSHOT_LOAD].m_blend != 0) {
        m_anims[ANIM_SLINGSHOT_LOAD].m_blend->SetPhase(phase);
    }
}

// 0x8013B5E4
void IThink_FS_ClimbingHold::EnterSlingshotRelease() {
    m_stateTime = 0.0f;
}

// 0x8013B5F0
// Releases over two seconds
void IThink_FS_ClimbingHold::StepSlingshotRelease(float a_dt) {
    FSClimbingHold* hold = GetHold();
    m_stateTime += a_dt;
    float phase = Clamp(m_stateTime / 2.0f, g_fsMinReleasePhase, g_fsMaxReleasePhase);
    m_animController.BeginUpdate(hold->m_animate);
    m_anims[ANIM_SLINGSHOT_RELEASE].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (m_anims[ANIM_SLINGSHOT_RELEASE].m_blend != 0) {
        m_anims[ANIM_SLINGSHOT_RELEASE].m_blend->m_speed = 0.0f;
    }
    if (m_anims[ANIM_SLINGSHOT_RELEASE].m_blend != 0) {
        m_anims[ANIM_SLINGSHOT_RELEASE].m_blend->SetPhase(phase);
    }
}
