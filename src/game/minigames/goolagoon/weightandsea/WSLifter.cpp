// Weight & Sea: The object of a lifter (Larry, or the whale Don), which is given the lifter's think
// part. The file name and the names in it are made up.

#include "game/minigames/goolagoon/weightandsea/WSLifter.h"
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Lifter.h"
#include "game/players/PlayerObject.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Manager.h"
#include "engine/objects/GameObject.h"

// 0x8019D4A4
WSLifter::WSLifter(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0)
{
}

// 0x8019D4EC
WSLifter::~WSLifter()
{
}

// 0x8019D554
// Sets it up and gives it its think part
bool WSLifter::Init(World* a_world, ObjectData* a_data)
{
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_WS_Lifter(this, reinterpret_cast<IThink_WS_LifterData*>(a_data));
    return true;
}

// 0x8019D5A0
bool WSLifter::Unload()
{
    return GenericPlayer::Unload();
}

// 0x8019D5C0
void WSLifter::OnLoaded()
{
    GenericPlayer::OnLoaded();
}
