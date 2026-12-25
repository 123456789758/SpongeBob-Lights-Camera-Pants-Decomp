#ifndef GAME_UNK_802B4030_H
#define GAME_UNK_802B4030_H

#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8009A140.h"

// Hook, Line & Cheddar: The stretching arm's object (unk_802B4030.cpp), whose part is in
// unk_802B41DC.cpp. The names are made up.

// The data the arm's object is made from
struct Struct_802B4108_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x18];
    /* 0x78 */ const char* unk78;  // the animation set
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;  // how far it reaches
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
};

// The object with a stretching arm
class Struct_802B4030 : public Struct_80027A14 {
public:
    Struct_802B4030(const Struct_80026CAC& h);
    virtual ~Struct_802B4030();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();

    /* 0x70 */ Struct_8009A2A8 unk70;  // the animation set
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;  // how far it reaches
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
};

#endif
