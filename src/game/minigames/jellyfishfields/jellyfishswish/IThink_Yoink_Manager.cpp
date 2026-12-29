// Jellyfish Swish: The manager's think part: it keeps the jellyfish the scripts register, lets the
// players catch them and flies the slung ones into the bins. With its script functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up.
#include "game/minigames/jellyfishfields/jellyfishswish/YoinkManager.h"
#include "game/minigames/jellyfishfields/jellyfishswish/IThink_Yoink_Manager.h"
#include "game/minigames/jellyfishfields/jellyfishswish/IThink_YoinkPlayer.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"

inline Vector3::Vector3() {}

// 0x80248AE4
IThink_Yoink_Manager::~IThink_Yoink_Manager() {
}

// 0x80248B68
IThink_Yoink_Manager* CreateIThink_Yoink_Manager(YoinkManager* a_object, Yoink_ManagerData* a_data) {
    IThink_Yoink_Manager* manager = (IThink_Yoink_Manager*)MemAlloc(sizeof(IThink_Yoink_Manager), 0);
    new (manager) IThink_Yoink_Manager;
    manager->m_flightTime = a_data->m_flightTime;
    manager->m_flightTimeVariance = a_data->m_flightTimeVariance;
    manager->m_flightHeight = a_data->m_flightHeight;
    manager->m_flightHeightVariance = a_data->m_flightHeightVariance;
    manager->SetOwner(a_object);
    BindYoinkManagerLib(g_scriptMachine);
    return manager;
}

// 0x80248C64
void IThink_Yoink_Manager::Release() {
    while (m_jellyfish.m_size != 0) {
        Yoink_Jellyfish* entry = m_jellyfish.m_data[0];
        m_jellyfish.RemoveAt(0);
        delete entry;
    }
    this->~IThink_Yoink_Manager();
    MemFree(this);
}

// 0x80248CF4
bool IThink_Yoink_Manager::Activate() {
    return true;
}

// 0x80248CFC
void IThink_Yoink_Manager::AddPlayer(const GameObjectHandle& a_player) {
    if (m_playerCount < ARRAY_SIZE(m_players)) {
        m_players[m_playerCount].m_player = a_player;
        m_playerCount++;
    }
}

// 0x80248D28
void IThink_Yoink_Manager::Update(float a_dt) {
    UpdateSlungJellyfish(a_dt);
}

// 0x80248D48
// Flies the slung ones along an arc to their bins once off the net, and drops destroyed ones
void IThink_Yoink_Manager::UpdateSlungJellyfish(float a_dt) {
    for (int i = 0; i < (int)m_jellyfish.m_size; i++) {
        Yoink_Jellyfish* entry = m_jellyfish[i];
        GameObject* fish = GetObject(entry->m_object);
        if (fish != 0) {
            if (entry->m_state == Yoink_Jellyfish::SLUNG && fish->GetOrCreateHierarchy()->GetParent() == 0) {
                entry->m_flightTimeLeft -= a_dt;
                bool done = false;
                if (entry->m_flightTimeLeft < 0.0) {
                    done = true;
                    entry->m_flightTimeLeft = 0.0f;
                }
                Matrix matrix = fish->m_frame->modelling;
                float fraction = 1.0f - entry->m_flightTimeLeft / entry->m_flightTime;
                Vector3 position = entry->m_to * fraction + entry->m_from * (1.0f - fraction);
                position.y += entry->m_flightHeight * sinf(3.1415927f * fraction);
                matrix.pos.x = position.x;
                matrix.pos.y = position.y;
                matrix.pos.z = position.z;
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(fish->m_frame, &matrix, 0);
                if (done) {
                    CallJellyfishScript(fish, "OnBinned");
                    CallManagerScript("OnBinned", GetObject(entry->m_catcher), entry->m_score);
                    entry->m_state = Yoink_Jellyfish::BINNED;
                }
            }
        } else {
            m_jellyfish.RemoveAt(i);
            i--;
            delete entry;
        }
    }
}

