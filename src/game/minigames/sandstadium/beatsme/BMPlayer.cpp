// Beats Me: The object the players and Squilliam join the minigame as.
// The file name is made up (the original's isn't known), and so are the names.

#include "game/minigames/sandstadium/beatsme/BMPlayer.h"
#include "engine/world/World.h"
#include "game/players/PlayerObject.h"
#include "game/minigames/sandstadium/beatsme/IThink_BM_Player.h"

#include "engine/objects/parts/IPfx.h"
#include "game/system/GameObjectType.h"

// 0x80209A88
BMPlayer::BMPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0)
{
}

// 0x80209AD0
BMPlayer::~BMPlayer()
{
}

// What the player's render part calls before it draws
static void BM_PreDraw(IRender* a_render);

// 0x80209B38
bool BMPlayer::Init(World* a_world, ObjectData* a_data)
{
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_BM_Player(this, reinterpret_cast<IThink_BM_PlayerData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = BM_PreDraw;
    }
    return true;
}

// 0x80209B9C
bool BMPlayer::Unload()
{
    return GenericPlayer::Unload();
}

// 0x80209BBC
void BMPlayer::OnLoaded()
{
    GenericPlayer::OnLoaded();
    GetPlayerPart()->SetAnimBlendTimes();
}

// 0x80209BF4
bool BMPlayer::Load()
{
    return GameObject::Load();
}

// 0x80209C14
void BMPlayer::OnPostLoaded()
{
    GameObject::OnPostLoaded();
}

// 0x80209C34
static void BM_PreDraw(IRender* a_render)
{
    if (a_render == 0 || a_render->IComponent::m_owner == 0 ||
        a_render->IComponent::m_owner->GetType() != GOT_BM_PLAYER) {
        return;
    }
    static_cast<BMPlayer*>(a_render->IComponent::m_owner)->OnPreDraw();
}

// 0x80209C90
IThink_BM_Player* BMPlayer::GetPlayerPart()
{
    return static_cast<IThink_BM_Player*>(m_think);
}

// 0x80209C98
void BMPlayer::OnPreDraw()
{
}
