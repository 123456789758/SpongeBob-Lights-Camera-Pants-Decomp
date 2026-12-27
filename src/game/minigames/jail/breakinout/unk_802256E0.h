#ifndef GAME_UNK_802256E0_H
#define GAME_UNK_802256E0_H

#include "engine/objects/unk_80027A14.h"

// Breakin' Out: The object type that keeps a mode part made from its data (another unit makes the
// part) and takes one of its resources while it's loaded (unk_802256E0.cpp). The names are made up.

class Struct_802267DC;

// What the object is made from: the name of the resource it takes
struct Struct_802256E0_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
};

// An object (type 0x76) that takes one of its resources while it's loaded
class Struct_802256E0 : public Struct_80027A14 {
public:
    Struct_802256E0(const Struct_80026CAC& h);
    virtual ~Struct_802256E0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // Its mode part
    Struct_802267DC* fn_8022584C();
    // 0x80225854
    // Its type
    virtual unsigned int fn_vt44() { return 0x76; }

    // The index of the resource it takes, then the resource
    /* 0x70 */ int unk70;
};

#endif
