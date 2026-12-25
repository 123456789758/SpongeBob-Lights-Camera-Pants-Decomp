// The file name is made up (the original's isn't known).
// The display object, which shows a GUI in the world. The names are made up.

#include "game/ui/unk_801E47AC.h"
#include "game/ui/unk_801F85F0.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/ui/unk_801F65A4.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "engine/objects/unk_80027A14.h"
#include "game/ui/unk_801F7948.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/text/unk_800A14C0.h"
#include "gmCallScript.h"

void fn_801F88FC(Struct_80042090* part);

// 0x801F85F0
Struct_801F85F0::Struct_801F85F0(const Struct_80026CAC& h) : Struct_80027A14(h, 0), unk7C(0) {
    unk70 = 0.0f;
}

// 0x801F8648
Struct_801F85F0::~Struct_801F85F0() {
}

// 0x801F86B0
// Sets it up from its data
bool Struct_801F85F0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80021F3C::fn_vt24(world, data);
    Struct_801F86B0_Data* d = static_cast<Struct_801F86B0_Data*>(data);
    unk74 = d->unk78;
    fn_800A1AB0(unk74);
    unk78 = d->unk7C != 0;
    unk79 = d->unk7D != 0;
    unk7C = new Struct_801E47AC;
    if (d->unk6C != 0) {
        unk24 = fn_80046EA8(this, d->unk6C, d->fn_findChunk(0xA0006));
    }
    if (d->unk74 != 0) {
        unk44 = fn_80048B6C(world->unk64, this, d->unk74);
    }
    fn_80022A30();
    unk38 = fn_80042014(this, (void (*)())fn_801F88FC);
    fn_8002294C();
    if (d->unk68 != 0) {
        unk2C = fn_80030604(this, d->unk68, &unk6C->unk10);
    }
    unk34 = fn_801F7948(this, d);
    return true;
}

// 0x801F8800
// Draws the GUI where the object is
void Struct_801F85F0::fn_801F8800(float dt) {
    if (unk78) {
        unk70 = dt;
        if (unk7C != 0) {
            RwMatrix m = *RwFrameGetLTM(unk6C);
            unk7C->fn_801E4E30(&m);
            unk7C->fn_vt10(dt);
        }
    }
}

// 0x801F88FC
// Draws the GUI (its render part's callback)
void fn_801F88FC(Struct_80042090* part) {
    Struct_801F85F0* o = static_cast<Struct_801F85F0*>(part->Struct_80023F8C::unk4);
    if (o->unk78 && o->unk7C != 0) {
        o->unk7C->fn_vt14(o->unk70);
    }
}

// 0x801F8948
bool Struct_801F85F0::fn_vt34() {
    if (unk7C != 0) {
        unk7C->fn_vt18();
        if (unk7C != 0) {
            delete unk7C;
            unk7C = 0;
        }
        unk7C = 0;
    }
    return Struct_80027A14::fn_vt34();
}

// 0x801F89C8
void Struct_801F85F0::fn_vt0C() {
    Struct_80027A14::fn_vt0C();
}

// 0x801F89E8
unsigned int Struct_801F85F0::fn_vt44() {
    return 81;
}
