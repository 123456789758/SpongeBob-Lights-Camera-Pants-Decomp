// Flippin' Out: The character behind the kitchen's bench (type 0x38): the object that gets the part
// that makes it a character (unk_801090C0.cpp). The file name and the names in it are made up.
#include "game/minigames/krustykrab/flippinout/unk_80104C34.h"
#include "game/minigames/krustykrab/flippinout/unk_801090C0.h"
#include "engine/objects/unk_80021BB0.h"

// 0x80104C34
// The character's object
Struct_80104C34::Struct_80104C34(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x80104C7C
Struct_80104C34::~Struct_80104C34() {
}

// 0x80104CE4
// Sets it up from its data: the part that makes it a character
bool Struct_80104C34::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B73C8::fn_vt24(world, data);
    unk34 = fn_80109184(this, data);
    return true;
}

// 0x80104D30
bool Struct_80104C34::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x80104D50
void Struct_80104C34::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}
