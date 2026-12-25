// Goo-ladiators: The object the pinball rides on (type 0x48): a player object that gives itself the
// rider's part (unk_801506B8.cpp), remembers where it started and which way it was facing, and puts
// itself on the table's list of pinballs. Also the two functions that get the rider's part of an
// object and say whether it can be picked up. The file name and the names in it are made up.
#include "game/minigames/boatingschool/gooladiators/unk_8014DBDC.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014AAD8.h"
#include "game/minigames/boatingschool/gooladiators/unk_801506B8.h"
#include "game/effects/unk_800A6FC4.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"

inline Struct_80007C74::Struct_80007C74() {}

// 0x8014DBDC
Struct_8014DBDC::Struct_8014DBDC(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
    unk88 = lbl_804C0F60;
    unk94 = lbl_804C0F60;
    unkA0 = 1.7f;
    unk80 = 0;
    unk84 = 0;
}

// 0x8014DC70
Struct_8014DBDC::~Struct_8014DBDC() {
}

// 0x8014DCD8
// Sets it up in world from data, and gives it its part
bool Struct_8014DBDC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B73C8::fn_vt24(world, data);
    Struct_8015099C_Data* d = reinterpret_cast<Struct_8015099C_Data*>(data);
    unk80 = d->unkC8;
    unk84 = d->unkCC;
    unkA0 = d->unkD0;
    unk34 = fn_8015099C(this, d);
    return true;
}

// 0x8014DD3C
// Loads it and unloads it
bool Struct_8014DBDC::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x8014DD5C
// Frees it, and puts itself on the table's list
void Struct_8014DBDC::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
    Struct_801506B8* part = fn_8014DE5C(this);
    if (part != 0) {
        Struct_8014AAD8* table = fn_8014DE5C(this)->fn_80150D20();
        if (table != 0) {
            table->fn_8014BF10(this);
        }
    }
}

// 0x8014DDB4
void Struct_8014DBDC::fn_vt10() {
    Struct_80021F3C::fn_vt10();
    fn_8014DE5C(this)->fn_80152BF0();
}

// 0x8014DDEC
void Struct_8014DBDC::fn_vt28() {
    fn_8014DE20();
    Struct_80021F3C::fn_vt28();
}

// 0x8014DE20
// Remembers where it is and which way it's facing
void Struct_8014DBDC::fn_8014DE20() {
    unk88 = fn_posOf(this);
    unk94 = fn_facing(this);
}

// 0x8014DE5C
// The rider's part of the object o (0 if it has none)
Struct_801506B8* fn_8014DE5C(Struct_80021F3C* o) {
    return static_cast<Struct_801506B8*>(o->unk34);
}

// 0x8014DE64
// Whether the rider's part of o can be picked up
bool fn_8014DE64(const Struct_80021F3C* o) {
    Struct_801506B8* part = static_cast<Struct_801506B8*>(o->unk34);
    if (part == 0) {
        return false;
    }
    if (part->unk6B4 != 0 || part->fn_invincible() || part->fn_80151FBC()) {
        return false;
    }
    return true;
}
