// The file name is made up (the original's isn't known).
// The goalie object: it patrols (IThink_Patrol), and gets its animation set from its data when
// loaded. The names are made up (after its goalie_ animations in the level data).
#include "game/players/Goalie.h"
#include "game/players/IThink_Patrol.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/system/GameObjectType.h"

// 0x800B71D4
Goalie::Goalie(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, TYPE_FLAG_GOALIE) {
}

// 0x800B721C
Goalie::~Goalie() {
}

// 0x800B7284
bool Goalie::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_Patrol(this, a_data);
    m_animSetName = static_cast<GoalieData*>(a_data)->m_animSetName;
    return true;
}

// 0x800B72D8
// Stops the animations first
bool Goalie::Unload() {
    if (m_animate != 0) {
        AnimController* blender = m_animate->m_controller;
        if (blender != 0) {
            blender->FadeOutAll(0.0f);
            blender->Reset();
        }
    }
    return GameObject::Unload();
}

// 0x800B733C
void Goalie::OnLoaded() {
    GameObject::OnLoaded();
    LoadAnimationSet();
}

// 0x800B7370
void Goalie::LoadAnimationSet() {
    if (m_animate != 0) {
        AnimController* blender = m_animate->m_controller;
        if (blender != 0) {
            blender->LoadSet(m_animSetName);
        }
    }
}

// 0x800B73B0
unsigned int Goalie::GetType() {
    return GOT_GOALIE;
}
