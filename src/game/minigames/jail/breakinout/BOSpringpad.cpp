// Breakin' Out: the springpads' object: it makes their think part (IThink_BO_Springpad.cpp) and
// loads the animation set its data names.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "game/system/GameObjectType.h"

// 0x80226574
BOSpringpad::BOSpringpad(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x802265D4
BOSpringpad::~BOSpringpad() {
}

// 0x8022664C
bool BOSpringpad::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_animSetName = static_cast<BOSpringpadData*>(a_data)->m_animSetName;
    m_think = CreateIThink_BO_Springpad(this, a_data);
    return true;
}

// 0x802266A4
// Stops its animations first
bool BOSpringpad::Unload() {
    if (m_animate != 0) {
        AnimController* anim = m_animate->m_controller;
        if (anim != 0) {
            anim->FadeOutAll(0.0f);
            anim->Reset();
        }
    }
    return GameObject::Unload();
}

// 0x80226708
void BOSpringpad::OnLoaded() {
    GameObject::OnLoaded();
    LoadAnimations();
}

// 0x8022673C
// The mover is set up once everything is loaded
void BOSpringpad::OnPostLoaded() {
    GameObject::OnPostLoaded();
    GetThink()->SetUpMover();
}

// 0x80226774
void BOSpringpad::LoadAnimations() {
    if (m_animate != 0 && m_animate->m_controller != 0) {
        m_animate->m_controller->LoadSet(m_animSetName.CStr());
    }
}

// 0x802267B4
IThink_BO_Springpad* BOSpringpad::GetThink() {
    return (IThink_BO_Springpad*)m_think;
}

// 0x802267BC
unsigned int BOSpringpad::GetType() {
    return GOT_BO_SPRINGPAD;
}
