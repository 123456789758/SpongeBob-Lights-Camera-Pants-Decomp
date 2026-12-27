#ifndef ENGINE_UNK_80031170_H
#define ENGINE_UNK_80031170_H

#include "engine/unk_types.h"

class gmMachine;
struct gmFunctionEntry;
class Struct_80009DAC;
struct Struct_8000A870;
class Struct_80030D80;
class Struct_80031DC8;

// The collision parts' scripts (unk_800304C4.cpp), and the movement parts' base and its jitter
// (unk_80031DC8.cpp).
// Placeholder names throughout.

// Whether a's collision object has touched b's this frame
bool fn_80031170(Struct_80030D80* a, Struct_80030D80* b);
// A collision object has touched (or been crushed by) another: tells the script of its part's
// object (OnReact, or OnSquash)
void fn_80031734(Struct_80009DAC* self, Struct_80009DAC* other, int touch, Struct_8000A870* hit);
// Registers the scripts' collision functions (ICollideType, ...) for objects of a_type
void fn_80031708(gmMachine* a_machine, int a_type);

// A movement part's jitter: it shakes the object's model by a random offset (picked again every
// unk14 seconds, eased between picks by unk18), fading in and out
struct Struct_80031F20 {
    Struct_80031F20() { unk0 = -1.0f; }

    // How long it's run (less than 0 when it's stopped), its fade in and out, and when it ends
    // (less than 0 for never)
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    // How long since the offset was picked, and how often it's picked
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    // How far it shakes on each axis, in steps of 2^unk1F / 25500
    /* 0x1C */ unsigned char unk1C;
    /* 0x1D */ unsigned char unk1D;
    /* 0x1E */ unsigned char unk1E;
    /* 0x1F */ unsigned char unk1F;
    // The offset picked, and the one before
    /* 0x20 */ RwV3d unk20;
    /* 0x2C */ RwV3d unk2C;
};

// Steps a jitter on by dt (false once it's stopped)
bool fn_80031F20(Struct_80031F20* j, float dt);
// Starts m's jitter: fading in and out over the given times, running for time (forever if less
// than 0), shaking up to amp
void fn_80032290(Struct_80031DC8* m, float fadeIn, float time, float fadeOut, float interval,
                 float smooth, const Struct_80007C74* amp);
// Steps m's jitter on, and moves its object's model by it
void fn_8003256C(Struct_80031DC8* m, float dt);

// The movement scripts' functions (IMoveType, IMoveJitter, IMoveSetJitter, IMoveStopJitter)
extern gmFunctionEntry lbl_80393800[];

#endif
