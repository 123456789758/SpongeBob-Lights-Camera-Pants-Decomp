// Charge!: the player's object (type 0x30), which gets the player's think part from its data.
// The file name is made up (the original's isn't known), and so are the names.
#include "game/minigames/chumbucket/charge/ChargePlayer.h"
#include "game/minigames/chumbucket/charge/IThink_Charge_Player.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/world/World.h"
#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// 0x800E3840
ChargePlayer::ChargePlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x800E3888
ChargePlayer::~ChargePlayer() {
}

// 0x800E38F0
bool ChargePlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_Charge_Player(this, reinterpret_cast<IThink_Charge_PlayerData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = &Charge_PreDrawPlayer;
    }
    return true;
}

// 0x800E3954
bool ChargePlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x800E3974
void ChargePlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x800E3994
unsigned int ChargePlayer::GetType() {
    return GOT_CHARGE_PLAYER;
}
