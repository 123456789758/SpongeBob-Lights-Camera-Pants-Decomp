// The file name is made up (the original's isn't known).
// An object type (0x2C) that has a single-animation part (see unk_800DF3FC.cpp). The names are
// made up.
#include "game/objects/unk_800DF2A8.h"
#include "game/objects/unk_800DF3FC.h"

// 0x800DF2A8
// Made as an object of its own type
Struct_800DF2A8::Struct_800DF2A8(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
}

// 0x800DF2F0
Struct_800DF2A8::~Struct_800DF2A8() {
}

// 0x800DF358
// Sets it up from its data, and gives it its part
bool Struct_800DF2A8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_800DF480(this, data);
    return true;
}

// 0x800DF3A4
// Unloads it
bool Struct_800DF2A8::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x800DF3C4
// Releases it
void Struct_800DF2A8::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x800DF3E4
// Its type
unsigned int Struct_800DF2A8::fn_vt44() {
    return 0x2C;
}
