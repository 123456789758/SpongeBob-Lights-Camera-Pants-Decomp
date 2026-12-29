// The file name is made up (the original's isn't known).
// The skeletal animations' plain key frames (a quaternion, a position and a scale), registered with
// RenderWare as scheme 0x101. Also setting the trail of a model's particles. The names are made up;
// unknown ones keep their addresses.
#include "game/animation/ScaleKeyFrames.h"
#include "game/animation/KeyFrameMath.h"
#include "engine/animation/AnimClip.h"
#include "engine/animation/RtAnimTypes.h"
#include "game/effects/SetParticleTrail.h"
#include <math.h>
#include "game/rendering/LightManager.h"

// RenderWare (only the parts used)
extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* a_clump, RpAtomic* (*a_callback)(RpAtomic* a_atomic, void* a_data),
                              void* a_data);
RwStream* RwStreamReadInt32(RwStream* a_stream, int* a_ints, unsigned int a_size);
RwStream* RwStreamReadReal(RwStream* a_stream, float* a_reals, unsigned int a_size);
RwStream* RwStreamWriteInt32(RwStream* a_stream, const int* a_ints, unsigned int a_size);
RwStream* RwStreamWriteReal(RwStream* a_stream, const float* a_reals, unsigned int a_size);
}

// 0x800AA144
void SetClumpTrailLength(RpClump* a_clump, int a_length) {
    RpClumpForAllAtomics(a_clump, SetAtomicTrailLength, &a_length);
}

// 0x800AA174
void ApplyScaleKey(RwMatrixTag* a_matrix, ScaleKeyFrame* a_key) {
    QuatToMatrix(a_matrix, &a_key->m_rotation);
    a_matrix->pos = a_key->m_position;
    a_matrix->right.x *= a_key->m_scale.x;
    a_matrix->right.y *= a_key->m_scale.x;
    a_matrix->right.z *= a_key->m_scale.x;
    a_matrix->up.x *= a_key->m_scale.y;
    a_matrix->up.y *= a_key->m_scale.y;
    a_matrix->up.z *= a_key->m_scale.y;
    a_matrix->at.x *= a_key->m_scale.z;
    a_matrix->at.y *= a_key->m_scale.z;
    a_matrix->at.z *= a_key->m_scale.z;
    a_matrix->flags &= ~(MATRIX_IDENTITY | MATRIX_UNIT_AXES);
}

static inline void LerpVector(RwV3d& a_out, RwV3d& a_from, RwV3d& a_to, float a_fraction) {
    a_out.x = a_fraction * (a_to.x - a_from.x) + a_from.x;
    a_out.y = a_fraction * (a_to.y - a_from.y) + a_from.y;
    a_out.z = a_fraction * (a_to.z - a_from.z) + a_from.z;
}

// 0x800AA32C
void InterpolateScaleKeys(ScaleKeyFrame* a_out, ScaleKeyFrame* a_from, ScaleKeyFrame* a_to,
                          float a_time) {
    float fraction = (a_time - a_from->m_time) / (a_to->m_time - a_from->m_time);
    RtQuat& from = a_from->m_rotation;
    RtQuat& to = a_to->m_rotation;
    float dot = from.imag.x * to.imag.x + from.imag.y * to.imag.y + from.imag.z * to.imag.z
                + from.real * to.real;
    LerpVector(a_out->m_position, a_from->m_position, a_to->m_position, fraction);
    LerpVector(a_out->m_scale, a_from->m_scale, a_to->m_scale, fraction);
    if (dot < 0.0f) {
        dot = -dot;
        NegateQuat(&to);
    }
    float fromWeight;
    KeySlerpWeights(dot, fromWeight, fraction);
    WeighQuats(&a_out->m_rotation, &from, &to, fromWeight, fraction);
}

