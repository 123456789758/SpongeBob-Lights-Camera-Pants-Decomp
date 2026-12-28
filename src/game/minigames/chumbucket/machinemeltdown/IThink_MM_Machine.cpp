// Machine Meltdown: the think part of a machine: its efficiency decays, a broken generator stops
// it too, and its script functions (MM_Machine_*) read and repair it.
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up.
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Machine.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/files/CodeModule.h"
#include "engine/memory/EngineHeap.h"
#include "game/players/IThinkPlayer.h"
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Manager.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <new>

// 0x8015B4D4
IThink_MM_Machine::~IThink_MM_Machine() {
}

// 0x8015B53C
IThink_MM_Machine* CreateIThink_MM_Machine(GameObject* a_object, IThink_MM_MachineData* a_data) {
    IThink_MM_Machine* machine = (IThink_MM_Machine*)MemAlloc(sizeof(IThink_MM_Machine), 0);
    new (machine) IThink_MM_Machine;
    machine->SetOwner(a_object);
    LoadAnimControlData(machine, a_data);
    machine->m_managerName = a_data->m_managerName;
    machine->m_generatorName = a_data->m_generatorName;
    machine->m_decayRate = a_data->m_decayRate;
    machine->m_displayEfficiency = machine->m_efficiency = a_data->m_efficiency;
    machine->m_triggerName = a_data->m_triggerName;
    machine->m_secondTriggerName = a_data->m_secondTriggerName;
    machine->m_curve = 0;
    if (a_object->m_world->m_data != 0) {
        const char* curveName = a_data->m_curveName;
        if (curveName != 0 && *curveName != 0) {
            machine->m_curve = static_cast<Curve*>(FindSymbolAddress(curveName));
        }
    }
    BindMMMachineLib(g_scriptMachine);
    return machine;
}

// 0x8015B6D0
void IThink_MM_Machine::Release() {
    this->~IThink_MM_Machine();
    MemFree(this);
}

// 0x8015B714
// Finds its objects and joins the manager's list
bool IThink_MM_Machine::Activate() {
    IThink_AnimControl::Activate();
    GameObject* manager = IComponent::m_owner->m_world->FindObject(m_managerName);
    IThink_MM_Manager* managerPart = 0;
    if (manager != 0 && manager->GetType() == GOT_MM_MANAGER) {
        managerPart = static_cast<IThink_MM_Manager*>(manager->m_think);
        managerPart->AddMachine(IComponent::m_owner);
    }
    GameObject* generator = IComponent::m_owner->m_world->FindObject(m_generatorName);
    if (generator != 0) {
        m_generator = generator;
        if (generator == IComponent::m_owner) {
            m_generator = 0;
            if (managerPart != 0) {
                managerPart->SetGenerator(IComponent::m_owner);
            }
        }
    }
    GameObject* trigger = IComponent::m_owner->m_world->FindObject(m_triggerName);
    if (trigger != 0) {
        m_trigger = trigger;
    }
    GameObject* secondTrigger = IComponent::m_owner->m_world->FindObject(m_secondTriggerName);
    if (secondTrigger != 0) {
        m_secondTrigger = secondTrigger;
    }
    return true;
}

// 0x8015B830
void IThink_MM_Machine::Deactivate() {
}

static inline float ScaleStep(float a_difference, float a_rate) {
    a_difference *= a_rate;
    return a_difference;
}

// 0x8015B834
// Calls OnStop and OnStart as the efficiency reaches and leaves 0. A stopped machine's animations
// slow to a halt.
void IThink_MM_Machine::Update(float a_dt) {
    bool stopped = false;
    GameObject* source = GetObject(m_generator);
    if (source != 0 && source->GetType() == GOT_MM_MACHINE &&
        static_cast<IThink_MM_Machine*>(source->m_think)->m_efficiency < 0.000001f) {
        stopped = true;
    }
    if (m_decayDelay >= 0.0f) {
        m_decayDelay = m_decayDelay - a_dt;
    }
    if (!stopped) {
        if (m_decayDelay < 0.0f) {
            m_efficiency = m_efficiency - m_decayRate * a_dt;
        }
        if (m_efficiency < 0.0f) {
            m_efficiency = 0.0f;
            stopped = true;
        }
    }
    if (m_efficiency < 0.000001f) {
        if (m_lastEfficiency >= 0.000001f) {
            MM_CallScript(this, "OnStop");
        }
    }
    if (m_efficiency >= 0.000001f && m_lastEfficiency < 0.000001f) {
        MM_CallScript(this, "OnStart");
    }
    m_lastEfficiency = m_efficiency;
    m_displayEfficiency += ScaleStep(m_efficiency - m_displayEfficiency, 2.0f * a_dt);
    m_animController.BeginUpdate(IComponent::m_owner->m_animate);
    float level = m_displayEfficiency;
    if (m_curve != 0) {
        if (level > 0.99) {
            level = 0.99f;
        } else if (level < 0.01) {
            level = 0.01f;
        }
        level = m_curve->GetValue(1.0f - level);
    }
    float workingWeight = level;
    if (workingWeight < 0.01f) {
        workingWeight = 0.01f;
    }
    float brokenWeight = 1.0f - level;
    m_anims[0].m_weight = workingWeight;
    if (brokenWeight < 0.01f) {
        brokenWeight = 0.01f;
    }
    m_anims[1].m_weight = brokenWeight;
    m_animController.EndUpdate();
    float phase = m_anims[0].m_blend != 0 ? m_anims[0].m_blend->GetPhase() : 0.0f;
    if (m_anims[1].m_blend != 0) {
        m_anims[1].m_blend->SetPhase(phase);
    }
    if (stopped) {
        if (m_animController.m_playSpeed > 0.0f) {
            float playSpeed = m_animController.m_playSpeed - a_dt;
            if (playSpeed < 0.0f) {
                playSpeed = 0.0f;
            }
            m_animController.SetPlaySpeed(playSpeed);
        }
    } else {
        if (m_animController.m_playSpeed < 1.0f) {
            float playSpeed = m_animController.m_playSpeed + a_dt;
            if (playSpeed > 1.0f) {
                playSpeed = 1.0f;
            }
            m_animController.SetPlaySpeed(playSpeed);
        }
    }
}

