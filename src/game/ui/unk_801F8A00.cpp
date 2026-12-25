// The file name is made up (the original's isn't known).
// The base of the game's modules that show screens: it holds the resources a module takes, and lets
// go of them when it stops. The names are made up.
#include "game/ui/unk_801F8A00.h"

// 0x801F8A00
Struct_801F8A00::Struct_801F8A00() {
}

// 0x801F8A80
Struct_801F8A00::~Struct_801F8A00() {
}

// 0x801F8B10
bool Struct_801F8A00::fn_vt0C() {
    return true;
}

// 0x801F8B18
bool Struct_801F8A00::fn_vt10(float dt) {
    return true;
}

// 0x801F8B20
// Lets go of its resources
bool Struct_801F8A00::fn_vt18() {
    unk60.fn_8006454C();
    unk60.fn_800644D4();
    return true;
}
