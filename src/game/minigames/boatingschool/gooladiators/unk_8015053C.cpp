// Goo-ladiators: The hook's object (type 0x4A): it gives itself the hook's part (unk_8014DEFC.cpp),
// keeps the beam that part draws and gives it back when it's freed. The file name and the names in
// it are made up.
#include "game/minigames/boatingschool/gooladiators/unk_8015053C.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8015B4D4.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DEFC.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"

// 0x8015053C
Struct_8015053C::Struct_8015053C(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
    unk70 = 0;
}

// 0x8015058C
Struct_8015053C::~Struct_8015053C() {
}

// 0x801505F4
// Sets it up, gives it the hook's part and draws the beam
bool Struct_8015053C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk70 = fn_80064600(static_cast<Struct_8015053C_Data*>(data)->unk78);
    unk34 = fn_8014E144(this, static_cast<Struct_8015053C_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_8014E638);
    }
    return true;
}

// 0x80150668
// Gets the beam it draws
void Struct_8015053C::fn_vt0C() {
    unk70 = reinterpret_cast<int>(fn_800646AC(unk70));
    Struct_80021F3C::fn_vt0C();
}
