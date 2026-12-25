// Goo-ladiators: The object of type 0x4B: it finds the 0x4E object with the name it's given among
// the objects hung on it, hides them, and has the goo part (unk_8015C524.cpp) for it. The file name
// and the names in it are made up.
// NON-MATCHING: 2 functions
#include "game/minigames/boatingschool/gooladiators/unk_8015CA78.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015C524.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016B468.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016CE00.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/world/unk_8006E550.h"
#include <string.h>

extern "C" {
int stricmp(const char* a, const char* b);
}

// 0x8015CA78
Struct_8015CA78::Struct_8015CA78(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
    unk70 = 0;
    unk74.unk0 = 0;
}

// 0x8015CAD0
Struct_8015CA78::~Struct_8015CA78() {
}

// 0x8015CB38
// Sets it up from its data: its name, and the part that goes with it
bool Struct_8015CA78::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_8015CA78_Data* d = static_cast<Struct_8015CA78_Data*>(data);
    Struct_80027A14::fn_vt24(world, data);
    unk70 = d->unk78;
    unk34 = fn_8015C58C(this, d);
    return true;
}

// 0x8015CB8C
bool Struct_8015CA78::fn_vt34() {
    return Struct_80021F3C::fn_vt34();
}

// 0x8015CBAC
// Finds the 0x4E object with its name among the objects hung on it, and hides them all
void Struct_8015CA78::fn_vt0C() {
    // NON-MATCHING: first draft
    for (Struct_8002CF54* c = fn_80022E30()->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        Struct_8016CE00* o = static_cast<Struct_8016CE00*>(c->fn_80023F9C());
        if (o != 0 && o->unk38 != 0 && o->fn_vt44() == 0x4E) {
            if (stricmp(o->unk70, unk70) == 0) {
                unk74 = o->fn_80061590();
            }
            o->unk38->fn_80023FD4(false);
        }
    }
    Struct_8015C524* part = static_cast<Struct_8015C524*>(unk34);
    if (part != 0) {
        part->fn_8015C6E4(true, part->unk38);
    }
    Struct_80021F3C::fn_vt0C();
}

// The object h is a handle to (0 if it's gone)
static inline Struct_80021F3C* fn_objectOf(const Struct_80026CAC& handle) {
    // NON-MATCHING: first draft
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return o;
    }
    return 0;
}

// 0x8015CCA0
// Gives the 0x4E object it points at a handle
void Struct_8015CA78::fn_8015CCA0(const Struct_80026CAC& h) const {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_objectOf(unk74);
    if (o != 0 && fn_8016CFF8(o) != 0) {
        static_cast<Struct_8016B468*>(fn_8016CFF8(o))->fn_setRider(h);
    }
}

// 0x8015CD48
unsigned int Struct_8015CA78::fn_vt44() {
    return 0x4B;
}
