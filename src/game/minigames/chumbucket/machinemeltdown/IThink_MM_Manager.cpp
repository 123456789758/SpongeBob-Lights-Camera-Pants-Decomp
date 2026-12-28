// Machine Meltdown: the manager: it keeps the machines, which of them is the generator, and the two
// players, finds the machine most in need of repair, and its script functions (MM_Manager_*).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up.
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Manager.h"
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Machine.h"
#include "engine/objects/parts/IMove.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "engine/objects/parts/IPfx.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "engine/scripts/ScriptThis.h"

static inline IThink_MM_Manager* GetMMManager(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_MM_MANAGER) {
        return 0;
    }
    return static_cast<IThink_MM_Manager*>(a_object->m_think);
}

// a_object must be a machine
static inline IThink_MM_Machine* GetMachinePart(GameObject* a_object) {
    return reinterpret_cast<IThink_MM_Machine*>(a_object->m_think);
}

gmFunctionEntry s_MM_ManagerLib[] = {
    {"MM_Manager_GetEfficiency", gmfMM_Manager_GetEfficiency},
    {"MM_Manager_GetPlayer", gmfMM_Manager_GetPlayer},
};

// 0x8016A718
IThink_MM_Manager::~IThink_MM_Manager() {
}

// 0x8016A79C
IThink_MM_Manager* CreateIThink_MM_Manager(GameObject* a_object, ObjectData* a_data) {
    IThink_MM_Manager* manager = (IThink_MM_Manager*)MemAlloc(sizeof(IThink_MM_Manager), 0);
    new (manager) IThink_MM_Manager;
    manager->SetOwner(a_object);
    BindMMManagerLib(g_scriptMachine);
    return manager;
}

// 0x8016A8C4
void IThink_MM_Manager::Release() {
    this->~IThink_MM_Manager();
    MemFree(this);
}

// 0x8016A908
// Every 10 seconds the players swap who is first, unless the generator is the worst machine
void IThink_MM_Manager::Update(float a_dt) {
    m_swapTime -= a_dt;
    if (m_swapTime < 0.0f) {
        m_swapTime += 10.0f;
        if (m_playerCount > 1) {
            bool swap = true;
            if (m_generatorIndex >= 0) {
                GameObject* generator = GetObject(m_machines.m_data[m_generatorIndex]);
                if (generator != 0 && generator == FindWorstMachine(1.0f, -1.0f)) {
                    swap = false;
                }
            }
            if (swap) {
                GameObjectHandle first = m_players[0];
                m_players[0] = m_players[1];
                m_players[1] = first;
            }
        }
    }
}

// 0x8016AA00
void IThink_MM_Manager::AddMachine(GameObject* a_machine) {
    GameObjectHandle handle(a_machine);
    m_machines.Add(handle);
}

// 0x8016AA6C
void IThink_MM_Manager::SetGenerator(GameObject* a_machine) {
    for (unsigned int i = 0; i < m_machines.m_size; i++) {
        if (GetObject(m_machines.m_data[i]) == a_machine) {
            m_generatorIndex = i;
        }
    }
}

// 0x8016AAD8
void IThink_MM_Manager::AddPlayer(GameObject* a_player) {
    if (m_playerCount <= ARRAY_SIZE(m_players) - 1) {
        m_players[m_playerCount] = a_player;
        m_playerCount++;
    }
}

// 0x8016AB28
GameObject* IThink_MM_Manager::GetTeammate(GameObject* a_player) {
    GameObject* first = GetObject(m_players[0]);
    if (first != a_player) {
        return first;
    }
    return GetObject(m_players[1]);
}

// 0x8016AB94
bool IThink_MM_Manager::IsLeader(GameObject* a_player) {
    return GetObject(m_players[0]) == a_player;
}

