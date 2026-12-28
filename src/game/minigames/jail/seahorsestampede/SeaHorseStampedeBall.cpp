// Seahorse Stampede: The ball's object (SeaHorseStampedeBall), type GOT_SEA_HORSE_STAMPEDE_BALL,
// whose think part is IThink_SeaHorseStampede_Ball (IThink_SeaHorseStampede_Ball.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

#include "game/minigames/jail/seahorsestampede/SeaHorseStampedeBall.h"
#include "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Ball.h"

#include "engine/world/World.h"
#include "game/system/GameObjectType.h"

// 0x8029A528
SeaHorseStampedeBall::SeaHorseStampedeBall(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x8029A570
SeaHorseStampedeBall::~SeaHorseStampedeBall() {
}

// 0x8029A5D8
// Also makes the think part from the data
bool SeaHorseStampedeBall::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_SeaHorseStampede_Ball(this, static_cast<IThink_SeaHorseStampede_BallData*>(a_data));
    return true;
}

// 0x8029A624
bool SeaHorseStampedeBall::Unload() {
    return GameObject::Unload();
}

// 0x8029A644
void SeaHorseStampedeBall::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x8029A664
unsigned int SeaHorseStampedeBall::GetType() {
    return GOT_SEA_HORSE_STAMPEDE_BALL;
}
