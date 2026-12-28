#ifndef GAME_PACKEDKEYFRAMES_H
#define GAME_PACKEDKEYFRAMES_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimClip.h"
#include "engine/math/Quaternion.h"
#include <math.h>

// The file name is made up (the original's isn't known).
// The game's first compressed animation key frame scheme (PackedKeyFrames.cpp; type 0x102). The
// names are made up; unknown ones keep their addresses.

struct RwStream;

// A key frame as the animation keeps it
struct PackedKeyFrame {
    /* 0x00 */ PackedKeyFrame* m_prevFrame;
    /* 0x04 */ float m_time;
    /* 0x08 */ RwV3d m_position;
    /* 0x14 */ unsigned short m_rotation[3];  // see PackQuat
    /* 0x1A */ unsigned short m_scale[3];     // in 8192ths
};

// A key frame between two
struct PackedInterpFrame {
    /* 0x00 */ void* m_keyFrames[2];  // RenderWare's: the two it's between
    /* 0x08 */ RtQuat m_rotation;
    /* 0x18 */ RwV3d m_position;
    /* 0x24 */ RwV3d m_scale;
};

extern "C" {
RwStream* RwStreamReadInt32(RwStream* a_stream, int* a_ints, unsigned int a_size);
RwStream* RwStreamReadReal(RwStream* a_stream, float* a_reals, unsigned int a_size);
RwStream* RwStreamReadInt16(RwStream* a_stream, short* a_ints, unsigned int a_size);
RwStream* RwStreamWriteInt32(RwStream* a_stream, const int* a_ints, unsigned int a_size);
RwStream* RwStreamWriteReal(RwStream* a_stream, const float* a_reals, unsigned int a_size);
RwStream* RwStreamWriteInt16(RwStream* a_stream, const short* a_ints, unsigned int a_size);
double acos(double a_value);
}

void PackQuat(RtQuat* a_quat, unsigned short* a_packed);

// The scheme's callbacks
void ApplyPackedKey(RwMatrixTag* a_matrix, PackedInterpFrame* a_frame);
void InterpolatePackedKeys(PackedInterpFrame* a_out, PackedKeyFrame* a_from, PackedKeyFrame* a_to,
                           float a_time);
void BlendPackedKeys(PackedInterpFrame* a_out, PackedInterpFrame* a_from, PackedInterpFrame* a_to,
                     float a_amount);
RtAnimAnimation* ReadPackedKeys(RwStream* a_stream, RtAnimAnimation* a_anim);
int WritePackedKeys(const RtAnimAnimation* a_anim, RwStream* a_stream);
int GetPackedKeysSize(const RtAnimAnimation* a_anim);
void SubtractPackedKey(PackedKeyFrame* a_frame, PackedKeyFrame* a_start);
void AddPackedKeys(PackedInterpFrame* a_out, PackedInterpFrame* a_first, PackedInterpFrame* a_second);

// Registers the scheme (false if it can't)
bool RegisterPackedKeyScheme();

#endif
