#ifndef GAME_UNK_802B603C_H
#define GAME_UNK_802B603C_H

#include "engine/objects/unk_80021BB0.h"
#include "gmThread.h"
#include "gmMachine.h"

// Charge!: The turntable part (unk_802B603C.cpp and the start of unk_802B6858.cpp). The names are
// made up.

// The data the turntable's object is made from
struct Struct_802B60A4_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x18];
    /* 0x78 */ float unk78;  // how near the carried must be
    /* 0x7C */ float unk7C;  // its speed (degrees a second)
};

// Turns its object's model about its own upright axis at a speed the scripts set, carrying whoever
// stands near it
class Struct_802B60A4 : public Struct_8002CE84 {
public:
    Struct_802B60A4()
        : Struct_8002CE84(0, 4, 0), unk28(1.0f), unk2C(0.0f), unk30(0.0f), unk34(0.0f)
    {
    }
    virtual ~Struct_802B60A4();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    /* 0x28 */ float unk28;  // how near the carried must be
    /* 0x2C */ float unk2C;  // its speed (radians a second)
    /* 0x30 */ float unk30;  // the speed it's working towards
    /* 0x34 */ float unk34;  // its angle
};

// A new one on o, with the values in data
Struct_802B60A4* fn_802B60A4(Struct_80021F3C* o, Struct_80022270* data);
// Registers the scripts' function for the object type 0x8F
void fn_802B6814(gmMachine* a_machine);

int fn_802B66FC(gmThread* a_thread);

extern gmFunctionEntry lbl_804E6318[1];

#endif
