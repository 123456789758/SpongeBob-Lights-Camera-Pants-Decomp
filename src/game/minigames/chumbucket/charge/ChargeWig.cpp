// Charge!: the object of the charge wig (type 0x37), a leftover (nothing makes one): it gets the
// wig's think part and loads the wig's animation set.
// The file name is made up (the original's isn't known), and so are the names.
#include "game/minigames/chumbucket/charge/ChargeWig.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Wig.h"
#include "game/objects/IThink_Line.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_KitePlayer.h"
#include "engine/animation/AnimControllerEntry.h"
#include <string.h>

// 0x800F5918
ChargeWig::ChargeWig(const GameObjectHandle& a_handle, int a_type) : ModelObject(a_handle, a_type) {
}

// 0x800F595C
ChargeWig::~ChargeWig() {
}

// 0x800F59C4
bool ChargeWig::Init(World* a_world, ObjectData* a_data) {
    IThink_Charge_WigData* data = static_cast<IThink_Charge_WigData*>(a_data);
    ModelObject::Init(a_world, a_data);
    memcpy(&m_animSetName, &data->m_animSetName, sizeof(m_animSetName));
    m_think = CreateIThink_Charge_Wig(this, data);
    if (m_render != 0) {
        m_render->m_preDraw = Charge_PreDrawWig;
    }
    return true;
}

// 0x800F5A38
// Stops the animations first
bool ChargeWig::Unload() {
    if (m_animate != 0) {
        AnimController* controller = m_animate->m_controller;
        controller->FadeOutAll(0.0f);
        controller->Reset();
    }
    return GameObject::Unload();
}

// 0x800F5A94
void ChargeWig::OnLoaded() {
    GameObject::OnLoaded();
    LoadAnimSet();
}

// 0x800F5AC8
void ChargeWig::LoadAnimSet() {
    if (m_animate != 0) {
        m_animate->m_controller->LoadSet(m_animSetName);
    }
}
