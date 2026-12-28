// The file name is made up (the original's isn't known).
// GameObjectHandle's constructors and operators (looking a handle up is inline). The names are
// made up; unknown things keep their address names.
#include "engine/objects/GameObject.h"

// 0x80027440
GameObjectHandle::GameObjectHandle(GameObject* a_object) {
    m_value = a_object->m_handle.m_value;
}

// 0x8002744C
GameObjectHandle::GameObjectHandle(const GameObject& a_object) {
    m_value = a_object.m_handle.m_value;
}

// 0x80027458
GameObjectHandle& GameObjectHandle::operator=(GameObject* a_object) {
    if (a_object != 0) {
        m_value = a_object->m_handle.m_value;
    } else {
        m_value = 0;
    }
    return *this;
}

// 0x80027478
bool GameObjectHandle::operator==(GameObject* a_object) const {
    return m_value == a_object->m_handle.m_value;
}
