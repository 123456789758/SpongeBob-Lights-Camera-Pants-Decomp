// Jellyfish Swish: The player object (type 0x7C), which makes the player's think part (see
// IThink_YoinkPlayer.cpp) and has its render part draw the kelp rope.
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/jellyfishfields/jellyfishswish/YoinkPlayerObject.h"
#include "game/minigames/jellyfishfields/jellyfishswish/IThink_YoinkPlayer.h"
#include "game/system/GameObjectType.h"

// 0x802489C0
YoinkPlayerObject::YoinkPlayerObject(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80248A08
YoinkPlayerObject::~YoinkPlayerObject() {
}

// 0x80248A70
bool YoinkPlayerObject::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_YoinkPlayer(this, static_cast<Yoink_PlayerData*>(static_cast<void*>(a_data)));
    if (m_render != 0) {
        m_render->m_preDraw = Yoink_DrawRope;
    }
    return true;
}

// 0x80248AD4
unsigned int YoinkPlayerObject::GetType() {
    return GOT_YOINK_PLAYER_OBJECT;
}
