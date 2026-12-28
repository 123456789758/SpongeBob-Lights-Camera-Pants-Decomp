// The file name is made up (the original's isn't known).
// The game's second compressed key frame scheme (0x103): quaternions as four 16 bit floats, and no
// scale. The names are made up; unknown ones keep their addresses.
#include "game/animation/HalfKeyFrames.h"
#include "game/animation/KeyFrameMath.h"

// A float's bits
union FloatBits {
    /* 0x00 */ float m_float;
    /* 0x00 */ int m_bits;
};

// A 16 bit float (a sign, 4 bits of exponent and 11 of mantissa) as a float
static inline float HalfToFloat(unsigned short a_half)
{
    FloatBits result;
    result.m_bits = (a_half & 0x8000) << 16;
    if (a_half & 0x7FFF) {
        result.m_bits |= ((a_half & 0x7800) << 12) + 0x38000000;
        result.m_bits |= (a_half & 0x7FF) << 12;
    }
    return result.m_float;
}

// Rounds to the 16 bit float; too large becomes the largest, too small becomes zero
static inline unsigned short FloatToHalf(float a_value)
{
    // volatile: the value is stored and immediately read back
    volatile FloatBits bits;
    bits.m_float = a_value;
    if ((bits.m_bits & 0xFFF) >= 0x800) {
        int exponent = (bits.m_bits >> 23) & 0xFF;
        if (exponent > 12 && (exponent < 254 || (bits.m_bits & 0x7FF000) != 0x7FF000)) {
            FloatBits rounding;
            rounding.m_bits = bits.m_bits & 0x80000000;
            rounding.m_bits |= (exponent - 12) << 23;
            bits.m_float += rounding.m_float;
        }
    }
    bits.m_bits &= 0xFFFFF000;
    if ((bits.m_bits & 0x7F800000) > 0x3F800000) {
        bits.m_bits = (bits.m_bits & 0x80000000) | 0x7FFFF000;
    }
    if ((bits.m_bits & 0x7F800000) < 0x38000000) {
        bits.m_bits &= 0x80000000;
    }
    unsigned short half = (bits.m_bits >> 16) & 0x8000;
    if (bits.m_bits & 0x7FFFFFFF) {
        half |= (((bits.m_bits >> 23) & 0xFF) - 112) << 11;
        half |= (bits.m_bits >> 12) & 0x7FF;
    }
    return half;
}

static inline void UnpackQuat(RtQuat* a_quat, const unsigned short* a_packed)
{
    a_quat->imag.x = HalfToFloat(a_packed[0]);
    a_quat->imag.y = HalfToFloat(a_packed[1]);
    a_quat->imag.z = HalfToFloat(a_packed[2]);
    a_quat->real = HalfToFloat(a_packed[3]);
}

// 0x802BC1DC
void ApplyHalfKey(RwMatrixTag* a_matrix, HalfInterpFrame* a_frame)
{
    QuatToMatrix(a_matrix, &a_frame->m_rotation);
    a_matrix->pos = a_frame->m_position;
}

// 0x802BC2F0
void InterpolateHalfKeys(HalfInterpFrame* a_out, HalfKeyFrame* a_from, HalfKeyFrame* a_to,
                         float a_time)
{
    float fraction = (a_time - a_from->m_time) / (a_to->m_time - a_from->m_time);
    RtQuat from;
    UnpackQuat(&from, a_from->m_rotation);
    RtQuat to;
    UnpackQuat(&to, a_to->m_rotation);
    float dot = from.imag.x * to.imag.x + from.imag.y * to.imag.y + from.imag.z * to.imag.z
                + from.real * to.real;
    LerpVector(&a_out->m_position, &a_from->m_position, &a_to->m_position, fraction);
    if (dot < 0.0f) {
        dot = -dot;
        NegateQuat(&to);
    }
    float fromWeight;
    KeySlerpWeights(dot, fromWeight, fraction);
    WeighQuats(&a_out->m_rotation, &from, &to, fromWeight, fraction);
}

// 0x802BC694
void BlendHalfKeys(HalfInterpFrame* a_out, HalfInterpFrame* a_from, HalfInterpFrame* a_to,
                   float a_amount)
{
    RtQuat& from = a_from->m_rotation;
    RtQuat& to = a_to->m_rotation;
    float dot = from.imag.x * to.imag.x + from.imag.y * to.imag.y + from.imag.z * to.imag.z
                + from.real * to.real;
    LerpVector(&a_out->m_position, &a_from->m_position, &a_to->m_position, a_amount);
    if (dot < 0.0f) {
        dot = -dot;
        NegateQuat(&to);
    }
    float fromWeight;
    KeySlerpWeights(dot, fromWeight, a_amount);
    WeighQuats(&a_out->m_rotation, &from, &to, fromWeight, a_amount);
}

