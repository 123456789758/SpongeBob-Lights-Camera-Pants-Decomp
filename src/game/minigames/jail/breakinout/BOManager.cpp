// Breakin' Out: the manager's object (OBJ_manager in the level): the lists of the watch lights,
// springpads, inmates and sheet ropes, and its think part (IThink_BO_Manager.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "engine/animation/AnimControllerEntry.h"

// 0x80225C48
BOManager::BOManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80225CD4
BOManager::~BOManager() {
}

// 0x80225DA0
bool BOManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_BO_Manager(this, reinterpret_cast<IThink_BO_ManagerData*>(a_data));
    return true;
}

// 0x80225DEC
bool BOManager::Unload() {
    return GameObject::Unload();
}

// 0x80225E0C
void BOManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80225E2C
IThink_BO_Manager* BOManager::GetThink() {
    return static_cast<IThink_BO_Manager*>(m_think);
}

// 0x80225E34
void BOManager::RegisterWatchlight(const GameObjectHandle& a_handle, bool a_add) {
    if (a_add) {
        if (m_watchlights.Find(a_handle) == -1) {
            m_watchlights.Add(a_handle);
        }
    } else {
        unsigned int index = m_watchlights.Find(a_handle);
        if (index != -1) {
            m_watchlights.EraseOrdered(index);
        }
    }
}

// 0x80225F94
void BOManager::RegisterSpringpad(const GameObjectHandle& a_handle, bool a_add) {
    if (a_add) {
        if (m_springpads.Find(a_handle) == -1) {
            m_springpads.Add(a_handle);
        }
    } else {
        unsigned int index = m_springpads.Find(a_handle);
        if (index != -1) {
            m_springpads.EraseOrdered(index);
        }
    }
}

// 0x802260F4
// A new inmate is also given to the think part
void BOManager::RegisterInmate(const GameObjectHandle& a_handle, bool a_add) {
    if (a_add) {
        if (m_inmates.Find(a_handle) == -1) {
            m_inmates.Add(a_handle);
        }
        static_cast<IThink_BO_Manager*>(m_think)->AddInmate(GameObjectHandle(a_handle));
    } else {
        unsigned int index = m_inmates.Find(a_handle);
        if (index != -1) {
            m_inmates.EraseOrdered(index);
        }
    }
}

// 0x80226268
void BOManager::RegisterRope(const GameObjectHandle& a_handle, bool a_add) {
    if (a_add) {
        if (m_ropes.Find(a_handle) == -1) {
            m_ropes.Add(a_handle);
        }
    } else {
        unsigned int index = m_ropes.Find(a_handle);
        if (index != -1) {
            m_ropes.EraseOrdered(index);
        }
    }
}
