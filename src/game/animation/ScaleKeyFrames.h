#ifndef GAME_SCALEKEYFRAMES_H
#define GAME_SCALEKEYFRAMES_H

#include "engine/objects/GameObject.h"
#include "engine/math/Quaternion.h"

// The file name is made up (the original's isn't known).
// The skeletal animations' plain key frames (ScaleKeyFrames.cpp), and setting the trail of a model's
// particles. The names are made up; unknown ones keep their addresses.

struct RwStream;
struct RtAnimAnimation;
struct RpClump;

struct ScaleKeyFrame {
    /* 0x00 */ ScaleKeyFrame* m_prevFrame;
    /* 0x04 */ float m_time;
    /* 0x08 */ RtQuat m_rotation;
    /* 0x18 */ RwV3d m_position;
    /* 0x24 */ RwV3d m_scale;
};

// Sets the trail length of the clump's particles (0 for none)
extern "C" void SetClumpTrailLength(RpClump* a_clump, int a_length);

// The scheme's callbacks
void ApplyScaleKey(RwMatrixTag* a_matrix, ScaleKeyFrame* a_key);
void InterpolateScaleKeys(ScaleKeyFrame* a_out, ScaleKeyFrame* a_from, ScaleKeyFrame* a_to,
                          float a_time);
void BlendScaleKeys(ScaleKeyFrame* a_out, ScaleKeyFrame* a_from, ScaleKeyFrame* a_to, float a_amount);
RtAnimAnimation* ReadScaleKeys(RwStream* a_stream, RtAnimAnimation* a_anim);
int WriteScaleKeys(const RtAnimAnimation* a_anim, RwStream* a_stream);
int GetScaleKeysSize(const RtAnimAnimation* a_anim);
void SubtractScaleKey(ScaleKeyFrame* a_key, ScaleKeyFrame* a_start);
void AddScaleKeys(ScaleKeyFrame* a_out, ScaleKeyFrame* a_first, ScaleKeyFrame* a_second);

#endif
