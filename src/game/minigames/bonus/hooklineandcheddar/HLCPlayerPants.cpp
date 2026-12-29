// Hook, Line & Cheddar: The stretching pants' object (type 0x8E), which makes the pants' think part
// (see IThink_HLC_PlayerPants.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/hooklineandcheddar/HLCPlayerPants.h"
#include "game/minigames/bonus/hooklineandcheddar/IThink_HLC_PlayerPants.h"
#include "game/system/SBZone.h"
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "engine/objects/parts/Module.h"
#include "engine/rendering/RenderSystem.h"
#include "game/system/GameObjectType.h"

// 0x802B4030
HLCPlayerPants::HLCPlayerPants(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0)
{
}

// 0x802B4090
HLCPlayerPants::~HLCPlayerPants()
{
}

// 0x802B4108
bool HLCPlayerPants::Init(World* world, ObjectData* data)
{
    ScriptedObject::Init(world, data);
    HLCPlayerPantsData* pantsData = static_cast<HLCPlayerPantsData*>(data);
    m_animSetName = pantsData->m_animSetName;
    unk74 = pantsData->unk7C;
    m_reach = pantsData->m_reach;
    //! @bug: the pants' data in the level ends at 0x84, so these two read the start of their model's
    //! data, which follows it (nothing reads the copies)
#if AVOID_UB || FIX_BUGS
    unk7C = 0.0f;
    unk80 = 0.0f;
#else
    unk7C = pantsData->unk84;
    unk80 = pantsData->unk88;
#endif
    m_think = CreateIThink_HLC_PlayerPants(this, pantsData);
    return true;
}

// 0x802B4180
void HLCPlayerPants::OnLoaded()
{
    GameObject::OnLoaded();
    if (m_animate != 0) {
        m_animate->m_controller->LoadSet(m_animSetName.m_chars);
    }
}

// 0x802B41C4
unsigned int HLCPlayerPants::GetType()
{
    return GOT_HLC_PLAYER_PANTS;
}