// 0x800AA588
void BlendScaleKeys(ScaleKeyFrame* a_out, ScaleKeyFrame* a_from, ScaleKeyFrame* a_to, float a_amount) {
    RtQuat& from = a_from->m_rotation;
    RtQuat& to = a_to->m_rotation;
    float dot = from.imag.x * to.imag.x + from.imag.y * to.imag.y + from.imag.z * to.imag.z
                + from.real * to.real;
    LerpVector(a_out->m_position, a_from->m_position, a_to->m_position, a_amount);
    LerpVector(a_out->m_scale, a_from->m_scale, a_to->m_scale, a_amount);
    if (dot < 0.0f) {
        dot = -dot;
        NegateQuat(&to);
    }
    float fromWeight;
    KeySlerpWeights(dot, fromWeight, a_amount);
    WeighQuats(&a_out->m_rotation, &from, &to, fromWeight, a_amount);
}

// 0x800AA7D4
RtAnimAnimation* ReadScaleKeys(RwStream* a_stream, RtAnimAnimation* a_anim) {
    ScaleKeyFrame* keys = (ScaleKeyFrame*)a_anim->pFrames;
    int i;
    for (i = 0; i < a_anim->numFrames; i++) {
        if (RwStreamReadReal(a_stream, &keys[i].m_time, sizeof(ScaleKeyFrame) - sizeof(void*)) == 0) {
            return 0;
        }
        int offset;
        if (RwStreamReadInt32(a_stream, &offset, sizeof(int)) == 0) {
            return 0;
        }
        if (offset < 0) {
            keys[i].m_prevFrame = 0;
        } else {
            keys[i].m_prevFrame = &keys[offset / sizeof(ScaleKeyFrame)];
        }
    }
    if (a_anim->numFrames > 0 && keys[0].m_prevFrame != 0) {
        for (i = 0; i < a_anim->numFrames; i++) {
            if (keys[i].m_prevFrame == keys) {
                break;
            }
            keys[i].m_prevFrame = 0;
        }
    }
    return a_anim;
}

// 0x800AA8E4
int WriteScaleKeys(const RtAnimAnimation* a_anim, RwStream* a_stream) {
    int count = a_anim->numFrames;
    ScaleKeyFrame* key;
    int i;
    ScaleKeyFrame* keys = (ScaleKeyFrame*)a_anim->pFrames;
    for (key = keys, i = 0; i < count; key++, i++) {
        if (RwStreamWriteReal(a_stream, &key->m_time, sizeof(ScaleKeyFrame) - sizeof(void*)) == 0) {
            return 0;
        }
        int offset;
        if (key->m_prevFrame == 0) {
            offset = -1;
        } else {
            offset = (char*)key->m_prevFrame - (char*)keys;
        }
        if (RwStreamWriteInt32(a_stream, &offset, sizeof(int)) == 0) {
            return 0;
        }
    }
    return 1;
}

// 0x800AA990
int GetScaleKeysSize(const RtAnimAnimation* a_anim) {
    int size = sizeof(ScaleKeyFrame);
    size *= a_anim->numFrames;
    return size;
}

static inline void MultiplyQuats(RtQuat& a_out, RtQuat& a_left, RtQuat& a_right) {
    a_out.real = a_left.real * a_right.real
                 - (a_left.imag.x * a_right.imag.x + a_left.imag.y * a_right.imag.y
                    + a_left.imag.z * a_right.imag.z);
    a_out.imag.x = a_left.imag.y * a_right.imag.z - a_left.imag.z * a_right.imag.y;
    a_out.imag.y = a_left.imag.z * a_right.imag.x - a_left.imag.x * a_right.imag.z;
    a_out.imag.z = a_left.imag.x * a_right.imag.y - a_left.imag.y * a_right.imag.x;
    a_out.imag.x += a_right.imag.x * a_left.real;
    a_out.imag.y += a_right.imag.y * a_left.real;
    a_out.imag.z += a_right.imag.z * a_left.real;
    a_out.imag.x += a_left.imag.x * a_right.real;
    a_out.imag.y += a_left.imag.y * a_right.real;
    a_out.imag.z += a_left.imag.z * a_right.real;
}

