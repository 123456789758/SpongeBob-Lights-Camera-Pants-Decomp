// Surf Resc-Goo: The object of the manager, which is given its script and the manager's think part.
// The file name and the names in it are made up.

#include "game/minigames/goolagoon/surfrescgoo/SRManager.h"
#include "game/minigames/goolagoon/surfrescgoo/IThink_SR_Manager.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/DisplayLayout.h"
#include "game/system/GameObjectType.h"

// 0x80218B80
SRManager::SRManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x80218BC8
SRManager::~SRManager() {
}

// 0x80218C30
// Gets its script and its think part
bool SRManager::Init(World* a_world, ObjectData* a_data) {
    GameObject::Init(a_world, a_data);
    IThink_SR_ManagerData* data = static_cast<IThink_SR_ManagerData*>(a_data);
    if (data->m_scriptData != 0) {
        m_script = CreateIScript(this, data->m_scriptData, data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_SR_Manager(this, data);
    return true;
}

// 0x80218CC0
bool SRManager::Unload() {
    return GameObject::Unload();
}

// 0x80218CE0
void SRManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80218D00
unsigned int SRManager::GetType() {
    return GOT_SR_MANAGER;
}
