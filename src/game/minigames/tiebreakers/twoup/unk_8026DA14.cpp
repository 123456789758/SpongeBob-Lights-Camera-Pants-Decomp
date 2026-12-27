// Two Up: The object type (0x7A) whose mode part is the manager (see unk_8026A104.cpp). The file
// name and the names in it are made up.
#include "game/minigames/tiebreakers/twoup/unk_8026DA14.h"
#include "game/minigames/tiebreakers/twoup/unk_8026A104.h"

// The type 0x7A object's data
struct Struct_8026DAC4_Data : public Struct_80027AC4 {
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
};

// 0x8026DA14
// Makes it on the given handle
Struct_8026DA14::Struct_8026DA14(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x8026DA5C
// Its destructor
Struct_8026DA14::~Struct_8026DA14()
{
}

// 0x8026DAC4
// Sets it up from its data and gives it its mode part
bool Struct_8026DA14::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    Struct_8026DAC4_Data* d = static_cast<Struct_8026DAC4_Data*>(data);
    unk70 = d->unk78;
    unk74 = d->unk7C;
    unk34 = fn_8026A730(this, d);
    return true;
}

// 0x8026DB20
void Struct_8026DA14::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}
