// The file name is made up (the original's isn't known).
// GenericPlayer, the player object the minigames' player objects derive from; its think part is
// IThink_GenericPlayer.
// The names are made up, after the GenericPlayer_ script function.
#include "game/players/PlayerObject.h"
#include "game/players/IThink_GenericPlayer.h"
#include "engine/objects/parts/Module.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IPfx.h"
#include "gmCallScript.h"
#include "dolphin/os.h"
#include <new>

// 0x800B73C8
GenericPlayer::GenericPlayer(const GameObjectHandle& a_handle, int a_type)
    : PlayerObject(a_handle, a_type | TYPE_FLAG_GENERIC_PLAYER) {
}

// 0x800B7410
GenericPlayer::~GenericPlayer() {
}

// 0x800B7478
bool GenericPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    CreateThink(a_data);
    return true;
}

// 0x800B74CC
void GenericPlayer::CreateThink(ObjectData* a_data) {
    if (a_data->m_type == GetType()) {
        m_think = CreateIThink_GenericPlayer(this, reinterpret_cast<IThinkPlayerData*>(a_data));
    }
}

// 0x800B752C
// Stops the animations first
bool GenericPlayer::Unload() {
    if (m_animate != 0) {
        AnimController* blender = m_animate->m_controller;
        blender->FadeOutAll(0.0f);
        blender->Reset();
    }
    return GameObject::Unload();
}

// 0x800B7588
void GenericPlayer::OnLoaded() {
    PlayerObject::OnLoaded();
    LoadAnimationSet();
}

// 0x800B75BC
void GenericPlayer::Die() {
    PlayerObject::Die();
}

// 0x800B75DC
void GenericPlayer::Respawn() {
    PlayerObject::Respawn();
}

// 0x800B75FC
bool GenericPlayer::AddHealth(float a_amount) {
    return PlayerObject::AddHealth(a_amount);
}

// 0x800B761C
bool GenericPlayer::AddPower(float a_amount) {
    return PlayerObject::AddPower(a_amount);
}

// 0x800B763C
void GenericPlayer::LoadAnimationSet() {
    if (m_animate != 0) {
        m_animate->m_controller->LoadSet(static_cast<IThinkPlayer*>(m_think)->m_animSetName);
    }
}
