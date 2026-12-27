#ifndef GAME_UNK_8022586C_H
#define GAME_UNK_8022586C_H

#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8009A140.h"

// Breakin' Out: The object type that keeps a mode part made from its data (another unit makes the
// part) and plays the animation its data names (unk_8022586C.cpp). The names are made up.

class Struct_8022A220;

// What the object is made from: the name of its animation
struct Struct_8022586C_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
};

// An object (type 0x74) that plays the animation its data names
class Struct_8022586C : public Struct_80027A14 {
public:
    Struct_8022586C(const Struct_80026CAC& h);
    virtual ~Struct_8022586C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // Plays its animation
    void fn_80225A34();
    // Its mode part
    Struct_8022A220* fn_80225A74();
    // 0x80225A7C
    // Its type
    virtual unsigned int fn_vt44() { return 0x74; }

    // The name of its animation
    /* 0x70 */ Struct_8009A2A8 unk70;
};

#endif
