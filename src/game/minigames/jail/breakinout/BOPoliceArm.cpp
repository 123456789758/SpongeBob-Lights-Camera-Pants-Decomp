// Breakin' Out: the police arm's object: it makes the think part (IThink_BO_PoliceArm.cpp) and
// holds the arm effect drawn with it.
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/jail/breakinout/BOPoliceArm.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/minigames/jail/breakinout/IThink_BO_PoliceArm.h"
#include "game/minigames/jail/breakinout/IThink_BO_Jailfish.h"

// Draws the arm effect (IThink_BO_PoliceArm.cpp)
extern "C" void BO_DrawPoliceArmEffect(IRender* model);

// 0x802256E0
BOPoliceArm::BOPoliceArm(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
    m_armEffectIndex = 0;
}

// 0x80225730
BOPoliceArm::~BOPoliceArm() {
}

// 0x80225798
bool BOPoliceArm::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_armEffectIndex = FindResourceIndex(static_cast<BOPoliceArmData*>(a_data)->m_armEffectName);
    m_think = CreateIThink_BO_PoliceArm(this, reinterpret_cast<IThink_BO_PoliceArmData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = BO_DrawPoliceArmEffect;
    }
    return true;
}

// 0x8022580C
// The effect's resource is loaded by now
void BOPoliceArm::OnLoaded() {
    m_armEffect = static_cast<FxP2P*>(GetResourceData(m_armEffectIndex));
    GameObject::OnLoaded();
}

// 0x8022584C
IThink_BO_PoliceArm* BOPoliceArm::GetThink() {
    return static_cast<IThink_BO_PoliceArm*>(m_think);
}
