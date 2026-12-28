// The Bouncers: A thrown package's object (type 101): reads how it bounces from its data and loads its
// animations.
// The file name is made up (the original's isn't known). The names are made up too.

#include "engine/objects/parts/Module.h"
#include "game/minigames/krustykrab/thebouncers/TBObject.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Object.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/world/Zone.h"
#include "engine/macros.h"
#include "game/minigames/krustykrab/thebouncers/TBPlayer.h"

// 0x801D7978
TBObject::TBObject(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x801D79D8
TBObject::~TBObject() {
}

// 0x801D7A50
bool TBObject::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    TBObjectData* data = static_cast<TBObjectData*>(a_data);
    m_animSetName = data->m_animSetName;
    for (int i = 0; i < ARRAY_SIZE(m_bounces); i++) {
        m_bounces[i].m_height = data->m_bounces[i].m_height;
        m_bounces[i].m_speed = data->m_bounces[i].m_speed;
        m_bounces[i].m_spin.x = data->m_bounces[i].m_spin.x;
        m_bounces[i].m_spin.y = data->m_bounces[i].m_spin.y;
        m_bounces[i].m_spin.z = data->m_bounces[i].m_spin.z;
        m_bounces[i].m_offsetX = data->m_bounces[i].m_offsetX;
    }
    m_think = CreateIThink_TB_Object(this, a_data);
    return true;
}

// 0x801D7B68
void TBObject::OnLoaded() {
    GameObject::OnLoaded();
    if (m_animate != 0) {
        m_animate->m_controller->LoadSet(m_animSetName.CStr());
    }
}
