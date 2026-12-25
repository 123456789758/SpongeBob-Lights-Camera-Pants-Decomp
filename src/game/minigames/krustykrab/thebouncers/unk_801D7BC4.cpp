// The Bouncers: The spawner of the food that falls onto the three trays (type 102): it drops new
// pieces of food, keeps the list of the falling ones and says which kind the next one is. The file
// name and the names in it are made up.
// NON-MATCHING: 4 functions

#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7BC4.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8428.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/world/unk_8006E550.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8218.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DC55C.h"

// 0x801D7BC4
Struct_801D7BC4::Struct_801D7BC4(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
    for (int i = 0; i < 3; i++) {
        unk98[i].unk0 = 0;
        unkA4[i] = 0.0f;
        unkB0[i] = 0.0f;
    }
}

// 0x801D7CD0
Struct_801D7BC4::~Struct_801D7BC4() {
}

// 0x801D7D88
bool Struct_801D7BC4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    // NON-MATCHING: first draft
    Struct_80027A14::fn_vt24(world, data);
    Struct_801D7BC4_Data* d = static_cast<Struct_801D7BC4_Data*>(data);
    unk80 = d->unk78;
    unk84 = d->unk7C;
    for (int i = 0; i < 3; i++) {
        unk88[i] = d->unk80[i];
    }
    unk94 = d->unk8C;
    unk34 = Struct_801DC5E8::fn_801DC5E8(this, data);
    return true;
}

// 0x801D7E20
void Struct_801D7BC4::fn_vt0C() {
    // NON-MATCHING: first draft
    Struct_80021F3C::fn_vt0C();
    const char* room = unk60[0]->unk2C->unk8;
    for (int i = 0; i < 3; i++) {
        Struct_80021F3C* o = unk50->fn_vt48(unk88[i].fn_80069074(), 0, room, true);
        unk98[i] = o;
        Struct_801D8004* part = static_cast<Struct_801D8004*>(o->unk34);
        part->fn_801D9390(this);
        o->unk38->fn_80023FD4(false);
    }
}

// 0x801D7ED8
Struct_80021F3C* Struct_801D7BC4::fn_801D7ED8(int i) {
    // NON-MATCHING: first draft
    if (i < 0 || i >= 3) {
        return 0;
    }
    if (unkA4[i] < unkB0[i]) {
        return 0;
    }
    Struct_80021F3C* o =
        unk50->fn_vt48(unk88[i].fn_80069074(), 0, unk60[0]->unk2C->unk8, true);
    if (o == 0) {
        return 0;
    }
    Struct_801D8004* part = static_cast<Struct_801D8004*>(o->unk34);
    if (unk70.unk4 >= unk70.unk8) {
        unk70.fn_grow(unk70.unk4 + 1, false);
    }
    new (&unk70.unk0[unk70.unk4]) Struct_80026CAC(o);
    unk70.unk4++;
    part->fn_801D9390(this);
    part->fn_801D9248(static_cast<Struct_801DC5E8*>(unk34)->fn_801DCF9C(true), i);
    unkA4[i] = 0.0f;
    return o;
}

// 0x801D8004
void Struct_801D7BC4::fn_801D8004(const Struct_80026CAC& h) {
    unsigned int i = unk70.fn_find(h);
    if (i != -1) {
        unk70.fn_eraseOrdered(i);
    }
    static_cast<Struct_801DC5E8*>(unk34)->fn_801DD160();
}

// 0x801D80C4
Struct_80026CAC Struct_801D7BC4::fn_801D80C4(bool other) {
    // NON-MATCHING: first draft
    Struct_801DC5E8* part = static_cast<Struct_801DC5E8*>(unk34);
    int n = part->fn_801DD134(0);
    Struct_801DC55C* s = part->fn_801DD144(0);
    for (int i = 0; i < n; i++, s++) {
        Struct_80021F3C* o = fn_getObject(unk70.unk0[s->unk0]);
        Struct_801D8004* food = static_cast<Struct_801D8004*>(o->unk34);
        if ((other && s->unk8 % 2 == 0 && food->unk208 % 2 == 0) ||
            (!other && s->unk8 % 2 == 1 && food->unk208 % 2 == 1)) {
            return Struct_80026CAC(o);
        }
    }
    return Struct_80026CAC();
}

// 0x801D81F8
int Struct_801D7BC4::fn_801D81F8() {
    return unk70.unk4;
}

// 0x801D8210
unsigned int Struct_801D7BC4::fn_vt44() {
    return 102;
}
