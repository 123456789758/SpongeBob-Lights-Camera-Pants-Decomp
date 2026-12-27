#ifndef GAME_UNK_802BC1DC_H
#define GAME_UNK_802BC1DC_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/math/unk_80096AA4.h"
#include <math.h>

// The second compressed animation key frame scheme of the game's own (type 0x103): quaternions
// kept as four 16 bit floats, and no scale. The names are made up.

struct RwStream;

// A key frame as the animation keeps it
struct Struct_802BC1DC_Key {
    /* 0x00 */ Struct_802BC1DC_Key* unk0;  // the one before it
    /* 0x04 */ float unk4;                 // its time
    /* 0x08 */ unsigned short unk8[4];     // the rotation (x, y, z, w)
    /* 0x10 */ RwV3d unk10;                // its position
};

// A key frame between two
struct Struct_802BC1DC_Interp {
    /* 0x00 */ int unk0[2];
    /* 0x08 */ RtQuat unk8;    // the rotation
    /* 0x18 */ RwV3d unk18;    // the position
};

extern "C" {
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamReadInt16(RwStream* stream, short* ints, unsigned int size);
RwStream* RwStreamWriteInt32(RwStream* stream, const int* ints, unsigned int size);
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals, unsigned int size);
RwStream* RwStreamWriteInt16(RwStream* stream, const short* ints, unsigned int size);
double acos(double x);
}

void fn_802BC1DC(RwMatrixTag* m, Struct_802BC1DC_Interp* f);
void fn_802BC2F0(Struct_802BC1DC_Interp* out, Struct_802BC1DC_Key* a,
                 Struct_802BC1DC_Key* b, float time);
void fn_802BC694(Struct_802BC1DC_Interp* out, Struct_802BC1DC_Interp* a,
                 Struct_802BC1DC_Interp* b, float alpha);
RtAnimAnimation* fn_802BC8A4(RwStream* stream, RtAnimAnimation* anim);
int fn_802BCA00(const RtAnimAnimation* anim, RwStream* stream);
int fn_802BCAEC(const RtAnimAnimation* anim);
void fn_802BCAFC(Struct_802BC1DC_Key* f, Struct_802BC1DC_Key* start);
void fn_802BD150(Struct_802BC1DC_Interp* out, Struct_802BC1DC_Interp* a,
                 Struct_802BC1DC_Interp* b);
bool fn_802BD284();

#endif
