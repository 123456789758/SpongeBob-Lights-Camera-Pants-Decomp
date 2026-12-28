// The file name is made up (the original's isn't known).
// AnimControlObject, object type 0x40: a scripted object whose think part (IThink_AnimControl)
// blends three animations. The names are made up.
#include "game/objects/AnimControlObject.h"
#include "game/objects/IThink_AnimControl.h"
#include "engine/objects/parts/Module.h"

// 0x80127590
AnimControlObject::AnimControlObject(const GameObjectHandle& a_handle, int a_type) : ScriptedObject(a_handle, a_type) {
}

// 0x801275D4
AnimControlObject::~AnimControlObject() {
}

// 0x8012763C
bool AnimControlObject::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_AnimControl(this, a_data);
    return true;
}

// 0x80127688
// Stops the animations first
bool AnimControlObject::Unload() {
    if (m_animate != 0) {
        AnimController* controller = m_animate->m_controller;
        controller->FadeOutAll(0.0f);
        controller->Reset();
    }
    return GameObject::Unload();
}

// 0x801276E4
// Gives the blender the think part's animation set
void AnimControlObject::OnLoaded() {
    GameObject::OnLoaded();
    if (m_animate != 0) {
        m_animate->m_controller->LoadSet(static_cast<IThink_AnimControl*>(m_think)->m_animSetName);
    }
}
