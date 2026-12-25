// The file name is made up (the original's isn't known).
// What makes the level: the first of the game's systems. The names are made up.
#include "game/system/unk_800D1A88.h"
#include "game/system/unk_800CB2A0.h"
#include "engine/system/unk_80020014.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x800D1A88
Struct_800D1A88::Struct_800D1A88() {
}

// 0x800D1AC4
Struct_800D1A88::~Struct_800D1A88() {
}

// 0x800D1B24
Struct_8005DF84* Struct_800D1A88::fn_vt2C() {
    return new Struct_800CB2A0;
}

// 0x800D1B5C
bool Struct_800D1A88::fn_vt10(float dt) {
    return Struct_80061BC0::fn_vt10(dt);
}

// 0x800D1B7C
bool Struct_800D1A88::fn_vt14(float dt) {
    return Struct_80061BC0::fn_vt14(dt);
}

// 0x800D1B9C
void Struct_800D1A88::fn_vt1C(bool b) {
    Struct_80061BC0::fn_vt1C(b);
    if (lbl_804E67C8 != 0) {
        static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_vt84(b);
    }
}
