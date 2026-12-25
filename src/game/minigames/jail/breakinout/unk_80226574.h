#ifndef GAME_UNK_80226574_H
#define GAME_UNK_80226574_H

#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8009A140.h"

// Breakin' Out: The springpads (unk_80226574.cpp): the object, which keeps a mode part made from
// its data and plays the animation its data names. The names are made up.

class Struct_8024256C;

// What a springpad is made from: the name of its animation
struct Struct_80226574_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
};

// A springpad (type 0x73)
class Struct_80226574 : public Struct_80027A14 {
public:
    // Declared first, so the vtable goes with them
    virtual void fn_vt0C();
    virtual void fn_vt10();
    virtual unsigned int fn_vt44();

    Struct_80226574(const Struct_80026CAC& h);
    virtual ~Struct_80226574();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    // Its mode part
    void fn_80226774();
    Struct_8024256C* fn_802267B4();

    // The name of its animation
    /* 0x70 */ Struct_8009A2A8 unk70;
};

#endif
