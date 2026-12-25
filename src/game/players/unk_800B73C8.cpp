// The file name is made up (the original's isn't known).
// A player object that can be made as any type, which the minigames' player objects are derived
// from. The names are made up.
// NON-MATCHING: 1 function
#include "game/players/unk_800B608C.h"
#include "game/players/unk_80193844.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"
#include "dolphin/os.h"
#include <new>

// The mode part of an object of type 0x22 (unk_80193844.h's Struct_80193844), as this unit
// reads it: it takes what's at 0x140 as a name, where unk_800BE874.h has a float.
class Struct_801938C8 : public Struct_8002CE84 {
public:
    // The name the animation blender is given
    /* 0x140 */ const char* unk140;
};

// 0x800B73C8
// Made as a player object of its own type
Struct_800B73C8::Struct_800B73C8(const Struct_80026CAC& h, int type) : Struct_800B608C(h, type | 0x400) {
}

// 0x800B7410
Struct_800B73C8::~Struct_800B73C8() {
}

// 0x800B7478
// Sets it up from its data, and has its mode part made
bool Struct_800B73C8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    fn_vt5C(data);
    return true;
}

// 0x800B74CC
// Makes its mode part if the data is of its type
void Struct_800B73C8::fn_vt5C(Struct_80022270* data) {
    if (data->unk58[1] == fn_vt44()) {
        unk34 = fn_801938C8(this, reinterpret_cast<Struct_800BEBE8_Data*>(data));
    }
}

// 0x800B752C
// Stops its animation, then unloads it
bool Struct_800B73C8::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* a = unk30->unkB0;
        a->fn_8001D09C(0.0f);
        a->fn_8001CC84();
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x800B7588
// Unloads it, and gives the animation blender the name its mode part has
void Struct_800B73C8::fn_vt0C() {
    Struct_800B608C::fn_vt0C();
    fn_800B763C();
}

// 0x800B75BC
void Struct_800B73C8::fn_vt4C() {
    Struct_800B608C::fn_vt4C();
}

// 0x800B75DC
void Struct_800B73C8::fn_vt50() {
    Struct_800B608C::fn_vt50();
}

// 0x800B75FC
bool Struct_800B73C8::fn_vt54(float d) {
    return Struct_800B608C::fn_vt54(d);
}

// 0x800B761C
bool Struct_800B73C8::fn_vt58(float d) {
    return Struct_800B608C::fn_vt58(d);
}

// 0x800B763C
// Gives the animation blender the name its mode part has
void Struct_800B73C8::fn_800B763C() {
    // NON-MATCHING: first draft
    if (unk30 != 0) {
        unk30->unkB0->fn_8001D32C(static_cast<Struct_801938C8*>(unk34)->unk140);
    }
}

// 0x800B7684
unsigned int Struct_800B73C8::fn_vt44() {
    return 0x22;
}
