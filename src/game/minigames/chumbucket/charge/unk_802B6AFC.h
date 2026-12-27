#ifndef GAME_UNK_802B6AFC_H
#define GAME_UNK_802B6AFC_H

#include "engine/objects/unk_80021BB0.h"
#include "game/objects/unk_80126BF0.h"
#include "gmThread.h"
#include "gmMachine.h"

// Charge!: The flattening charge object's part (unk_802B6AFC.cpp), with what other units do to it
// and the scripts' functions. The names are made up.

// The data the flattening object is made from
struct Struct_802B6B64_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x1C];
    /* 0x7C */ float unk7C;  // how fast its flatness wears off
    /* 0x80 */ float unk80;  // its turning speed (degrees a second)
};

// Makes slot i of the handles h a handle to o
inline void fn_setSlot(Struct_80026CAC* h, int i, Struct_80021F3C* o)
{
    h[i] = o;
}

// The flattening part: its object is stood flat (a weight that wears off) while turning
class Struct_802B6B64 : public Struct_80126BF0 {
public:
    Struct_802B6B64();
    virtual ~Struct_802B6B64();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    /* 0x1A0 */ float unk1A0;  // how fast the flatness wears off
    /* 0x1A4 */ float unk1A4;  // how flat (0 to 1)
    /* 0x1A8 */ float unk1A8;  // its turning speed (radians a second)
    /* 0x1AC */ float unk1AC;  // its angle
    /* 0x1B0 */ char unk1B0[0x10];  // the checkpoint's name
    /* 0x1C0 */ Struct_80026CAC unk1C0[6];  // the objects of its grid
};

// A new flattening part on o, with the values in data
Struct_802B6B64* fn_802B6B64(Struct_80021F3C* o, Struct_80022270* data);
// Flattens the part, at the checkpoint of object o
void fn_802B70D8(Struct_8002CE84* part, Struct_80021F3C* o);
// Adds o to the part's grid
void fn_802B7108(Struct_8002CE84* part, Struct_80021F3C* o);
// The part's checkpoint's name
const char* fn_802B7220(Struct_8002CE84* part);
// Register the scripts' functions of the object types
void fn_802B74BC(gmMachine* a_machine);

int fn_802B7228(gmThread* a_thread);
int fn_802B7398(gmThread* a_thread);

extern gmFunctionEntry lbl_803A21A0[];

#endif
