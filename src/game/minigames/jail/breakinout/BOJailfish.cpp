// Breakin' Out: the inmates' object: it makes their think part (IThink_BO_Jailfish.cpp) and loads
// the animation set its data names.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jail/breakinout/BOJailfish.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "game/minigames/jail/breakinout/IThink_BO_PoliceArm.h"
#include "game/minigames/jail/breakinout/IThink_BO_Jailfish.h"

// 0x8022586C
BOJailfish::BOJailfish(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x802258CC
BOJailfish::~BOJailfish() {
}

// 0x80225944
bool BOJailfish::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_animSetName = static_cast<BOJailfishData*>(a_data)->m_animSetName;
    m_think = CreateIThink_BO_Jailfish(this, reinterpret_cast<IThink_BO_JailfishData*>(a_data));
    return true;
}

// 0x8022599C
// Stops its animations first
bool BOJailfish::Unload() {
    if (m_animate != 0) {
        AnimController* anim = m_animate->m_controller;
        if (anim != 0) {
            anim->FadeOutAll(0.0f);
            anim->Reset();
        }
    }
    return GameObject::Unload();
}

// 0x80225A00
void BOJailfish::OnLoaded() {
    GameObject::OnLoaded();
    LoadAnimations();
}

// 0x80225A34
void BOJailfish::LoadAnimations() {
    if (m_animate != 0) {
        AnimController* anim = m_animate->m_controller;
        if (anim != 0) {
            anim->LoadSet(m_animSetName.m_chars);
        }
    }
}

// 0x80225A74
IThink_BO_Jailfish* BOJailfish::GetThink() {
    return static_cast<IThink_BO_Jailfish*>(m_think);
}