static inline void InvertQuat(RtQuat& a_out, RtQuat& a_quat) {
    float xSquared = a_quat.imag.x * a_quat.imag.x;
    float ySquared = a_quat.imag.y * a_quat.imag.y;
    float zSquared = a_quat.imag.z * a_quat.imag.z;
    float realSquared = a_quat.real * a_quat.real;
    float lengthSquared = realSquared + (zSquared + (xSquared + ySquared));
#if AVOID_UB
    // a zero quaternion would leave a_out unset: no rotation
    if (!(lengthSquared > 0.0f)) {
        a_out.real = 1.0f;
        a_out.imag.x = 0.0f;
        a_out.imag.y = 0.0f;
        a_out.imag.z = 0.0f;
    }
#endif
    if (lengthSquared > 0.0f) {
        lengthSquared = 1.0f / lengthSquared;
        a_out.real = a_quat.real * lengthSquared;
        lengthSquared = -lengthSquared;
        a_out.imag.x = a_quat.imag.x * lengthSquared;
        a_out.imag.y = a_quat.imag.y * lengthSquared;
        a_out.imag.z = a_quat.imag.z * lengthSquared;
    }
}

// 0x800AA9A0
// Turns a_key into its difference from a_start (the scale as a ratio)
void SubtractScaleKey(ScaleKeyFrame* a_key, ScaleKeyFrame* a_start) {
    RtQuat inverse;
    InvertQuat(inverse, a_start->m_rotation);
    RtQuat rotation = a_key->m_rotation;
    MultiplyQuats(a_key->m_rotation, inverse, rotation);
    a_key->m_position.x -= a_start->m_position.x;
    a_key->m_position.y -= a_start->m_position.y;
    a_key->m_position.z -= a_start->m_position.z;
    a_key->m_scale.x /= a_start->m_scale.x;
    a_key->m_scale.y /= a_start->m_scale.y;
    a_key->m_scale.z /= a_start->m_scale.z;
}

// 0x800AAB10
void AddScaleKeys(ScaleKeyFrame* a_out, ScaleKeyFrame* a_first, ScaleKeyFrame* a_second) {
    MultiplyQuats(a_out->m_rotation, a_first->m_rotation, a_second->m_rotation);
    a_out->m_position.x = a_first->m_position.x + a_second->m_position.x;
    a_out->m_position.y = a_first->m_position.y + a_second->m_position.y;
    a_out->m_position.z = a_first->m_position.z + a_second->m_position.z;
    //! @bug: the scales are added, but SubtractScaleKey gives ratios, so adding a difference that
    //! doesn't scale (1) to a scale of 1 gives 2. Nothing in the game adds key frames.
#if FIX_BUGS
    a_out->m_scale.x = a_first->m_scale.x * a_second->m_scale.x;
    a_out->m_scale.y = a_first->m_scale.y * a_second->m_scale.y;
    a_out->m_scale.z = a_first->m_scale.z * a_second->m_scale.z;
#else
    a_out->m_scale.x = a_first->m_scale.x + a_second->m_scale.x;
    a_out->m_scale.y = a_first->m_scale.y + a_second->m_scale.y;
    a_out->m_scale.z = a_first->m_scale.z + a_second->m_scale.z;
#endif
}

// 0x800AAC74
bool RegisterScaleKeyScheme() {
    RtAnimInterpolatorInfo info;
    info.typeID = 0x101;
    info.animKeyFrameSize = sizeof(ScaleKeyFrame);
    info.interpKeyFrameSize = sizeof(ScaleKeyFrame);
    info.keyFrameApplyCB = (void (*)(void*, void*))ApplyScaleKey;
    info.keyFrameBlendCB = (void (*)(void*, void*, void*, float))BlendScaleKeys;
    info.keyFrameInterpolateCB = (void (*)(void*, void*, void*, float, void*))InterpolateScaleKeys;
    info.keyFrameAddCB = (void (*)(void*, void*, void*))AddScaleKeys;
    info.keyFrameMulRecipCB = (void (*)(void*, void*))SubtractScaleKey;
    info.keyFrameStreamReadCB = ReadScaleKeys;
    info.keyFrameStreamWriteCB = (int (*)(RtAnimAnimation*, RwStream*))WriteScaleKeys;
    info.keyFrameStreamGetSizeCB = (int (*)(RtAnimAnimation*))GetScaleKeysSize;
    info.customDataSize = 0;
    return RtAnimRegisterInterpolationScheme(&info) != 0;
}
