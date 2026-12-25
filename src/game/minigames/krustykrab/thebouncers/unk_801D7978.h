#ifndef GAME_UNK_801D7978_H
#define GAME_UNK_801D7978_H

#include "engine/objects/unk_80027A14.h"
#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"

// The Bouncers: The tray object (unk_801D7978.cpp). Placeholder names throughout.

// One leg of the food's flight: how high it goes, how fast, how it spins, and where on the tray it
// lands
struct Struct_801D7978_Bounce {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ RwV3d unk8;
    /* 0x14 */ float unk14;
};

// What a tray is made from
struct Struct_801D7978_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ Struct_801D7978_Bounce unk7C[4];
};

// A tray (type 101)
class Struct_801D7978 : public Struct_80027A14 {
public:
    Struct_801D7978(const Struct_80026CAC& h);
    virtual ~Struct_801D7978();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x801D7BAC
    virtual unsigned int fn_vt44() {
        return 101;
    }

    // The name of the animation it plays
    /* 0x70 */ Struct_8009A2A8 unk70;
    /* 0x74 */ Struct_801D7978_Bounce unk74[4];
};

#endif
