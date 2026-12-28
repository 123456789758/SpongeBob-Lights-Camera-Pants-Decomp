// The Tide Piper: The jellyfish object: it gets the think part from its data, loads its animation
// set and remembers its scale.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jellyfishfields/thetidepiper/Jellyfish.h"
#include "game/minigames/jellyfishfields/thetidepiper/IThink_Jellyfish.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/util/SharedString.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmCallScript.h"
#include "engine/math/MatrixUtil.h"

// 0x800DC068
Jellyfish::Jellyfish(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
    m_scaleX = 1.0f;
    m_scaleY = 1.0f;
    m_scaleZ = 1.0f;
}

// 0x800DC0D8
Jellyfish::~Jellyfish() {
}

// 0x800DC150
bool Jellyfish::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_animSetName = static_cast<JellyfishData*>(a_data)->m_animSetName;
    m_think = CreateIThink_Jellyfish(this, static_cast<JellyfishData*>(a_data));
    return true;
}

// 0x800DC1A8
// Stops its animations first
bool Jellyfish::Unload() {
    if (m_animate != 0) {
        AnimController* blender = m_animate->m_controller;
        if (blender != 0) {
            blender->FadeOutAll(0.0f);
            blender->Reset();
        }
    }
    return ScriptedObject::Unload();
}

// 0x800DC20C
void Jellyfish::ReadScale() {
    MatrixGetScale(&m_frame->modelling, (Vector3*)&m_scaleX);
}

// 0x800DC238
void Jellyfish::OnLoaded() {
    GameObject::OnLoaded();
    ReadScale();
    LoadAnims();
}

// 0x800DC27C
void Jellyfish::LoadAnims() {
    if (m_animate != 0) {
        AnimController* blender = m_animate->m_controller;
        if (blender != 0) {
            blender->LoadSet(m_animSetName.CStr());
        }
    }
}
