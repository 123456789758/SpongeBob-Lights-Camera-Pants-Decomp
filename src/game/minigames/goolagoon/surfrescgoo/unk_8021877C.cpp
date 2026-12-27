// Surf Resc-Goo: A widget that shows one of two other widgets. The file name and the names in it are
// made up.

#include "game/minigames/goolagoon/surfrescgoo/unk_8021877C.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_80218D18.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/unk_801E1008.h"

// 0x8021877C
// Makes a switching widget
Struct_8021877C::Struct_8021877C(const Struct_8009A2A8& name) : Struct_801E8300(name) {
    unk78 = false;
    unk74 = 0;
}

// 0x80218804
// Destroys it
Struct_8021877C::~Struct_8021877C() {
    fn_vt1C();
}

// 0x802188A8
// Shows the widgets for b and hides the others
void Struct_8021877C::fn_802188A8(bool b) {
    unk78 = b;
    if (unk74 == 0) {
        Struct_801E8300* off = unk4->fn_801E1E7C(unk7C[0]);
        Struct_801E8300* on = unk4->fn_801E1E7C(unk84[0]);
        if (off != 0) {
            off->fn_vt28(!b);
        }
        if (on != 0) {
            on->fn_vt28(b);
        }
    } else if (unk74 == 1) {
        Struct_801E8300* a = unk4->fn_801E1E7C(unk7C[0]);
        Struct_801E8300* c = unk4->fn_801E1E7C(unk84[0]);
        Struct_801E8300* d = unk4->fn_801E1E7C(unk7C[1]);
        Struct_801E8300* e = unk4->fn_801E1E7C(unk84[1]);
        if (a != 0) {
            a->fn_vt28(b);
        }
        if (c != 0) {
            c->fn_vt28(b);
        }
        if (d != 0) {
            d->fn_vt28(!b);
        }
        if (e != 0) {
            e->fn_vt28(!b);
        }
    }
}

// 0x80218A38
// Sets the mode
void Struct_8021877C::fn_80218A38(int mode) {
    unk74 = mode;
}

// 0x80218A40
// Copies the widget onto another of its type
bool Struct_8021877C::fn_vt20(Struct_801E8300* dst) {
    if (Struct_801E8300::fn_vt20(dst)) {
        if (dst != 0 && dst->fn_vt2C() == 5) {
            Struct_8021877C* w = static_cast<Struct_8021877C*>(dst);
            if (w != 0) {
                w->unk78 = unk78;
                w->unk74 = unk74;
                w->unk7C[0] = unk7C[0];
                w->unk7C[1] = unk7C[1];
                w->unk84[0] = unk84[0];
                w->unk84[1] = unk84[1];
                return true;
            }
        }
    }
    return false;
}

// 0x80218AF8
// Sets the name of one of the widgets
void Struct_8021877C::fn_80218AF8(bool selected, bool i, const Struct_8009A2A8& name) {
    if (selected) {
        unk84[i] = name;
    } else {
        unk7C[i] = name;
    }
}

// 0x80218B4C
// Gets it
Struct_8009A2A8* Struct_8021877C::fn_80218B4C(bool selected, bool i) {
    if (selected) {
        return &unk84[i];
    }
    return &unk7C[i];
}

// 0x80218B78
// Its type
int Struct_8021877C::fn_vt2C() {
    return 5;
}
