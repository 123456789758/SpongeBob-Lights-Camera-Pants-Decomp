// The file name is made up (the original's isn't known).
// The slots behind the handles: each object gets one, and freeing the object raises the slot's
// generation, so old handles find nothing. Freed slots are reused. Also the makers that create each
// type of object. The names are made up; unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/util/ValueArray.h"

// How many objects have handles
static int s_objectCount;
// The first free slot (0 for none: slot 0 is never handed out)
static unsigned int s_firstFreeSlot;

Array<GameObjectSlot> g_objectSlots;  // the slots
// What makes the objects of each type
static ValueArray<GameObjectMaker*> s_objectMakers;

// 0x80026ADC
void InitGameObjectSlots() {
    g_objectSlots.Resize(1);
    g_objectSlots.m_data[0].m_object = 0;
    g_objectSlots.m_data[0].m_generation = 0;
    g_objectSlots.m_data[0].m_nextFree = 0;
    s_firstFreeSlot = 0;
    s_objectMakers.Resize(0);
    s_objectMakers.m_growStep = 0x40;  // grows by this many
}

// 0x80026B68
void ShutdownGameObjectSlots() {
    for (unsigned int i = 0; i < s_objectMakers.m_size; i++) {
        if (s_objectMakers.m_data[i] != 0) {
            delete s_objectMakers.m_data[i];
            s_objectMakers.m_data[i] = 0;
        }
    }
    g_objectSlots.Clear();
    s_objectMakers.Clear();
}

// 0x80026C30
bool RegisterGameObjectType(int a_type, GameObjectMaker* a_maker) {
    if (a_type >= s_objectMakers.m_size) {
        s_objectMakers.Resize(a_type + 1);
    }
    if (s_objectMakers.m_data[a_type] != 0) {
        return false;
    }
    s_objectMakers.m_data[a_type] = a_maker;
    return true;
}

// 0x80026CAC
GameObject* CreateGameObject(unsigned int a_type) {
    if (a_type >= s_objectMakers.m_size || s_objectMakers.m_data[a_type] == 0) {
        return 0;
    }
    // A free slot (a new one if none are)
    GameObjectHandle handle;
    unsigned int index;
    GameObjectSlot* slot;
    if (s_firstFreeSlot == 0) {
        index = g_objectSlots.m_size;
        slot = &g_objectSlots.AddNew();
        slot->m_generation = 0;
        slot->m_nextFree = 0;
    } else {
        index = s_firstFreeSlot;
        GameObjectSlot& freed = g_objectSlots.m_data[index];
        s_firstFreeSlot = freed.m_nextFree;
        freed.m_nextFree = 0;
        slot = &freed;
    }
    unsigned short generation = slot->m_generation;
    handle.m_parts.m_slot = index;
    handle.m_parts.m_generation = generation;
    GameObject* object = s_objectMakers.m_data[a_type]->Make(handle);
#if AVOID_UB
    // making the object may have made others, which can move the slots
    slot = &g_objectSlots.m_data[index];
#endif
    if (object == 0) {
        // The slot goes back on the free list
        slot->m_nextFree = s_firstFreeSlot;
        s_firstFreeSlot = index;
    } else {
        slot->m_object = object;
        s_objectCount++;
    }
    return object;
}

// 0x80026E04
void FreeGameObjectHandle(GameObject* a_object) {
    if (GetObject(a_object->m_handle) == 0) {
        return;
    }
    GameObjectHandle& handle = a_object->m_handle;
    GameObjectSlot& slot = g_objectSlots[handle.m_parts.m_slot];
    slot.m_generation++;
    slot.m_nextFree = s_firstFreeSlot;
    s_firstFreeSlot = handle.m_parts.m_slot;
    s_objectCount--;
}