// 0x802BC8A4
RtAnimAnimation* ReadHalfKeys(RwStream* a_stream, RtAnimAnimation* a_anim)
{
    HalfKeyFrame* frames = (HalfKeyFrame*)a_anim->pFrames;
    HalfKeyFrame* frame = frames;
    int i;
    for (i = 0; i < a_anim->numFrames; frame++, i++) {
        int offset;
        if (!RwStreamReadInt32(a_stream, &offset, sizeof(offset))) {
            return 0;
        }
        if (!RwStreamReadReal(a_stream, &frame->m_time, sizeof(frame->m_time))) {
            return 0;
        }
        if (!RwStreamReadInt16(a_stream, (short*)frame->m_rotation, sizeof(frame->m_rotation))) {
            return 0;
        }
        if (!RwStreamReadReal(a_stream, &frame->m_position.x, sizeof(frame->m_position))) {
            return 0;
        }
        if (offset < 0) {
            frame->m_prevFrame = 0;
        } else {
            frame->m_prevFrame = &frames[offset / sizeof(HalfKeyFrame)];
        }
    }
    // The leading frames have none before them
    if (a_anim->numFrames > 0 && frames->m_prevFrame != 0) {
        frame = frames;
        for (i = 0; i < a_anim->numFrames; frame++, i++) {
            if (frame->m_prevFrame == frames) {
                break;
            }
            frame->m_prevFrame = 0;
        }
    }
    return a_anim;
}

// 0x802BCA00
int WriteHalfKeys(const RtAnimAnimation* a_anim, RwStream* a_stream)
{
    int count = a_anim->numFrames;
    HalfKeyFrame* frame;
    int i;
    HalfKeyFrame* frames = (HalfKeyFrame*)a_anim->pFrames;
    for (frame = frames, i = 0; i < count; frame++, i++) {
        int offset;
        if (frame->m_prevFrame == 0) {
            offset = -1;
        } else {
            offset = (const char*)frame->m_prevFrame - (const char*)frames;
        }
        if (!RwStreamWriteInt32(a_stream, &offset, sizeof(offset))) {
            return 0;
        }
        if (!RwStreamWriteReal(a_stream, &frame->m_time, sizeof(frame->m_time))) {
            return 0;
        }
        if (!RwStreamWriteInt16(a_stream, (const short*)frame->m_rotation, sizeof(frame->m_rotation))) {
            return 0;
        }
        if (!RwStreamWriteReal(a_stream, &frame->m_position.x, sizeof(frame->m_position))) {
            return 0;
        }
    }
    return 1;
}

// 0x802BCAEC
int GetHalfKeysSize(const RtAnimAnimation* a_anim)
{
    int size = sizeof(HalfKeyFrame);
    size *= a_anim->numFrames;
    return size;
}

// 0x802BCAFC
// Turns a_frame into its difference from a_start
void SubtractHalfKey(HalfKeyFrame* a_frame, HalfKeyFrame* a_start)
{
    RtQuat startRotation;
    startRotation.imag.x = HalfToFloat(a_start->m_rotation[0]);
    startRotation.imag.y = HalfToFloat(a_start->m_rotation[1]);
    startRotation.imag.z = HalfToFloat(a_start->m_rotation[2]);
    startRotation.real = HalfToFloat(a_start->m_rotation[3]);
    RtQuat inverse;
    InvertQuat(&inverse, &startRotation);
    RtQuat rotation;
    rotation.imag.x = HalfToFloat(a_frame->m_rotation[0]);
    rotation.imag.y = HalfToFloat(a_frame->m_rotation[1]);
    rotation.imag.z = HalfToFloat(a_frame->m_rotation[2]);
    rotation.real = HalfToFloat(a_frame->m_rotation[3]);
    RtQuat turn;
    MultiplyQuats(&turn, &inverse, &rotation);
    a_frame->m_rotation[0] = FloatToHalf(turn.imag.x);
    a_frame->m_rotation[1] = FloatToHalf(turn.imag.y);
    a_frame->m_rotation[2] = FloatToHalf(turn.imag.z);
    a_frame->m_rotation[3] = FloatToHalf(turn.real);
    a_frame->m_position.x -= a_start->m_position.x;
    a_frame->m_position.y -= a_start->m_position.y;
    a_frame->m_position.z -= a_start->m_position.z;
}

// 0x802BD150
void AddHalfKeys(HalfInterpFrame* a_out, HalfInterpFrame* a_first, HalfInterpFrame* a_second)
{
    MultiplyQuats(&a_out->m_rotation, &a_first->m_rotation, &a_second->m_rotation);
    a_out->m_position.x = a_first->m_position.x + a_second->m_position.x;
    a_out->m_position.y = a_first->m_position.y + a_second->m_position.y;
    a_out->m_position.z = a_first->m_position.z + a_second->m_position.z;
}

// 0x802BD284
bool RegisterHalfKeyScheme()
{
    RtAnimInterpolatorInfo info;
    info.typeID = 0x103;
    info.animKeyFrameSize = sizeof(HalfKeyFrame);
    info.interpKeyFrameSize = sizeof(HalfInterpFrame);
    info.keyFrameApplyCB = (void (*)(void*, void*))ApplyHalfKey;
    info.keyFrameBlendCB = (void (*)(void*, void*, void*, float))BlendHalfKeys;
    info.keyFrameInterpolateCB = (void (*)(void*, void*, void*, float, void*))InterpolateHalfKeys;
    info.keyFrameAddCB = (void (*)(void*, void*, void*))AddHalfKeys;
    info.keyFrameMulRecipCB = (void (*)(void*, void*))SubtractHalfKey;
    info.keyFrameStreamReadCB = ReadHalfKeys;
    info.keyFrameStreamWriteCB = (int (*)(RtAnimAnimation*, RwStream*))WriteHalfKeys;
    info.keyFrameStreamGetSizeCB = (int (*)(RtAnimAnimation*))GetHalfKeysSize;
    info.customDataSize = 0;
    if (!RtAnimRegisterInterpolationScheme(&info)) {
        return false;
    }
    return true;
}