// 0x8024904C
void IThink_Yoink_Manager::CatchJellyfish(float a_radius, const Vector3* a_position,
                                          GameObject* a_catcher) {
    for (int i = 0; i < m_jellyfish.m_size; i++) {
        Yoink_Jellyfish* entry = m_jellyfish.m_data[i];
        if (entry->m_state == Yoink_Jellyfish::SWIMMING) {
            GameObject* fish = GetObject(entry->m_object);
            if (fish != 0) {
                Vector3 offset = PositionOf(fish);
                offset.x -= a_position->x;
                offset.y -= a_position->y;
                offset.z = 0.0f;
                if (sqrtf(offset.LengthSquared()) < a_radius) {
                    entry->m_state = Yoink_Jellyfish::CAUGHT;
                    entry->m_catcher = a_catcher;
                    CallJellyfishScriptWithPlayer(fish, "OnCaught", a_catcher);
                }
            }
        }
    }
}

// 0x80249238
bool IThink_Yoink_Manager::IsHoldingJellyfish(GameObject* a_player) {
    for (int i = 0; i < m_jellyfish.m_size; i++) {
        Yoink_Jellyfish* entry = m_jellyfish.m_data[i];
        if (entry->m_state == Yoink_Jellyfish::CAUGHT && GetObject(entry->m_catcher) == a_player) {
            return true;
        }
    }
    return false;
}

// 0x802492B0
void IThink_Yoink_Manager::CallOnSlung(GameObject* a_player) {
    for (int i = 0; i < m_jellyfish.m_size; i++) {
        Yoink_Jellyfish* entry = m_jellyfish.m_data[i];
        if (entry->m_state == Yoink_Jellyfish::CAUGHT && GetObject(entry->m_catcher) == a_player) {
            CallJellyfishScriptWithPlayer(entry->m_object.Get(), "OnSlung", a_player);
        }
    }
}

// 0x802493A0
// The first swimming one from a random place in the list
GameObject* IThink_Yoink_Manager::PickSwimmingJellyfish() {
    unsigned int count = m_jellyfish.m_size;
    GameObject* fish = 0;
    if (count != 0) {
        Yoink_Jellyfish* entry;
        unsigned int start = (unsigned int)rand() % count;
        for (unsigned int i = 0; i < m_jellyfish.m_size; i++) {
            entry = m_jellyfish.m_data[(start + i) % m_jellyfish.m_size];
            if (entry->m_state == Yoink_Jellyfish::SWIMMING) {
                fish = GetObject(entry->m_object);
                break;
            }
        }
    }
    return fish;
}

// 0x80249478
bool IThink_Yoink_Manager::IsSwimming(GameObject* a_jellyfish) {
    bool found = false;
    for (int i = 0; i < m_jellyfish.m_size; i++) {
        //! @bug: a_jellyfish isn't looked at: true while any jellyfish swims. When another player
        //! catches the one an AI is after, the AI keeps going for it.
#if FIX_BUGS
        if (m_jellyfish.m_data[i]->m_state == Yoink_Jellyfish::SWIMMING &&
            GetObject(m_jellyfish.m_data[i]->m_object) == a_jellyfish)
#else
        if (m_jellyfish.m_data[i]->m_state == Yoink_Jellyfish::SWIMMING)
#endif
        {
            found = true;
            break;
        }
    }
    return found;
}

