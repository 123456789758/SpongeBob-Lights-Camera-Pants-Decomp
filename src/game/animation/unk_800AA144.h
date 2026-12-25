#ifndef GAME_UNK_800AA144_H
#define GAME_UNK_800AA144_H

#include "engine/objects/unk_80021BB0.h"

// The key frames of the skeletal animations (unk_800AA144.cpp), and setting the trail of a model's
// particles. Placeholder names throughout.

struct RwStream;
struct RtAnimAnimation;
struct RpClump;

// RenderWare's quaternion
struct RtQuat {
    /* 0x00 */ RwV3d imag;
    /* 0x0C */ float real;
};

// A key frame: the one before it, when it's at, a rotation, where it moves to and how it's scaled
struct Struct_800AA174_Key {
    /* 0x00 */ Struct_800AA174_Key* unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ RtQuat unk8;
    /* 0x18 */ RwV3d unk18;
    /* 0x24 */ RwV3d unk24;
};

// Sets the trail on the clump's particle emitters (none for 0)
extern "C" void fn_800AA144(RpClump* clump, int length);

// The functions of the key frames (the animation info calls them): the matrix of a key frame,
// between two of them at a time and by an amount, taking one off another, and reading, writing and
// the size of an animation's key frames
void fn_800AA174(RwMatrix* m, Struct_800AA174_Key* key);
void fn_800AA32C(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b,
                 float time);
void fn_800AA588(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b,
                 float t);
RtAnimAnimation* fn_800AA7D4(RwStream* stream, RtAnimAnimation* anim);
int fn_800AA8E4(RtAnimAnimation* anim, RwStream* stream);
int fn_800AA990(RtAnimAnimation* anim);
void fn_800AA9A0(Struct_800AA174_Key* a, Struct_800AA174_Key* b);
void fn_800AAB10(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b);

#endif
