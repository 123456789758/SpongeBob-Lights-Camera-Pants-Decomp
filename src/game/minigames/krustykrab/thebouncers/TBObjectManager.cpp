// The Bouncers: The object manager's object (type 102): throws new packages, keeps the list of the
// flying ones and finds the next one to come down.
// The file name is made up (the original's isn't known). The names are made up too.

#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/minigames/krustykrab/thebouncers/TBObjectManager.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Object.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/world/Zone.h"
#include "game/minigames/krustykrab/thebouncers/TBPlayer.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_ObjectManager.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "engine/world/ObjectWorld.h"

// 0x801D7BC4
TBObjectManager::TBObjectManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
    for (int i = 0; i < ARRAY_SIZE(m_templates); i++) {
        m_templates[i].m_value = 0;
        m_spawnTimers[i] = 0.0f;
        m_spawnDelays[i] = 0.0f;
    }
}

// 0x801D7CD0
TBObjectManager::~TBObjectManager() {
}

// 0x801D7D88
bool TBObjectManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    TBObjectManagerData* data = static_cast<TBObjectManagerData*>(a_data);
    m_startName = data->m_startName;
    m_finishName = data->m_finishName;
    for (int i = 0; i < ARRAY_SIZE(m_itemNames); i++) {
        m_itemNames[i] = data->m_itemNames[i];
    }
    m_failureTargetName = data->m_failureTargetName;
    m_think = IThink_TB_ObjectManager::Create(this, data);
    return true;
}

// 0x801D7E20
// Makes the hidden packages
void TBObjectManager::OnLoaded() {
    GameObject::OnLoaded();
    const char* room = GetZoneName(this);
    for (int i = 0; i < ARRAY_SIZE(m_templates); i++) {
        GameObject* object = m_world->CreateObject(m_itemNames[i].CStr(), 0, room, true);
        m_templates[i] = object;
        IThink_TB_Object* item = static_cast<IThink_TB_Object*>(object->m_think);
        item->SetObjectManager(this);
        object->m_render->Enable(false);
    }
}

// 0x801D7ED8
GameObject* TBObjectManager::SpawnObject(int a_kind) {
    if (a_kind < 0 || a_kind >= ARRAY_SIZE(m_itemNames)) {
        return 0;
    }
    if (m_spawnTimers[a_kind] < m_spawnDelays[a_kind]) {
        return 0;
    }
    GameObject* object =
        m_world->CreateObject(m_itemNames[a_kind].CStr(), 0, m_zones[0]->m_data->m_name, true);
    if (object == 0) {
        return 0;
    }
    IThink_TB_Object* item = static_cast<IThink_TB_Object*>(object->m_think);
    if (m_items.m_size >= m_items.m_capacity) {
        m_items.Reserve(m_items.m_size + 1, false);
    }
    new (&m_items.m_data[m_items.m_size]) GameObjectHandle(object);
    m_items.m_size++;
    item->SetObjectManager(this);
    item->Throw(static_cast<IThink_TB_ObjectManager*>(m_think)->GetEndPos(true), a_kind);
    m_spawnTimers[a_kind] = 0.0f;
    return object;
}

// 0x801D8004
void TBObjectManager::RemoveItem(const GameObjectHandle& a_item) {
    unsigned int i = m_items.Find(a_item);
    if (i != -1) {
        m_items.EraseOrdered(i);
    }
    static_cast<IThink_TB_ObjectManager*>(m_think)->ListArrivals();
}

// 0x801D80C4
// Both its next landing in the list and the square it's flying to must be of that parity
GameObjectHandle TBObjectManager::FindNextItem(int a_isEven) {
    IThink_TB_ObjectManager* manager = static_cast<IThink_TB_ObjectManager*>(m_think);
    int count = manager->GetArrivalCount(TB_ARRIVALS_CURRENT);
    TB_Arrival* arrival = manager->GetArrivals(TB_ARRIVALS_CURRENT);
    for (int i = 0; i < count; i++, arrival++) {
        GameObject* object = GetObject(m_items.m_data[arrival->m_item]);
        IThink_TB_Object* item = static_cast<IThink_TB_Object*>(object->m_think);
        if ((a_isEven && arrival->m_square % 2 == 0 && item->m_square % 2 == 0) ||
            (!a_isEven && arrival->m_square % 2 == 1 && item->m_square % 2 == 1)) {
            return GameObjectHandle(object);
        }
    }
    return GameObjectHandle();
}

// 0x801D81F8
int TBObjectManager::GetSpawnedObjectCount() {
    return m_items.m_size;
}
