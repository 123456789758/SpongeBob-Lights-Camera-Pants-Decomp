#ifndef GAME_UNK_801F85F0_H
#define GAME_UNK_801F85F0_H

#include "engine/objects/unk_80027A14.h"

class Struct_801E47AC;

// The display object, which shows a GUI in the world (unk_801F85F0.cpp). The names are made up.

// What the display object is made from
struct Struct_801F86B0_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;  // the font file
    /* 0x7C */ unsigned char unk7C;
    /* 0x7D */ unsigned char unk7D;
};

// An object that shows a GUI in the world (object type 81)
class Struct_801F85F0 : public Struct_80027A14 {
public:
    Struct_801F85F0(const Struct_80026CAC& h);
    virtual ~Struct_801F85F0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();

    // Draws the GUI where the object is
    void fn_801F8800(float dt);

    /* 0x70 */ float unk70;        // the last frame's time
    /* 0x74 */ const char* unk74;  // the font file
    /* 0x78 */ bool unk78;         // whether it's shown
    /* 0x79 */ bool unk79;         // whether it takes input
    /* 0x7C */ Struct_801E47AC* unk7C;
};

#endif
