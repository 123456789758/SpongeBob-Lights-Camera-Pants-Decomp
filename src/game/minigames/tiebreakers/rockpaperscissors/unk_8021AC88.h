#ifndef GAME_UNK_8021AC88_H
#define GAME_UNK_8021AC88_H

#include "engine/objects/unk_80027A14.h"

// Rock, Paper, Scissors: The manager's object (unk_8021AC88.cpp). The names are made up.

// What the manager's object is made from
struct Struct_8021AC88_Data : public Struct_80027AC4 {
    /* 0x78 */ int unk78[2];
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
};

// The manager's object (type 0x78)
class Struct_8021AC88 : public Struct_80027A14 {
public:
    Struct_8021AC88(const Struct_80026CAC& h);
    virtual ~Struct_8021AC88();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x8021ADCC
    // Its type
    virtual unsigned int fn_vt44() { return 0x78; }

    // The rounds needed to win (by the profile's difficulty)
    /* 0x70 */ int unk70[2];
    /* 0x78 */ float unk78;  // how long a beat lasts
    /* 0x7C */ float unk7C;  // the earliest and latest a hand may be struck, in beats
    /* 0x80 */ float unk80;
};

#endif
