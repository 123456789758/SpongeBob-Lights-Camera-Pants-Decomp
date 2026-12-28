// The file name is made up (the original's isn't known).
// IThink_AnimControl: blends three animations at the weights AnimControl_SetWeights gives, or
// sets their phases (AnimControl_SyncAnimations).
// The script functions' and animations' names are real; the others are made up or address names.
#include "game/objects/IThink_AnimControl.h"
#include "game/objects/AnimControlObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>
#include <string.h>

// The object's data
struct AnimControlData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
};

// NULL if it isn't an AnimControlObject
static inline IThink_AnimControl* GetAnimControlPart(GameObject* a_object) {
    if (a_object != 0 && a_object->GetType() == GOT_ANIM_CONTROL_OBJECT) {
        return static_cast<IThink_AnimControl*>(a_object->m_think);
    }
    return 0;
}

// 0x80126BF0
IThink_AnimControl::IThink_AnimControl() : IThink(0, UPDATE_ALWAYS, 0) {
    SetUpController();
    m_weight1 = 1.0f;
    m_weight2 = -1.0f;
    m_weight3 = -1.0f;
}

// 0x80126C90
IThink_AnimControl::~IThink_AnimControl() {
}

// 0x80126D20
IThink_AnimControl* CreateIThink_AnimControl(AnimControlObject* a_object, ObjectData* a_data) {
    IThink_AnimControl* part = (IThink_AnimControl*)MemAlloc(sizeof(IThink_AnimControl), 0);
    new (part) IThink_AnimControl;
    part->SetOwner(a_object);
    LoadAnimControlData(part, a_data);
    BindAnimControlLib(g_scriptMachine);
    return part;
}

// 0x80126E24
void LoadAnimControlData(IThink_AnimControl* a_part, ObjectData* a_data) {
    memcpy(&a_part->m_animSetName, &static_cast<AnimControlData*>(a_data)->m_animSetName,
           sizeof(a_part->m_animSetName));
}

// 0x80126E50
void IThink_AnimControl::SetUpController() {
    m_animController.SetBlendTimes(0.25f, 0.25f);
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = NameAnimControlAnims;
    m_animController.m_eventCallback = OnAnimControlEvent;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
}

// 0x80126EE0
void IThink_AnimControl::RemoveAnimations() {
    m_animController.m_setupCallback = 0;
    m_animController.m_eventCallback = 0;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.RemoveEntry(&m_anims[i]);
    }
}

// 0x80126F48
void IThink_AnimControl::Release() {
    this->~IThink_AnimControl();
    MemFree(this);
}

// 0x80126F8C
// Only loaded animations get a weight
void IThink_AnimControl::Update(float a_dt) {
    m_animController.BeginUpdate(IComponent::m_owner->m_animate);
    if (m_anims[0].m_anim != 0) {
        m_anims[0].m_weight = m_weight1;
    }
    if (m_anims[1].m_anim != 0) {
        m_anims[1].m_weight = m_weight2;
    }
    if (m_anims[2].m_anim != 0) {
        m_anims[2].m_weight = m_weight3;
    }
    m_animController.EndUpdate();
}

// 0x80127008
// Gives the animation part the controller
bool IThink_AnimControl::Activate() {
    IAnimate* anim = IComponent::m_owner->m_animate;
    if (anim != 0) {
        anim->m_controller = &m_animController;
    }
    return true;
}

// 0x80127028
void IThink_AnimControl::Deactivate() {
}

// 0x8012702C
void IThink_AnimControl::SetWeights(float a_weight1, float a_weight2, float a_weight3) {
    m_animController.BeginUpdate(IComponent::m_owner->m_animate);
    m_anims[0].m_weight = a_weight1;
    m_anims[1].m_weight = a_weight2;
    m_anims[2].m_weight = a_weight3;
    m_animController.EndUpdate();
    m_weight1 = a_weight1;
    m_weight2 = a_weight2;
    m_weight3 = a_weight3;
}

// 0x801270A8
void NameAnimControlAnims(void* a_data) {
    IThink_AnimControl* part = static_cast<IThink_AnimControl*>(a_data);
    part->m_anims[0].m_flags = ANIM_CYCLE;
    part->m_anims[0].m_name = "Anim1";
    part->m_anims[1].m_flags = ANIM_CYCLE;
    part->m_anims[1].m_name = "Anim2";
    part->m_anims[2].m_flags = ANIM_CYCLE;
    part->m_anims[2].m_name = "Anim3";
}

// 0x80127120
void OnAnimControlEvent(void* a_data, AnimControllerEntry* a_anim, const char* a_event) {
}

// 0x80127124
// AnimControl_SetWeights(weight1, weight2, weight3)
int gmfAnimControl_SetWeights(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_FLOAT_PARAM(weight1, 0);
    GM_CHECK_FLOAT_PARAM(weight2, 1);
    GM_CHECK_FLOAT_PARAM(weight3, 2);
    IThink_AnimControl* part = GetAnimControlPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part != 0) {
        part->SetWeights(weight1, weight2, weight3);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8012731C
// AnimControl_SyncAnimations(phase1, phase2, phase3)
int gmfAnimControl_SyncAnimations(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_FLOAT_PARAM(phase1, 0);
    GM_CHECK_FLOAT_PARAM(phase2, 1);
    GM_CHECK_FLOAT_PARAM(phase3, 2);
    IThink_AnimControl* part = GetAnimControlPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part != 0) {
        if (part->m_anims[0].m_blend != 0) {
            part->m_anims[0].m_blend->SetPhase(phase1);
        }
        if (part->m_anims[1].m_blend != 0) {
            part->m_anims[1].m_blend->SetPhase(phase2);
        }
        if (part->m_anims[2].m_blend != 0) {
            part->m_anims[2].m_blend->SetPhase(phase3);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_animControlLib[] = {
    {"AnimControl_SetWeights", gmfAnimControl_SetWeights},
    {"AnimControl_SyncAnimations", gmfAnimControl_SyncAnimations},
};

// 0x80127550
void BindAnimControlLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_animControlLib, ARRAY_SIZE(s_animControlLib));
}
