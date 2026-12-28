// Order Up: The cook's object (type 0x46): a player object whose think part is the cook
// (IThink_FF_KitchenHand.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/krustykrab/orderup/FFKitchenHand.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_KitchenHand.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "game/system/GameObjectType.h"

// 0x80161E70
FFKitchenHand::FFKitchenHand(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80161EB8
FFKitchenHand::~FFKitchenHand() {
}

// 0x80161F20
bool FFKitchenHand::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_FF_KitchenHand(this, reinterpret_cast<IThink_FF_KitchenHandData*>(a_data));
    return true;
}

// 0x80161F6C
bool FFKitchenHand::Unload() {
    return GenericPlayer::Unload();
}

// 0x80161F8C
void FFKitchenHand::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x80161FAC
unsigned int FFKitchenHand::GetType() {
    return GOT_FF_KITCHEN_HAND;
}
