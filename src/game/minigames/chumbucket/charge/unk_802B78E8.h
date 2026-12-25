#ifndef GAME_UNK_802B78E8_H
#define GAME_UNK_802B78E8_H

#include "engine/objects/unk_80027A14.h"

// Charge!: The object of type 0x91, which waits for three flattened charge objects of one
// checkpoint (unk_802B78E8.cpp); its part is in unk_802B7A3C.cpp. The names are made up.

// The object of type 0x91
class Struct_802B78E8 : public Struct_80027A14 {
public:
    Struct_802B78E8(const Struct_80026CAC& h);
    virtual ~Struct_802B78E8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x802B7A24
    virtual unsigned int fn_vt44() { return 0x91; }
};

#endif
