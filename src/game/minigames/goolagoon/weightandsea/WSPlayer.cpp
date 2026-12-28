// Weight & Sea: The player's object, which is given the player's think part. The file name and the
// names in it are made up.

#include "game/minigames/goolagoon/weightandsea/WSPlayer.h"
#include "game/players/PlayerObject.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Player.h"
#include "engine/objects/GameObject.h"

// 0x8019D790
WSPlayer::WSPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0)
{
}

// 0x8019D7D8
WSPlayer::~WSPlayer()
{
}

// 0x8019D840
// Sets it up and gives it its think part
bool WSPlayer::Init(World* a_world, ObjectData* a_data)
{
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_WS_Player(this, reinterpret_cast<IThink_WS_PlayerData*>(a_data));
    return true;
}

// 0x8019D88C
bool WSPlayer::Unload()
{
    return GenericPlayer::Unload();
}

// 0x8019D8AC
void WSPlayer::OnLoaded()
{
    GenericPlayer::OnLoaded();
}
