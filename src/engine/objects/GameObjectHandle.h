#ifndef ENGINE_GAMEOBJECTHANDLE_H
#define ENGINE_GAMEOBJECTHANDLE_H

// The file name is made up (the original's isn't known).
// Handles to game objects, safe to keep: looking one up gives NULL once the object is freed. The names
// are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"

class GameObject;

// A slot a handle points at
struct GameObjectSlot {
    // The object, if the slot is still of that generation
    GameObject* Get(unsigned short a_generation) { return m_generation == a_generation ? m_object : 0; }

    /* 0x00 */ GameObject* m_object;
    /* 0x04 */ unsigned short m_generation;  // its generation
    /* 0x06 */ unsigned short m_nextFree;
};

// The slots
extern Array<GameObjectSlot> g_objectSlots;

// A handle to an object: its slot and the slot's generation at the time (0 is no object)
union GameObjectHandle {
    // 0x80044B6C
    GameObjectHandle() { m_value = 0; }
    // With this, a handle made for a call is passed without another copy
    GameObjectHandle(const GameObjectHandle& a_handle) { m_value = a_handle.m_value; }
    GameObjectHandle(GameObject* a_object);
    GameObjectHandle(const GameObject& a_object);
    GameObjectHandle& operator=(GameObject* a_object);
    bool operator==(GameObject* a_object) const;
    // 0x800615C8
    bool operator==(const GameObjectHandle& a_handle) const { return m_value == a_handle.m_value; }
    // The object (NULL if it's been freed). The same as GetObject, but where this one is used, the
    // original reads the slot before the call's other arguments.
    GameObject* Get() const { return g_objectSlots.m_data[m_parts.m_slot].Get(m_parts.m_generation); }

    /* 0x00 */ unsigned int m_value;
    // The generation (high half) and the slot (low half)
    /* 0x00 */ struct {
        /* 0x00 */ unsigned short m_generation;
        /* 0x02 */ unsigned short m_slot;
    } m_parts;
};

// The object of a handle (NULL if it's been freed). The variants below differ only in the code they
// give.
inline GameObject* GetObject(const GameObjectHandle& a_handle) {
    const GameObjectSlot& slot = g_objectSlots.m_data[a_handle.m_parts.m_slot];
    return slot.m_generation == a_handle.m_parts.m_generation ? slot.m_object : 0;
}
inline GameObject* LookUpHandle(const GameObjectHandle& a_handle) {
    const GameObjectSlot& slot = g_objectSlots.m_data[a_handle.m_parts.m_slot];
    if (slot.m_generation == a_handle.m_parts.m_generation) {
        return slot.m_object;
    }
    return 0;
}
// Through a copy of the handle
inline GameObject* GetObjectCopy(const GameObjectHandle& a_handle) {
    GameObjectHandle copy = a_handle;
    return GetObject(copy);
}
// The object as a T
template <class T>
inline T* Deref(GameObjectHandle a_handle) {
    T* object = static_cast<T*>(LookUpHandle(a_handle));
    return object != 0 ? object : 0;
}

#endif
