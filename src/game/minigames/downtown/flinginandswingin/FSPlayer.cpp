// Flingin' & Swingin': The player object (type 0x44): it copies its data and makes its think part
// (IThink_FS_Player.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/downtown/flinginandswingin/FSPlayer.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_Player.h"

// 0x8013A068
FSPlayer::FSPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x8013A128
FSPlayer::~FSPlayer() {
}

// 0x8013A1D0
bool FSPlayer::Init(World* a_world, ObjectData* a_data) {
    FSPlayerData* data = static_cast<FSPlayerData*>(a_data);
    PlayerObject::Init(a_world, a_data);
    m_managerName = data->m_managerName;
    m_connectionName = data->m_connectionName;
    m_connectionIndex = data->m_connectionIndex;
    m_swooshName = data->m_swooshName;
    m_trailRed = data->m_trailRed;
    m_trailGreen = data->m_trailGreen;
    m_trailBlue = data->m_trailBlue;
    m_brakeEffectName = data->m_brakeEffectName;
    m_minHoldsToContemplate = data->m_minHoldsToContemplate;
    m_maxHoldsToContemplate = data->m_maxHoldsToContemplate;
    m_minContemplateTime = data->m_minContemplateTime;
    m_maxContemplateTime = data->m_maxContemplateTime;
    m_cursorName = data->m_cursorName;
    m_shadowName = data->m_shadowName;
    m_swishName = data->m_swishName;
    m_think = CreateIThink_FS_Player(this, reinterpret_cast<IThinkPlayerData*>(data));
    return true;
}

// 0x8013A2A8
void FSPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}
