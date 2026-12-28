// Order Up: The customer's object (type 0x50): a player object whose think part is the customer
// (IThink_FF_Customer.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/krustykrab/orderup/FFCustomer.h"
#include "game/rendering/PrimitivePasses.h"
#include "game/minigames/krustykrab/orderup/IThink_FF_Customer.h"
#include "game/system/GameObjectType.h"

// 0x80175A30
FFCustomer::FFCustomer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x80175A78
FFCustomer::~FFCustomer() {
}

// 0x80175AE0
bool FFCustomer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_FF_Customer(this, a_data);
    return true;
}

// 0x80175B2C
bool FFCustomer::Unload() {
    return GenericPlayer::Unload();
}

// 0x80175B4C
void FFCustomer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x80175B6C
unsigned int FFCustomer::GetType() {
    return GOT_FF_CUSTOMER;
}