// 0x802494BC
void IThink_Yoink_Manager::CallManagerScript(const char* a_name, GameObject* a_catcher, int a_score) {
    IScript* script = IComponent::m_owner->m_script;
    IScript* catcherScript = a_catcher->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        if (catcherScript != 0) {
            gmCallScript::AddParamUser(catcherScript->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamInt(a_score);
        gmCallScript::End();
    }
}

// 0x802497BC
void IThink_Yoink_Manager::CallJellyfishScript(GameObject* a_jellyfish, const char* a_name) {
    IScript* script = a_jellyfish->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x802499E8
void IThink_Yoink_Manager::CallJellyfishScriptWithPlayer(GameObject* a_jellyfish, const char* a_name,
                                                         GameObject* a_catcher) {
    IScript* script = a_jellyfish->m_script;
    IScript* catcherScript = a_catcher->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        if (catcherScript != 0) {
            gmCallScript::AddParamUser(catcherScript->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
}

// NULL if the object isn't the manager
inline IThink_Yoink_Manager* GetManagerPart(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_YOINK_MANAGER) {
        return 0;
    }
    return static_cast<IThink_Yoink_Manager*>(a_object->m_think);
}

// 0x80249CA4
// Yoink_Manager_RegisterJellyFish(jellyFish, points)
int gmfYoink_Manager_RegisterJellyFish(gmThread* a_thread) {
    IThink_Yoink_Manager* manager = GetManagerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, fish, 0);
    GM_CHECK_INT_PARAM(score, 1);
    Yoink_Jellyfish* entry = new Yoink_Jellyfish;
    entry->m_object = fish;
    entry->m_score = score;
    manager->m_jellyfish.Add(entry);
    return GM_OK;
}

// 0x80249E54
// Yoink_Manager_UnregisterJellyFish(jellyFish)
int gmfYoink_Manager_UnregisterJellyFish(gmThread* a_thread) {
    IThink_Yoink_Manager* manager = GetManagerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, fish, 0);
    for (int i = 0; i < manager->m_jellyfish.m_size; i++) {
        if (GetObject(manager->m_jellyfish.m_data[i]->m_object) == fish) {
            Yoink_Jellyfish* entry = manager->m_jellyfish[i];
            manager->m_jellyfish.RemoveAt(i);
            delete entry;
            break;
        }
    }
    return GM_OK;
}

// 0x80249FD4
// Yoink_Manager_SetBinTarget(jellyFish, binName): slings it to the named object
int gmfYoink_Manager_SetBinTarget(gmThread* a_thread) {
    IThink_Yoink_Manager* manager = GetManagerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, fish, 0);
    GM_CHECK_STRING_PARAM(binName, 1);
    for (int i = 0; i < manager->m_jellyfish.m_size; i++) {
        if (GetObject(manager->m_jellyfish.m_data[i]->m_object) == fish) {
            Yoink_Jellyfish* entry = manager->m_jellyfish.m_data[i];
            entry->m_state = Yoink_Jellyfish::SLUNG;
            RwFrame* frame = fish->m_frame;
            entry->m_from.x = frame->modelling.pos.x;
            entry->m_from.y = frame->modelling.pos.y;
            entry->m_from.z = frame->modelling.pos.z;
            entry->m_flightTimeLeft = 0.0f;
            GameObject* bin = fish->m_world->FindObject(binName);
            if (bin != 0) {
                RwFrame* binFrame = bin->m_frame;
                entry->m_to.x = binFrame->modelling.pos.x;
                entry->m_to.y = binFrame->modelling.pos.y;
                entry->m_to.z = binFrame->modelling.pos.z;
            }
            entry->m_flightTimeLeft = entry->m_flightTime =
                RandRange(manager->m_flightTime - manager->m_flightTimeVariance,
                          manager->m_flightTime + manager->m_flightTimeVariance);
            entry->m_flightHeight = RandRange(manager->m_flightHeight - manager->m_flightHeightVariance,
                                              manager->m_flightHeight + manager->m_flightHeightVariance);
            break;
        }
    }
    return GM_OK;
}

gmFunctionEntry s_yoink_ManagerLib[] = {
    { "Yoink_Manager_RegisterJellyFish", gmfYoink_Manager_RegisterJellyFish },
    { "Yoink_Manager_UnregisterJellyFish", gmfYoink_Manager_UnregisterJellyFish },
    { "Yoink_Manager_SetBinTarget", gmfYoink_Manager_SetBinTarget },
};

// 0x8024A240
void BindYoinkManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_yoink_ManagerLib, ARRAY_SIZE(s_yoink_ManagerLib));
}
