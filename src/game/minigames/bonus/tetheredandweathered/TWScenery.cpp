// Tethered & Weathered: The object of type 0x41, which gets the wind blend (IThink_TW_WindAnim.cpp)
// as its think part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/tetheredandweathered/TWScenery.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_WindAnim.h"
#include "game/objects/AnimControlObject.h"

// 0x80126AE0
TWScenery::TWScenery(const GameObjectHandle& a_handle, int a_type) : AnimControlObject(a_handle, a_type) {
}

// 0x80126B24
TWScenery::~TWScenery() {
}

// 0x80126B8C
bool TWScenery::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_TW_WindAnim(this, a_data);
    return true;
}
