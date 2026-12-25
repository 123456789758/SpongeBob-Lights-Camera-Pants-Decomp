#ifndef GAME_UNK_801DFD70_H
#define GAME_UNK_801DFD70_H

#include "engine/objects/unk_80027A14.h"

class Struct_801E00A8;

// The Bouncers: The path object (unk_801DFD70.cpp) and its data. Placeholder names throughout.

// The object of type 0x68: a path with a spawner and a group of points
class Struct_801DFD70 : public Struct_80027A14 {
public:
    Struct_801DFD70(const Struct_80026CAC& h);
    virtual ~Struct_801DFD70();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x801DFF04
    // Its type
    virtual unsigned int fn_vt44() { return 0x68; }

    /* 0x70 */ Struct_8009A2A8 unk70;  // the spawner's name
    /* 0x74 */ Struct_8009A2A8 unk74;  // the points' group
    /* 0x78 */ bool unk78;             // whether the points run backwards
};

// The path object's data, after the engine's
struct Struct_801DFE6C_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x18];
    /* 0x78 */ const char* unk78;  // the spawner's name
    /* 0x7C */ const char* unk7C;  // the points' group
    /* 0x80 */ int unk80;          // whether the points run backwards
};

#endif
