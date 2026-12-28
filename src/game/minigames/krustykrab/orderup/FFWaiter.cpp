// Order Up: The waiter's object (type 0x4C): a player object whose think part is the waiter
// (IThink_FF_Waiter.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/krustykrab/orderup/FFWaiter.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_Waiter.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "game/system/GameObjectType.h"

// 0x80161D1C
FFWaiter::FFWaiter(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80161D64
FFWaiter::~FFWaiter() {
}

// 0x80161DCC
bool FFWaiter::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_FF_Waiter(this, reinterpret_cast<IThink_FF_WaiterData*>(a_data));
    return true;
}

// 0x80161E18
bool FFWaiter::Unload() {
    return GenericPlayer::Unload();
}

// 0x80161E38
void FFWaiter::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x80161E58
unsigned int FFWaiter::GetType() {
    return GOT_FF_WAITER;
}
