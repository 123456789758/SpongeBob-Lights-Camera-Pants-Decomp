// The file name is made up (the original's isn't known).
// A part with a single animation, idle. The names are made up.
#include "game/objects/unk_800DF3FC.h"
#include "engine/memory/unk_8009597C.h"

// 0x800DF3FC
Struct_800DF480::~Struct_800DF480() {
}

// 0x800DF480
// Makes the single-animation part for o from its data
Struct_800DF480* fn_800DF480(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_800DF480* part = (Struct_800DF480*)fn_800959F4(sizeof(Struct_800DF480), 0);
    new (part) Struct_800DF480;
    part->fn_vt10(o);
    part->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(data), true);
    return part;
}

// 0x800DF544
// Releases it
void Struct_800DF480::fn_vt0C() {
    this->~Struct_800DF480();
    fn_80095A24(this);
}

// 0x800DF588
// Names its animation
void Struct_800DF480::fn_vt58() {
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
}

// 0x800DF5BC
void Struct_800DF480::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "MinigameName_ExampleMethod";
}
