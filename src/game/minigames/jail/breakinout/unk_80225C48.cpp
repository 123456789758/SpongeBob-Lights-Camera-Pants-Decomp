// Breakin' Out: The manager: an object (type 0x72) that keeps lists of the watch lights, the
// springpads, the players and the inmates and a mode part made from its data. The file name and the
// names in it are made up.
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "engine/animation/unk_8001C9D4.h"

// 0x80225C48
// Makes the arena
Struct_80225C48::Struct_80225C48(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80225CD4
// Frees its lists
Struct_80225C48::~Struct_80225C48() {
}

// 0x80225DA0
// Sets it up from its data: makes its mode part
bool Struct_80225C48::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_802351B0(this, reinterpret_cast<Struct_802350B4_Data*>(data));
    return true;
}

// 0x80225DEC
// Unloads it
bool Struct_80225C48::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x80225E0C
// Its resources have loaded
void Struct_80225C48::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80225E2C
// Its mode part
Struct_802350B4* Struct_80225C48::fn_80225E2C() {
    return static_cast<Struct_802350B4*>(unk34);
}

// 0x80225E34
// Adds or takes out an object of its first list
void Struct_80225C48::fn_80225E34(const Struct_80026CAC& h, bool add) {
    if (add) {
        if (unk70.fn_find(h) == -1) {
            unk70.fn_80009A94(h);
        }
    } else {
        unsigned int i = unk70.fn_find(h);
        if (i != -1) {
            unk70.fn_eraseOrdered(i);
        }
    }
}

// 0x80225F94
// Adds or takes out an object of its second list
void Struct_80225C48::fn_80225F94(const Struct_80026CAC& h, bool add) {
    if (add) {
        if (unk80.fn_find(h) == -1) {
            unk80.fn_80009A94(h);
        }
    } else {
        unsigned int i = unk80.fn_find(h);
        if (i != -1) {
            unk80.fn_eraseOrdered(i);
        }
    }
}

// 0x802260F4
// Adds or takes out an object of its third list, telling its mode part of a new one
void Struct_80225C48::fn_802260F4(const Struct_80026CAC& h, bool add) {
    if (add) {
        if (unk90.fn_find(h) == -1) {
            unk90.fn_80009A94(h);
        }
        static_cast<Struct_802350B4*>(unk34)->fn_80235FB4(Struct_80026CAC(h));
    } else {
        unsigned int i = unk90.fn_find(h);
        if (i != -1) {
            unk90.fn_eraseOrdered(i);
        }
    }
}

// 0x80226268
// Adds or takes out an object of its fourth list
void Struct_80225C48::fn_80226268(const Struct_80026CAC& h, bool add) {
    if (add) {
        if (unkA0.fn_find(h) == -1) {
            unkA0.fn_80009A94(h);
        }
    } else {
        unsigned int i = unkA0.fn_find(h);
        if (i != -1) {
            unkA0.fn_eraseOrdered(i);
        }
    }
}
