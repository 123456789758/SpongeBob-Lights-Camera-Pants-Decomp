// The file name is made up (the original's isn't known).
// MinigameExample, object type 0x2C: the sample of a minigame's player object, with an
// IThink_MinigameName. The names are made up.
// No level places one.
#include "game/objects/MinigameExample.h"
#include "game/objects/IThink_MinigameName.h"
#include "game/system/GameObjectType.h"

// 0x800DF2A8
MinigameExample::MinigameExample(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x800DF2F0
MinigameExample::~MinigameExample() {
}

// 0x800DF358
bool MinigameExample::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_MinigameName(this, a_data);
    return true;
}

// 0x800DF3A4
bool MinigameExample::Unload() {
    return GenericPlayer::Unload();
}

// 0x800DF3C4
void MinigameExample::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x800DF3E4
unsigned int MinigameExample::GetType() {
    return GOT_MINIGAME_EXAMPLE;
}
