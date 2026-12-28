// Rope Burn: the climber's player object (type 0x57), which gets IThink_RB_Climber as its think
// part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/downtown/ropeburn/RBClimber.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/minigames/downtown/ropeburn/IThink_RB_Climber.h"
#include "engine/world/World.h"

// 0x80190D20
RBClimber::RBClimber(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0)
{
}

// 0x80190D68
RBClimber::~RBClimber()
{
}

// 0x80190DD0
// Sets it up with the climber's think part
bool RBClimber::Init(World* a_world, ObjectData* a_data)
{
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_RB_Climber(this, reinterpret_cast<IThink_RB_ClimberData*>(a_data));
    return true;
}

// 0x80190E1C
bool RBClimber::Unload()
{
    return GenericPlayer::Unload();
}

// 0x80190E3C
void RBClimber::OnLoaded()
{
    GenericPlayer::OnLoaded();
}
