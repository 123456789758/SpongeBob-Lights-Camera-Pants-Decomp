// The file name is made up (the original's isn't known).
// The progress map's object (type 0x8D), which makes the map's part (see
// IThink_ProgressMapManager.cpp). The names are made up.

#include "game/menus/ProgressMapManager.h"
#include "game/menus/IThink_ProgressMapManager.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/IThinkMiniMap.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/widgets/TextWidget.h"
#include "engine/camera/Camera.h"
#include "game/system/GameObjectType.h"

// 0x802B0A50
ProgressMapManager::ProgressMapManager(const GameObjectHandle& a_handle) : GameObject(a_handle, 0)
{
}

// 0x802B0A98
ProgressMapManager::~ProgressMapManager()
{
}

// 0x802B0B00
bool ProgressMapManager::Init(World* a_world, ObjectData* a_data)
{
    GameObject::Init(a_world, a_data);
    IThink_ProgressMapManagerData* data = static_cast<IThink_ProgressMapManagerData*>(a_data);
    if (data->m_script != 0) {
        m_script = CreateIScript(this, data->m_script, a_data->FindChunk(0xA0006));
    }
    m_think = CreateIThink_ProgressMapManager(this, data);
    return true;
}

// 0x802B0B90
bool ProgressMapManager::Unload()
{
    return GameObject::Unload();
}

// 0x802B0BB0
void ProgressMapManager::OnLoaded()
{
    GameObject::OnLoaded();
}

// 0x802B0BD0
unsigned int ProgressMapManager::GetType()
{
    return GOT_PROGRESS_MAP_MANAGER;
}
