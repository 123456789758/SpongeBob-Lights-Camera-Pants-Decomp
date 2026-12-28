// The file name is made up (the original's isn't known).
// The mini map's object (type 0x8C), whose think part is the mini map. The names are made up.
#include "game/ui/MiniMap.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/IThinkMiniMap.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/widgets/TextWidget.h"
#include "engine/camera/Camera.h"
#include "game/system/GameObjectType.h"

// 0x802B08FC
MiniMap::MiniMap(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x802B0944
MiniMap::~MiniMap()
{
}

// 0x802B09AC
bool MiniMap::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThinkMiniMap(this, (MiniMapData*)a_data);
    return true;
}

// 0x802B09F8
bool MiniMap::Unload()
{
    return GameObject::Unload();
}

// 0x802B0A18
void MiniMap::OnLoaded()
{
    GameObject::OnLoaded();
}

// 0x802B0A38
unsigned int MiniMap::GetType()
{
    return GOT_MINI_MAP;
}