// 0x8016ABD8
// The generator counts as a bit worse than it is
GameObject* IThink_MM_Manager::FindWorstMachine(float a_high, float a_low) {
    float best = a_high;
    GameObject* result = 0;
    for (unsigned int i = 0; i < m_machines.m_size; i++) {
        GameObject* object = GetObject(m_machines.m_data[i]);
        if (object != 0 && object->GetType() == GOT_MM_MACHINE) {
            IThink_MM_Machine* machine = GetMachinePart(object);
            float efficiency = machine->m_efficiency;
            if ((int)i == m_generatorIndex) {
                efficiency -= 0.05f;
            }
            if (efficiency < best && efficiency > a_low) {
                best = efficiency;
                result = object;
            }
        }
    }
    return result;
}

// 0x8016ACE4
// Only machines whose trigger is within a_distance of a_from along x, or the generator once it
// is broken
GameObject* IThink_MM_Manager::FindWorstMachineNear(GameObject* a_from, float a_high, float a_low,
                                                    float a_distance) {
    float x = a_from->m_frame->modelling.pos.x;
    float best = a_high;
    GameObject* result = 0;
    for (unsigned int i = 0; i < m_machines.m_size; i++) {
        GameObject* object = GetObject(m_machines.m_data[i]);
        if (object != 0 && object->GetType() == GOT_MM_MACHINE) {
            IThink_MM_Machine* machine = GetMachinePart(object);
            float efficiency = machine->m_efficiency;
            if ((int)i == m_generatorIndex) {
                efficiency -= 0.05f;
            }
            if (efficiency < best && efficiency > a_low) {
                bool near = false;
                GameObject* trigger = GetObject(machine->m_trigger);
                if (trigger != 0 && fabsf(trigger->m_frame->modelling.pos.x - x) < a_distance) {
                    near = true;
                }
                if ((int)i == m_generatorIndex && efficiency < 0.000001f) {
                    efficiency = -1.0f;
                    near = true;
                }
                if (near) {
                    best = efficiency;
                    result = object;
                }
            }
        }
    }
    return result;
}

// 0x8016AEA4
// The average over the machines other than the generator, or 0 while the generator is broken
int gmfMM_Manager_GetEfficiency(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    IThink_MM_Manager* manager = GetMMManager(object);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    float result = 0.0f;
    int others = manager->m_machines.m_size;
    if (manager->m_generatorIndex >= 0) {
        others--;
    }
    if (others != 0) {
        float count = 0.0f;
        for (unsigned int i = 0; i < manager->m_machines.m_size; i++) {
            if ((int)i != manager->m_generatorIndex) {
                GameObject* object = LookUpHandle(manager->m_machines.m_data[i]);
                if (object != 0 && object->GetType() == GOT_MM_MACHINE) {
                    result += GetMachinePart(object)->m_efficiency;
                    count += 1.0f;
                }
            }
        }
        if (count > 0.000001f) {
            result /= count;
        }
        if (manager->m_generatorIndex >= 0) {
            GameObject* object = LookUpHandle(manager->m_machines.m_data[manager->m_generatorIndex]);
            if (object != 0 && object->GetType() == GOT_MM_MACHINE
                && GetMachinePart(object)->m_efficiency < 0.000001f) {
                result = 0.0f;
            }
        }
    } else if (manager->m_generatorIndex >= 0) {
        GameObject* object = LookUpHandle(manager->m_machines.m_data[manager->m_generatorIndex]);
        if (object != 0 && object->GetType() == GOT_MM_MACHINE
            && GetMachinePart(object)->m_efficiency >= 0.000001f) {
            result = 1.0f;
        }
    }
    a_thread->PushFloat(result);
    return GM_OK;
}

// 0x8016B160
// Player 0 or 1's object
int gmfMM_Manager_GetPlayer(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    GameObject* object = GetThisObject(a_thread);
    IThink_MM_Manager* manager = GetMMManager(object);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    if (index >= 0 && index < ARRAY_SIZE(manager->m_players)) {
        GameObject* player = GetObject(manager->m_players[index]);
        if (player != 0) {
            IScript* script = player->m_script;
            if (script != 0) {
                a_thread->PushUser(script->GetUserObject());
            }
        }
    }
    return GM_OK;
}

// 0x8016B2D4
void BindMMManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_MM_ManagerLib, ARRAY_SIZE(s_MM_ManagerLib));
}
