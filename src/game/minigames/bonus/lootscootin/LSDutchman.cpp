// Loot Scootin': The Dutchman's object (type 0x84): it gives itself the Dutchman's think part
// (IThink_LS_Dutchman.cpp). The file name is made up (the original's isn't known). The names are
// made up.
#include "game/minigames/bonus/lootscootin/LSDutchman.h"
#include "game/minigames/bonus/lootscootin/IThink_LS_Dutchman.h"

// 0x802938FC
LSDutchman::LSDutchman(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80293944
LSDutchman::~LSDutchman() {
}

// 0x802939AC
bool LSDutchman::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_LS_Dutchman(this, static_cast<LSDutchmanData*>(a_data));
    return true;
}

// 0x802939F8
void LSDutchman::OnLoaded() {
    GameObject::OnLoaded();
    LS_GetDutchmanThink(this)->LoadAnimations();
}

// 0x80293A30
IThink_LS_Dutchman* LS_GetDutchmanThink(GameObject* a_object) {
    return static_cast<IThink_LS_Dutchman*>(a_object->m_think);
}
