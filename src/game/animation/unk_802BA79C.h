#ifndef GAME_UNK_802BA79C_H
#define GAME_UNK_802BA79C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/math/unk_80096AA4.h"
#include <math.h>

// The first compressed animation key frame scheme of the game's own (unk_802BA79C.cpp; type
// 0x102): quaternions kept as their three smallest parts, and a scale per axis. The names are made
// up.

struct RwStream;

// A key frame as the animation keeps it
struct Struct_802BA79C_Key {
    /* 0x00 */ Struct_802BA79C_Key* unk0;  // the one before it
    /* 0x04 */ float unk4;                 // its time
    /* 0x08 */ RwV3d unk8;                 // its position
    /* 0x14 */ unsigned short unk14[3];    // the rotation
    /* 0x1A */ unsigned short unk1A[3];    // the scale
};

// A key frame between two
struct Struct_802BA79C_Interp {
    /* 0x00 */ int unk0[2];
    /* 0x08 */ RtQuat unk8;    // the rotation
    /* 0x18 */ RwV3d unk18;    // the position
    /* 0x24 */ RwV3d unk24;    // the scale
};

extern "C" {
RwStream* RwStreamReadInt32(RwStream* stream, int* p, unsigned int n);
RwStream* RwStreamReadReal(RwStream* stream, float* p, unsigned int n);
RwStream* RwStreamReadInt16(RwStream* stream, short* p, unsigned int n);
RwStream* RwStreamWriteInt32(RwStream* stream, const int* p, unsigned int n);
RwStream* RwStreamWriteReal(RwStream* stream, const float* p, unsigned int n);
RwStream* RwStreamWriteInt16(RwStream* stream, const short* p, unsigned int n);
double acos(double x);
}

void fn_802BA89C(RtQuat* q, unsigned short* packed);
void fn_802BAB70(RwMatrixTag* m, Struct_802BA79C_Interp* f);
void fn_802BAD28(Struct_802BA79C_Interp* out, Struct_802BA79C_Key* a,
                 Struct_802BA79C_Key* b, float time);
void fn_802BB40C(Struct_802BA79C_Interp* out, Struct_802BA79C_Interp* a,
                 Struct_802BA79C_Interp* b, float alpha);
RtAnimAnimation* fn_802BB658(RwStream* stream, RtAnimAnimation* anim);
int fn_802BB7B8(const RtAnimAnimation* anim, RwStream* stream);
int fn_802BB8C4(const RtAnimAnimation* anim);
void fn_802BB8D4(Struct_802BA79C_Key* f, Struct_802BA79C_Key* start);
// Adds two frames, and registers the scheme (false if it can't)
void fn_802BBF8C(Struct_802BA79C_Interp* out, Struct_802BA79C_Interp* a,
                 Struct_802BA79C_Interp* b);
bool fn_802BC0F0();

#endif
