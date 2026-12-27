#ifndef GAME_UNK_801D7BC4_H
#define GAME_UNK_801D7BC4_H

#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8005CC4C.h"

// The Bouncers: The object that spawns food for the three trays (unk_801D7BC4.cpp). Placeholder
// names throughout.

// What the spawner is made from
struct Struct_801D7BC4_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ const char* unk7C;
    // The three kinds of food
    /* 0x80 */ const char* unk80[3];
    /* 0x8C */ const char* unk8C;
};

// The spawner of the food that falls onto the trays (type 102)
class Struct_801D7BC4 : public Struct_80027A14 {
public:
    Struct_801D7BC4(const Struct_80026CAC& h);
    virtual ~Struct_801D7BC4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x801D8210
    virtual unsigned int fn_vt44() {
        return 102;
    }

    // Drops a new piece of food for tray i (0 if it's too soon or there's none to make)
    Struct_80021F3C* fn_801D7ED8(int i);
    // Takes a piece of food off the list of the falling ones
    void fn_801D8004(const Struct_80026CAC& h);
    // A falling piece of food of the given kind (on a bad tray or not)
    Struct_80026CAC fn_801D80C4(int other);
    // How many pieces of food are falling
    int fn_801D81F8();

    // The food that's falling
    /* 0x70 */ Struct_8005CC4C<Struct_80026CAC> unk70;
    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ Struct_8009A2A8 unk84;
    /* 0x88 */ Struct_8009A2A8 unk88[3];
    /* 0x94 */ Struct_8009A2A8 unk94;
    // The food each tray's spawner made first
    /* 0x98 */ Struct_80026CAC unk98[3];
    // How long each tray has waited, and has to
    /* 0xA4 */ float unkA4[3];
    /* 0xB0 */ float unkB0[3];
};

#endif
