// Rubble Rabble: The conveyer's object (RRConveyer), type GOT_RR_CONVEYER, whose think part is
// IThink_RR_Conveyer (IThink_RR_Conveyer.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.
#include "game/minigames/jail/rubblerabble/RRConveyer.h"
#include "game/minigames/jail/rubblerabble/IThink_RR_Conveyer.h"

// 0x80120C44
RRConveyer::RRConveyer(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80120C8C
RRConveyer::~RRConveyer() {
}

// 0x80120CF4
// Also makes the think part from the data
bool RRConveyer::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_RR_Conveyer(this, (IThink_RR_ConveyerData*)a_data);
    return true;
}

// 0x80120D40
bool RRConveyer::Unload() {
    return GameObject::Unload();
}

// 0x80120D60
void RRConveyer::OnLoaded() {
    GameObject::OnLoaded();
}
