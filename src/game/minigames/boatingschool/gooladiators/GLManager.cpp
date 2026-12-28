// Goo-ladiators: the arena's manager object (type 0x49), which makes the IThink_GL_Manager think
// part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/GLManager.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.h"
#include "game/effects/FxP2P.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"

// 0x8014DA88
GLManager::GLManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x8014DAD0
GLManager::~GLManager() {
}

// 0x8014DB38
bool GLManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_GL_Manager(this, static_cast<GLManagerData*>(a_data));
    return true;
}

// 0x8014DB84
bool GLManager::Unload() {
    return ScriptedObject::Unload();
}

// 0x8014DBA4
void GLManager::OnLoaded() {
    ScriptedObject::OnLoaded();
}
