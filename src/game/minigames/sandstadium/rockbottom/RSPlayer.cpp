// Rock Bottom: A player object: it gives itself the player's think part (IThink_RS_Player.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.
#include "game/minigames/sandstadium/rockbottom/RSPlayer.h"
#include "game/minigames/sandstadium/rockbottom/IThink_RS_Player.h"
#include "game/ui/SBHUDisplayModule.h"
#include "engine/world/World.h"

// 0x801958F8
RSPlayer::RSPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0)
{
}

// 0x80195940
RSPlayer::~RSPlayer()
{
}

// 0x801959A8
bool RSPlayer::Init(World* a_world, ObjectData* a_data)
{
    GenericPlayer::Init(a_world, a_data);
    return true;
}

// 0x801959CC
void RSPlayer::CreateThink(ObjectData* a_data)
{
    IThink_RS_PlayerData* playerData = reinterpret_cast<IThink_RS_PlayerData*>(a_data);
    IThink_RS_Player* part = CreateIThink_RS_Player(this, &playerData->m_setup);
    part->SetUp(playerData, true);
    m_think = part;
}

// 0x80195A24
bool RSPlayer::Unload()
{
    return GenericPlayer::Unload();
}

// 0x80195A44
void RSPlayer::OnLoaded()
{
    GenericPlayer::OnLoaded();
}
