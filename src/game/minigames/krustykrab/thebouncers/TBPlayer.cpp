// The Bouncers: A player's object (type 103): takes what it needs from its data, gets its think part
// (IThink_TB_Player) and has the tray follow before it's drawn.
// The file name is made up (the original's isn't known). The names are made up too.

#include "engine/objects/parts/IRenderPart.h"
#include "game/minigames/krustykrab/thebouncers/TBPlayer.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Player.h"
#include "game/system/GameObjectType.h"

// 0x801D8218
TBPlayer::TBPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x801D82A8
TBPlayer::~TBPlayer() {
}

// 0x801D8338
bool TBPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    TBPlayerData* data = reinterpret_cast<TBPlayerData*>(a_data);
    m_teamManagerName = data->m_teamManagerName;
    m_color = data->m_color;
    m_trayName = data->m_trayName;
    m_trayBone = data->m_trayBone;
    m_catchHeight = data->m_catchHeight;
    unk94 = data->unkD8;
    m_moveTime = data->m_moveTime;
    m_moveStretch = data->m_moveStretch;
    unkA0 = data->unkE4;
    m_think = CreateIThink_TB_Player(this, a_data);
    if (m_render != 0) {
        m_render->m_preDraw = TB_PreDrawPlayer;
    }
    return true;
}

// 0x801D83F0
void TBPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x801D8410
unsigned int TBPlayer::GetType() {
    return GOT_TB_PLAYER;
}
