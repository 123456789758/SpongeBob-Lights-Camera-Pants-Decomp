#ifndef GAME_HALFKEYFRAMES_H
#define GAME_HALFKEYFRAMES_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimClip.h"
#include "engine/math/Quaternion.h"
#include <math.h>

// The file name is made up (the original's isn't known).
// The game's second compressed animation key frame scheme (HalfKeyFrames.cpp; type 0x103). The
// names are made up; unknown ones keep their addresses.

struct RwStream;

// A key frame as the animation keeps it
struct HalfKeyFrame {
    /* 0x00 */ HalfKeyFrame* m_prevFrame;
    /* 0x04 */ float m_time;
    /* 0x08 */ unsigned short m_rotation[4];  // 16 bit floats: x, y, z, real
    /* 0x10 */ RwV3d m_position;
};

// A key frame between two
struct HalfInterpFrame {
    /* 0x00 */ void* m_keyFrames[2];  // RenderWare's: the two it's between
    /* 0x08 */ RtQuat m_rotation;
    /* 0x18 */ RwV3d m_position;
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

// The scheme's callbacks
void ApplyHalfKey(RwMatrixTag* a_matrix, HalfInterpFrame* a_frame);
void InterpolateHalfKeys(HalfInterpFrame* a_out, HalfKeyFrame* a_from, HalfKeyFrame* a_to,
                         float a_time);
void BlendHalfKeys(HalfInterpFrame* a_out, HalfInterpFrame* a_from, HalfInterpFrame* a_to,
                   float a_amount);
RtAnimAnimation* ReadHalfKeys(RwStream* a_stream, RtAnimAnimation* a_anim);
int WriteHalfKeys(const RtAnimAnimation* a_anim, RwStream* a_stream);
int GetHalfKeysSize(const RtAnimAnimation* a_anim);
void SubtractHalfKey(HalfKeyFrame* a_frame, HalfKeyFrame* a_start);
void AddHalfKeys(HalfInterpFrame* a_out, HalfInterpFrame* a_first, HalfInterpFrame* a_second);

// Registers the scheme (false if it can't)
bool RegisterHalfKeyScheme();

#endif
