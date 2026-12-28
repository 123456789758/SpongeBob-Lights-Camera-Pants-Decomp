// Blistering Barnacles: the plank's object (type 0x34), which gets IThink_BB_Plank as its think
// part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/downtown/blisteringbarnacles/BBPlank.h"
#include "game/minigames/downtown/blisteringbarnacles/IThink_BB_Plank.h"
#include "engine/objects/parts/IRenderPart.h"

// 0x800EEFB8
BBPlank::BBPlank(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x800EF000
BBPlank::~BBPlank() {
}

// 0x800EF068
// Sets it up from its data, and gives it the plank as its think part
bool BBPlank::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_BB_Plank(this, static_cast<IThink_BB_PlankData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = BB_PlankPreDraw;
    }
    return true;
}

// 0x800EF0CC
bool BBPlank::Unload() {
    return GameObject::Unload();
}

// 0x800EF0EC
void BBPlank::OnLoaded() {
    GameObject::OnLoaded();
}