// 0x8015BB08
void MM_CallScript(IThink_MM_Machine* a_machine, const char* a_name) {
    IScript* script = a_machine->IComponent::m_owner->m_script;
    if (script == 0) {
        return;
    }
    if (gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)a_machine->IComponent::m_owner;
        gmCallScript::End();
    }
}

static inline IThink_MM_Machine* GetMMMachine(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_MM_MACHINE) {
        return 0;
    }
    return static_cast<IThink_MM_Machine*>(object->m_think);
}

// 0x8015BD38
int gmfMM_Machine_GetEfficiency(gmThread* a_thread) {
    IThink_MM_Machine* machine = GetMMMachine(a_thread);
    if (machine == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(machine->m_efficiency);
    return GM_OK;
}

// 0x8015BE04
// The smoothed efficiency, through the curve. A leftover, no script calls it
int gmfMM_Machine_GetDisplayEfficiency(gmThread* a_thread) {
    IThink_MM_Machine* machine = GetMMMachine(a_thread);
    if (machine == 0) {
        return GM_EXCEPTION;
    }
    float level = machine->m_displayEfficiency;
    if (machine->m_curve != 0) {
        if (level > 0.99) {
            level = 0.99f;
        } else if (level < 0.01) {
            level = 0.01f;
        }
        level = machine->m_curve->GetValue(1.0f - level);
    }
    a_thread->PushFloat(level);
    return GM_OK;
}

// 0x8015BF0C
int gmfMM_Machine_GetRepair(gmThread* a_thread) {
    IThink_MM_Machine* machine = GetMMMachine(a_thread);
    if (machine == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(machine->m_repair);
    return GM_OK;
}

// 0x8015BFD8
// Adds to the repair waiting to be applied, which stays between -1 and 1
int gmfMM_Machine_AddRepair(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    IThink_MM_Machine* machine = GetMMMachine(a_thread);
    if (machine == 0) {
        return GM_EXCEPTION;
    }
    machine->m_repair = machine->m_repair + amount;
    if (machine->m_repair > 1.0f) {
        machine->m_repair = 1.0f;
    } else if (machine->m_repair < -1.0f) {
        machine->m_repair = -1.0f;
    }
    return GM_OK;
}

// 0x8015C114
// Adds the waiting repair to the efficiency; if that fills it, it doesn't decay for a second
int gmfMM_Machine_ApplyRepair(gmThread* a_thread) {
    IThink_MM_Machine* machine = GetMMMachine(a_thread);
    if (machine == 0) {
        return GM_EXCEPTION;
    }
    machine->m_efficiency = machine->m_efficiency + machine->m_repair;
    machine->m_repair = 0.0f;
    if (machine->m_efficiency > 1.0f) {
        machine->m_efficiency = 1.0f;
        machine->m_decayDelay = 1.0f;
    } else if (machine->m_efficiency < 0.0f) {
        machine->m_efficiency = 0.0f;
    }
    return GM_OK;
}

// 0x8015C1E0
int gmfMM_Machine_GetDecayRate(gmThread* a_thread) {
    IThink_MM_Machine* machine = GetMMMachine(a_thread);
    if (machine == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(machine->m_decayRate);
    return GM_OK;
}

// 0x8015C2AC
// At least 0
int gmfMM_Machine_SetDecayRate(gmThread* a_thread) {
    IThink_MM_Machine* machine = GetMMMachine(a_thread);
    if (machine == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(rate, 0);
    if (rate < 0.0f) {
        rate = 0.0f;
    }
    machine->m_decayRate = rate;
    return GM_OK;
}

gmFunctionEntry s_MM_MachineLib[] = {
    {"MM_Machine_GetEfficiency", gmfMM_Machine_GetEfficiency},
    {"MM_Machine_GetDisplayEfficiency", gmfMM_Machine_GetDisplayEfficiency},
    {"MM_Machine_GetRepair", gmfMM_Machine_GetRepair},
    {"MM_Machine_AddRepair", gmfMM_Machine_AddRepair},
    {"MM_Machine_ApplyRepair", gmfMM_Machine_ApplyRepair},
    {"MM_Machine_GetDecayRate", gmfMM_Machine_GetDecayRate},
    {"MM_Machine_SetDecayRate", gmfMM_Machine_SetDecayRate},
};

// 0x8015C3CC
void BindMMMachineLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_MM_MachineLib, ARRAY_SIZE(s_MM_MachineLib));
}
