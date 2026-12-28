// Machine Meltdown: the machine object, whose think part is IThink_MM_Machine.
// The file and class names are made up (the originals aren't known).
#include "game/minigames/chumbucket/machinemeltdown/MMMachine.h"
#include "game/minigames/chumbucket/machinemeltdown/IThink_MM_Machine.h"
#include "game/system/GameObjectType.h"

// 0x8015C41C
MMMachine::MMMachine(const GameObjectHandle& a_handle, int a_type) : AnimControlObject(a_handle, a_type) {
}

// 0x8015C460
MMMachine::~MMMachine() {
}

// 0x8015C4C8
bool MMMachine::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_MM_Machine(this, static_cast<IThink_MM_MachineData*>(a_data));
    return true;
}

// 0x8015C514
unsigned int MMMachine::GetType() {
    return GOT_MM_MACHINE;
}
