// Pedal of Honor: The ramp manager's think part: it takes the ramps the scripts register, in four
// lanes, and finds the one a player is on or coming to.
// The file name is made up (the original's isn't known). PH_RegisterRamp is real (scripts); the
// other names are made up.

#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Manager.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Player.h"
#include "game/rendering/BlobShadows.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"

// 0x801D1E48
IThink_PH_Manager::~IThink_PH_Manager() {
}

// 0x801D1ECC
IThink_PH_Manager* CreateIThink_PH_Manager(GameObject* a_object, ObjectData* a_data) {
    IThink_PH_Manager* manager = (IThink_PH_Manager*)MemAlloc(sizeof(IThink_PH_Manager), 0);
    new (manager) IThink_PH_Manager;
    manager->SetOwner(a_object);
    IThink_PH_ManagerData* managerData = static_cast<IThink_PH_ManagerData*>(a_data);
    manager->m_rampTypes[0] = managerData->m_rampTypes[0];
    manager->m_rampTypes[1] = managerData->m_rampTypes[1];
    manager->m_rampTypes[2] = managerData->m_rampTypes[2];
    BindPHManagerLib(g_scriptMachine);
    return manager;
}

// 0x801D2024
void IThink_PH_Manager::Release() {
    for (int i = 0; i < ARRAY_SIZE(m_ramps); i++) {
        for (unsigned int j = 0; j < m_ramps[i].m_size; j++) {
            delete m_ramps[i].m_data[j];
        }
        m_ramps[i].Clear();
    }
    this->~IThink_PH_Manager();
    MemFree(this);
}

// 0x801D20EC
bool IThink_PH_Manager::Activate() {
    return true;
}

// 0x801D20F4
void IThink_PH_Manager::Update(float a_dt) {
}

// 0x801D20F8
bool IThink_PH_Manager::FindRampAt(Vector3Inline* a_position, int a_lane, PH_RampHit* a_out) {
    //! @bug: lets lane 4 through, past the end of m_ramps (FindNextRamp too). Nothing uses this:
    //! the game's players are in lanes 0 to 3.
#if AVOID_UB || FIX_BUGS
    if (a_lane < 0 || a_lane >= ARRAY_SIZE(m_ramps))
#else
    if (a_lane < 0 || a_lane > 4)
#endif
    {
        return false;
    }
    for (unsigned int i = 0; i < m_ramps[a_lane].m_size; i++) {
        PH_Ramp* ramp = m_ramps[a_lane].m_data[i];
        int type = ramp->m_type;
        Vector3Inline position = ramp->m_position;
        float rampX = position.x;
        float rampZ = position.z;
        float length = m_rampTypes[type].m_length;
        float halfWidth = m_rampTypes[type].m_width / 2.0f;
        if (0.8f + a_position->x < rampX - length) {
            return false;
        }
        if (a_position->x - 0.8f > rampX) {
            continue;
        }
        if (a_position->z >= rampZ - halfWidth && a_position->z <= rampZ + halfWidth) {
            a_out->m_type = type;
            a_out->m_takeOffX = rampX;
            a_out->m_boostScale = m_rampTypes[type].m_boostScale;
            a_out->m_boostTime = m_rampTypes[type].m_boostTime;
            a_out->m_points = m_rampTypes[type].m_points;
            a_out->m_jumpSpeed = m_rampTypes[type].m_jumpSpeed;
            return true;
        }
    }
    return false;
}

// 0x801D21E8
bool IThink_PH_Manager::FindNextRamp(Vector3Inline* a_position, int a_lane, Vector3Inline* a_out) {
#if AVOID_UB || FIX_BUGS
    if (a_lane < 0 || a_lane >= ARRAY_SIZE(m_ramps))
#else
    if (a_lane < 0 || a_lane > 4)
#endif
    {
        return false;
    }
    for (unsigned int i = 0; i < m_ramps[a_lane].m_size; i++) {
        PH_Ramp* ramp = m_ramps[a_lane].m_data[i];
        Vector3Inline position = ramp->m_position;
        float length = m_rampTypes[ramp->m_type].m_length;
        float halfWidth = m_rampTypes[ramp->m_type].m_width / 2.0f;
        if (a_position->x - 0.8f > position.x) {
            continue;
        }
        if (0.8f + a_position->x > position.x - length) {
            if (a_position->z >= position.z - halfWidth && a_position->z <= position.z + halfWidth) {
                *a_out = position;
                return true;
            }
        } else {
            *a_out = position;
            a_out->y -= length;  // y, not x, in the original; the caller only reads z
            return true;
        }
    }
    return false;
}

// 0x801D22D8
bool IThink_PH_Manager::RegisterRamp(const String& a_name, int a_lane, int a_type) {
    if (a_type < 0 || a_type >= ARRAY_SIZE(m_rampTypes)) {
        return false;
    }
#if AVOID_UB
    // the script's lane indexes m_ramps unchecked
    if (a_lane < 0 || a_lane >= ARRAY_SIZE(m_ramps)) {
        return false;
    }
#endif
    GameObject* object = IComponent::m_owner->m_world->FindObject(a_name.CStr());
    if (object == 0) {
        return false;
    }
    PH_Ramp* ramp = new PH_Ramp(a_name);
    const RwMatrixTag* matrix = &object->m_frame->modelling;
    ramp->m_position.x = matrix->pos.x;
    ramp->m_position.y = matrix->pos.y;
    ramp->m_position.z = matrix->pos.z;
    ramp->m_type = a_type;
    float length = m_rampTypes[a_type].m_length;
    PH_CallScriptRamp(IComponent::m_owner, "OnRampCreated", ramp->m_position, length, m_rampTypes[a_type].m_width,
                      String(object->m_zones[0]->m_data->m_name), a_type);

    bool added = false;
    for (unsigned int i = 0; i < m_ramps[a_lane].m_size; i++) {
        if (m_ramps[a_lane].m_data[i]->m_position.x - length > ramp->m_position.x - length) {
            m_ramps[a_lane].Insert(i, ramp);
            added = true;
            break;
        }
    }
    if (!added) {
        m_ramps[a_lane].Add(ramp);
    }
    return true;
}

// The think part of the object a script function was called on (NULL if it isn't the manager)
static inline IThink_PH_Manager* GetThisManager(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_PH_MANAGER) {
        return 0;
    }
    return static_cast<IThink_PH_Manager*>(a_object->m_think);
}

// 0x801D2564
// PH_RegisterRamp(objectName, lane, type); named after it (real), the gmf prefix is made up
static int gmfPH_RegisterRamp(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    IThink_PH_Manager* manager = GetThisManager((GameObject*)a_thread->ThisUser_NoChecks());
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(lane, 1);
    GM_CHECK_INT_PARAM(type, 2);
    a_thread->PushInt(manager->RegisterRamp(String(name), lane, type) ? 1 : 0);
    return GM_OK;
}

gmFunctionEntry s_PH_ManagerLib[1] = {{"PH_RegisterRamp", gmfPH_RegisterRamp}};

// 0x801D26E4
void BindPHManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_PH_ManagerLib, ARRAY_SIZE(s_PH_ManagerLib));
}
