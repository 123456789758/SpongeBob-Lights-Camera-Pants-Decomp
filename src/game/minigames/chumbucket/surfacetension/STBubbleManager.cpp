// Surface Tension: The bubble manager object: its script and its think part
// (IThink_ST_BubbleManager.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/chumbucket/surfacetension/STBubbleManager.h"
#include "game/minigames/chumbucket/surfacetension/IThink_ST_BubbleManager.h"

// 0x80138BB8
STBubbleManager::STBubbleManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0) {
}

// 0x80138C00
STBubbleManager::~STBubbleManager() {
}

// 0x80138C68
bool STBubbleManager::Init(World* a_world, ObjectData* a_data) {
    STBubbleManagerData* data = static_cast<STBubbleManagerData*>(a_data);
    GameObject::Init(a_world, a_data);
    if (data->m_scriptData != 0) {
        m_script = CreateIScript(this, data->m_scriptData, data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_ST_BubbleManager(this, static_cast<IThink_ST_BubbleManagerData*>(a_data));
    return true;
}

// 0x80138CF8
bool STBubbleManager::Unload() {
    return GameObject::Unload();
}

// 0x80138D18
void STBubbleManager::OnLoaded() {
    GameObject::OnLoaded();
}
