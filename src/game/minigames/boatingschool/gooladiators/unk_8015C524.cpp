// Goo-ladiators: The goo part that goes with the objects of type 0x4B (unk_8015CA78.cpp): it keeps
// a number for the 0x4E object the 0x4B object points at, shows the render part when the number is
// high enough, and starts that object's part playing. The file name and the names in it are made
// up.
// NON-MATCHING: 1 function
#include "game/minigames/boatingschool/gooladiators/unk_8015C524.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016B468.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015CA78.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016CE00.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_80042014.h"
#include <new>
#include "gmMachine.h"

// 0x8015C524
Struct_8015C524::~Struct_8015C524() {
}

// 0x8015C58C
// Makes the part for o from data: the numbers it keeps for the 0x4E object
Struct_8015C524* fn_8015C58C(Struct_80021F3C* o, Struct_8015CA78_Data* data) {
    Struct_8015C524* p = new (fn_800959F4(sizeof(Struct_8015C524), 0)) Struct_8015C524;
    p->fn_vt10(o);
    p->unk2C = data->unk7C;
    p->unk30 = data->unk80;
    fn_8015CA54(lbl_804E6770);
    return p;
}

// 0x8015C660
// Releases it
void Struct_8015C524::fn_vt0C() {
    this->~Struct_8015C524();
    fn_80095A24(this);
}

// 0x8015C6A4
// Does nothing
void Struct_8015C524::fn_vt2C(float dt) {
}

// 0x8015C6A8
// Switches it on, with nothing started
bool Struct_8015C524::fn_vt14() {
    fn_8015C6CC();
    return true;
}

// 0x8015C6CC
// Forgets what it started
void Struct_8015C524::fn_8015C6CC() {
    unk34 = 0.0f;
    unk38 = 0.0f;
    unk40 = 0;
}

// 0x8015C6E4
// Keeps the number, and shows the object's render part if it's on and the number is at least 0.6
void Struct_8015C524::fn_8015C6E4(bool on, float level) {
    unk38 = level;
    bool show = unk38 >= 0.6f;
    if (!on) {
        show = false;
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (o != 0) {
        Struct_80042090* part = o->unk38;
        if (part != 0) {
            part->fn_80023FD4(show);
        }
    }
}

// 0x8015C738
// Does nothing
void Struct_8015C524::fn_vt18() {
}

// 0x8015C73C
// Whether the 0x4E object it started is still playing
bool Struct_8015C524::fn_8015C73C() {
    if (unk28.unk0 == 0) {
        return false;
    }
    Struct_80021F3C* o = fn_getObject(fn_started());
    Struct_8016B468* p = fn_8015CA24(o != 0 ? o : 0);
    if (p != 0) {
        return p->fn_8016B7A0();
    }
    return false;
}

// 0x8015C7C8
// Its animation's length, scaled to f
float Struct_8015C524::fn_8015C7C8(float f) {
    // NON-MATCHING: first draft
    Struct_8016B468* p = fn_8015C8B8();
    if (p != 0) {
        float speed = p->fn_8016C650(1.0f);
        return p->fn_8016C5F8() * (f / speed);
    }
    return 0.0f;
}

// 0x8015C840
// Its animation's length, at its number (unk34)
float Struct_8015C524::fn_8015C840() {
    Struct_8016B468* p = fn_8015C8B8();
    if (p != 0) {
        return p->fn_8016C650(unk34);
    }
    return 0.0f;
}

// 0x8015C884
// The 0x4E object's number (0 if there's none)
float Struct_8015C524::fn_8015C884() {
    Struct_8016B468* p = fn_8015C8B8();
    if (p != 0) {
        return p->unk218;
    }
    return 0.0f;
}

// 0x8015C8B8
// The part of the 0x4E object the object it's a part of points at (0 if none)
Struct_8016B468* Struct_8015C524::fn_8015C8B8() const {
    Struct_8015CA78* o = static_cast<Struct_8015CA78*>(Struct_80023F8C::unk4);
    if (o == 0) {
        return 0;
    }
    Struct_80021F3C* target = fn_getObject(o->fn_target());
    target = target != 0 ? target : 0;
    if (target == 0) {
        return 0;
    }
    return fn_8015CA24(target);
}

// 0x8015C944
// Starts the 0x4E object's part playing, and keeps its handle
void Struct_8015C524::fn_8015C944(bool b) {
    Struct_8016B468* p = fn_8015C8B8();
    if (p != 0) {
        p->fn_8016B7B4(unk34, unk3C, unk38, unk40, b);
        unk28 = p->Struct_80023F8C::unk4->unk58;
    }
}

// 0x8015CA24
// The part of o, an object of type 0x4E (0 if there's no object)
Struct_8016B468* fn_8015CA24(Struct_80021F3C* o) {
    if (o != 0) {
        return static_cast<Struct_8016B468*>(fn_8016CFF8(o));
    }
    return 0;
}

// 0x8015CA54
// Gives the scripts the functions of this type (it has none)
void fn_8015CA54(gmMachine* a_machine) {
}
