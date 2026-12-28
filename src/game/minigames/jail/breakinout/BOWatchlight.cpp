// Breakin' Out: the watch lights' object: it makes their think part (IThink_BO_Watchlight.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/jail/breakinout/BOWatchlight.h"
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/IThink_BO_Watchlight.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "engine/animation/AnimControllerEntry.h"

// 0x80225A94
BOWatchlight::BOWatchlight(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80225ADC
BOWatchlight::~BOWatchlight() {
}

// 0x80225B44
bool BOWatchlight::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_BO_Watchlight(this, reinterpret_cast<IThink_BO_WatchlightData*>(a_data));
    return true;
}

// 0x80225B90
bool BOWatchlight::Unload() {
    return GameObject::Unload();
}

// 0x80225BB0
void BOWatchlight::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80225BD0
// The walls are made here if the manager is already loaded
void BOWatchlight::AddToUpdateLists() {
    GameObject::AddToUpdateLists();
    if (GetThink()->GetManager()->GetThink()->IComponent::m_owner->m_isLoaded) {
        GetThink()->CreateWalls();
    }
}

// 0x80225C28
IThink_BO_Watchlight* BOWatchlight::GetThink() const {
    return static_cast<IThink_BO_Watchlight*>(m_think);
}
