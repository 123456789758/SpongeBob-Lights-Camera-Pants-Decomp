// Flingin' & Swingin': A climbing hold (type 0x42): it adds itself to its hold manager and loads
// its animations. Its think part is in IThink_FS_ClimbingHold.cpp.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/downtown/flinginandswingin/FSClimbingHold.h"
#include "game/minigames/downtown/flinginandswingin/FSClimbingHoldManager.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHold.h"
#include "engine/objects/parts/Module.h"
#include "engine/world/World.h"

// 0x8014A890
FSClimbingHold::FSClimbingHold(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x8014A928
FSClimbingHold::~FSClimbingHold() {
}

// 0x8014A9B8
bool FSClimbingHold::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    const FSClimbingHoldData* data = static_cast<const FSClimbingHoldData*>(a_data);
    m_managerName = data->m_managerName;
    m_isSlingshot = data->m_isSlingshot > 0;
    m_linkedHoldName = data->m_linkedHoldName;
    m_animSetName = data->m_animSetName;
    m_think = CreateIThink_FS_ClimbingHold(this, a_data);
    return true;
}

// 0x8014AA3C
void FSClimbingHold::OnLoaded() {
    GameObject::OnLoaded();
    GameObject* manager = m_world->FindObject(m_managerName.CStr());
    m_manager = manager;
    static_cast<FSClimbingHoldManager*>(manager)->AddHold(GameObjectHandle(this));
    if (m_animate != 0) {
        m_animate->m_controller->LoadSet(m_animSetName.CStr());
    }
}
