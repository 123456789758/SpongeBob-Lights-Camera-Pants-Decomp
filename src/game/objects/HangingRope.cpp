// The file name is made up (the original's isn't known).
// HangingRope, a rope hanging from another object that a character climbs; its think part is
// IThink_ClimbRope. The names are made up; unknown things keep their address names.
// A leftover: no level places a HangingRope, so nothing makes one.
#include "game/objects/HangingRope.h"
#include "game/objects/IThink_Line.h"
#include "game/objects/IThink_ClimbRope.h"
#include "engine/objects/parts/Module.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/world/World.h"
#include "engine/files/ResourceSystem.h"
#include "engine/util/Clock.h"
#include "game/system/GameObjectType.h"
#include <new>

// 0x800B81F8
HangingRope::HangingRope(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
    m_animSetName = "";
    m_meshName = "";
    m_anchorName = "";
    unk7C = "";
    m_controller = -1;
    m_isControllerLocked = false;
    m_inputX = g_zeroVector2f.x;
    m_inputY = g_zeroVector2f.y;
}

// 0x800B8304
HangingRope::~HangingRope() {
}

// 0x800B83A0
bool HangingRope::Init(World* a_world, ObjectData* a_data) {
    HangingRopeData* ropeData = static_cast<HangingRopeData*>(a_data);
    ScriptedObject::Init(a_world, a_data);
    if (m_render != 0) {
        m_render->m_preDraw = (void (*)(IRender*))&UpdateClimbRopeMesh;
    }
    m_animSetName = ropeData->m_animSetName;
    m_meshName = ropeData->m_meshName;
    m_anchorName = ropeData->m_anchorName;
    unk7C = ropeData->unk88;
    m_controller = ropeData->m_controller;
    m_think = CreateIThink_ClimbRope(this, reinterpret_cast<ClimbRopeData*>(a_data));
    return true;
}

// 0x800B843C
// Stops the animations first
bool HangingRope::Unload() {
    if (m_animate != 0) {
        AnimController* blender = m_animate->m_controller;
        if (blender != 0) {
            blender->FadeOutAll(0.0f);
            blender->Reset();
        }
    }
    return GameObject::Unload();
}

// 0x800B84A0
void HangingRope::OnLoaded() {
    GameObject::OnLoaded();
    LoadAnimationSet();
}

// 0x800B84D4
void HangingRope::LoadAnimationSet() {
    if (m_animate != 0) {
        AnimController* blender = m_animate->m_controller;
        if (blender != 0) {
            blender->LoadSet(m_animSetName.CStr());
        }
    }
}

// 0x800B8514
unsigned int HangingRope::GetType() {
    return GOT_HANGING_ROPE;
}
