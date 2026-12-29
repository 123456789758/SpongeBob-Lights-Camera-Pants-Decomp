// The file name is made up (the original's isn't known).
// The title movie screen's state changes, and the game's first compressed key frame scheme (0x102):
// quaternions as their three smallest parts, and a scale per axis. The names are made up; unknown
// ones keep their addresses.
#include "game/animation/PackedKeyFrames.h"
#include "game/animation/KeyFrameMath.h"
#include "game/menus/FastTitleScreen.h"
#include "engine/macros.h"
#include "game/rendering/PrimitivePasses.h"

// The ranges of the packed values (each axis's scale, and the quaternions' parts)
#pragma push
#pragma explicit_zero_data on
int g_minPackedScaleX = 0;
int g_maxPackedScaleX = 0xFFFF;
int g_minPackedScaleY = 0;
int g_maxPackedScaleY = 0xFFFF;
int g_minPackedScaleZ = 0;
int g_maxPackedScaleZ = 0xFFFF;
int g_minPackedQuat = 0;
int g_maxPackedQuat = 0x7FFF;
#pragma pop

extern "C" double sqrt(double a_value);

// All but the largest part of a unit quaternion are within 1/sqrt(2) of 0
const float g_quatPartRange = 1.0 / sqrt(2.0);

static inline void LerpVector(RwV3d* a_out, const float* a_from, const float* a_to, float a_fraction)
{
    a_out->x = Lerp(a_from[0], a_to[0], a_fraction);
    a_out->y = Lerp(a_from[1], a_to[1], a_fraction);
    a_out->z = Lerp(a_from[2], a_to[2], a_fraction);
}

static inline void ScaleVector(RwV3d* a_vector, const float& a_scale)
{
    a_vector->x *= a_scale;
    a_vector->y *= a_scale;
    a_vector->z *= a_scale;
}

// A quaternion as four numbers in a row, 16 byte aligned
struct AlignedQuat {
    AlignedQuat(const RtQuat& a_quat)
    {
        m_parts[0] = a_quat.imag.x;
        m_parts[1] = a_quat.imag.y;
        m_parts[2] = a_quat.imag.z;
        m_parts[3] = a_quat.real;
    }
    float& operator[](int a_index) { return m_parts[a_index]; }
    float Length() const
    {
        return sqrtf(m_parts[0] * m_parts[0] + m_parts[1] * m_parts[1] + m_parts[2] * m_parts[2] +
                     m_parts[3] * m_parts[3]);
    }
    void Normalize()
    {
        float length = Length();
        if (length == 0.0f) {
            m_parts[0] = m_parts[1] = m_parts[2] = m_parts[3] = 0.0f;
        } else {
            float inverse = 1.0f / length;
            m_parts[0] *= inverse;
            m_parts[1] *= inverse;
            m_parts[2] *= inverse;
            m_parts[3] *= inverse;
        }
    }

    /* 0x00 */ float m_parts[4];  // x, y, z, real
} __attribute__((aligned(16)));

// The index of the largest of the four
static inline int LargestOfFour(float a_first, float a_second, float a_third, float a_fourth)
{
    if (a_first > a_second && a_first > a_third && a_first > a_fourth) {
        return 0;
    }
    if (a_second > a_third && a_second > a_fourth) {
        return 1;
    }
    if (a_third > a_fourth) {
        return 2;
    }
    return 3;
}

// 0x802BA79C
bool FastTitleScreen::SetState(int a_state)
{
    if (a_state == m_state) {
        return true;
    }
    switch (a_state) {
    case 1:
        return SetState(2);
    case 3:
        return SetState(4);
    case 2:
        SetModuleDrawEnabled(m_movie, false);
        break;
    case 4:
        SetModuleDrawEnabled(m_movie, true);
        break;
    default:
        return false;
    }
    m_state = a_state;
    return true;
}

// 0x802BA894
int FastTitleScreen::GetOwnSlot()
{
    return 4;
}

// PackScale, UnpackScale and UnpackQuat are only in the game inlined into the functions that use them

// Scales are kept in 8192ths
static void PackScale(unsigned short* a_packed, const float* a_scale)
{
    int packedX = 8192.0f * a_scale[0] + 0.5f;
    int packedY = 8192.0f * a_scale[1] + 0.5f;
    int packedZ = 8192.0f * a_scale[2] + 0.5f;
    a_packed[0] = Clamp(packedX, g_minPackedScaleX, g_maxPackedScaleX);
    a_packed[1] = Clamp(packedY, g_minPackedScaleY, g_maxPackedScaleY);
    a_packed[2] = Clamp(packedZ, g_minPackedScaleZ, g_maxPackedScaleZ);
}

static void UnpackScale(float* a_scale, const unsigned short* a_packed)
{
    for (int i = 0; i < 3; i++) {
        a_scale[i] = a_packed[i] * (1.0f / 8192.0f);
    }
}

// 0x802BA89C
// Keeps the three parts after the largest one as 15 bits each; the top bits hold the largest part's
// sign and index
void PackQuat(RtQuat* a_quat, unsigned short* a_packed)
{
    AlignedQuat quat(*a_quat);
    quat.Normalize();
    int part = LargestOfFour(fabsf(quat[0]), fabsf(quat[1]), fabsf(quat[2]), fabsf(quat[3]));
    a_packed[0] = (quat[part] < 0.0f ? 1 : 0) << 15;
    a_packed[1] = (part / 2) << 15;
    a_packed[2] = part << 15;
    for (int k = 0; k < 3; k++) {
        part = (part + 1) % 4;
        int value = quat[part] * (16384.0f / g_quatPartRange) + 16384.5f;
        a_packed[k] |= (unsigned short)Clamp(value, g_minPackedQuat, g_maxPackedQuat);
    }
}

// The largest part comes from the other three, as the quaternion's length is 1
static void UnpackQuat(RtQuat* a_quat, const unsigned short* a_packed)
{
    float scale = g_quatPartRange / 16384.0f;
    int negative = a_packed[0] >> 15;
    int largest = (a_packed[1] >> 15) * 2 + (a_packed[2] >> 15);
    float first = ((a_packed[0] & 0x7FFF) - 0x4000) * scale;
    float second = ((a_packed[1] & 0x7FFF) - 0x4000) * scale;
    float third = ((a_packed[2] & 0x7FFF) - 0x4000) * scale;
#if AVOID_UB
    // indexing a quaternion's members as an array of four floats is undefined: unpack into a real one
    float parts[4];
    parts[(largest + 1) % 4] = first;
    parts[(largest + 2) % 4] = second;
    parts[(largest + 3) % 4] = third;
    parts[largest] = sqrtf(1.0f - first * first - second * second - third * third);
    if (negative) {
        parts[largest] = -parts[largest];
    }
    a_quat->imag.x = parts[0];
    a_quat->imag.y = parts[1];
    a_quat->imag.z = parts[2];
    a_quat->real = parts[3];
#else
    ((float*)a_quat)[(largest + 1) % 4] = first;
    ((float*)a_quat)[(largest + 2) % 4] = second;
    ((float*)a_quat)[(largest + 3) % 4] = third;
    ((float*)a_quat)[largest] = sqrtf(1.0f - first * first - second * second - third * third);
    if (negative) {
        ((float*)a_quat)[largest] = -((float*)a_quat)[largest];
    }
#endif
}

// 0x802BAB70
void ApplyPackedKey(RwMatrixTag* a_matrix, PackedInterpFrame* a_frame)
{
    QuatToMatrix(a_matrix, &a_frame->m_rotation);
    a_matrix->pos = a_frame->m_position;
    ScaleVector(&a_matrix->right, a_frame->m_scale.x);
    ScaleVector(&a_matrix->up, a_frame->m_scale.y);
    ScaleVector(&a_matrix->at, a_frame->m_scale.z);
    a_matrix->flags &= ~(MATRIX_IDENTITY | MATRIX_UNIT_AXES);
}

// 0x802BAD28
void InterpolatePackedKeys(PackedInterpFrame* a_out, PackedKeyFrame* a_from, PackedKeyFrame* a_to,
                           float a_time)
{
    float fraction = (a_time - a_from->m_time) / (a_to->m_time - a_from->m_time);
    RtQuat from;
    RtQuat to;
    float fromScale[3];
    float toScale[3];
    UnpackScale(fromScale, a_from->m_scale);
    UnpackScale(toScale, a_to->m_scale);
    UnpackQuat(&from, a_from->m_rotation);
    UnpackQuat(&to, a_to->m_rotation);
    float dot = from.imag.x * to.imag.x + from.imag.y * to.imag.y + from.imag.z * to.imag.z
                + from.real * to.real;
    LerpVector(&a_out->m_position, &a_from->m_position, &a_to->m_position, fraction);
    LerpVector(&a_out->m_scale, fromScale, toScale, fraction);
    if (dot < 0.0f) {
        dot = -dot;
        NegateQuat(&to);
    }
    float fromWeight;
    KeySlerpWeights(dot, fromWeight, fraction);
    WeighQuats(&a_out->m_rotation, &from, &to, fromWeight, fraction);
}

// 0x802BB40C
void BlendPackedKeys(PackedInterpFrame* a_out, PackedInterpFrame* a_from, PackedInterpFrame* a_to,
                     float a_amount)
{
    RtQuat& from = a_from->m_rotation;
    RtQuat& to = a_to->m_rotation;
    float dot = from.imag.x * to.imag.x + from.imag.y * to.imag.y + from.imag.z * to.imag.z
                + from.real * to.real;
    LerpVector(&a_out->m_position, &a_from->m_position, &a_to->m_position, a_amount);
    LerpVector(&a_out->m_scale, &a_from->m_scale, &a_to->m_scale, a_amount);
    if (dot < 0.0f) {
        dot = -dot;
        NegateQuat(&to);
    }
    float fromWeight;
    KeySlerpWeights(dot, fromWeight, a_amount);
    WeighQuats(&a_out->m_rotation, &from, &to, fromWeight, a_amount);
}

// 0x802BB658
RtAnimAnimation* ReadPackedKeys(RwStream* a_stream, RtAnimAnimation* a_anim)
{
    PackedKeyFrame* frame;
    int i;
    PackedKeyFrame* frames = (PackedKeyFrame*)a_anim->pFrames;
    for (frame = frames, i = 0; i < a_anim->numFrames; frame++, i++) {
        int offset;
        if (!RwStreamReadInt32(a_stream, &offset, sizeof(offset))) {
            return 0;
        }
        if (!RwStreamReadReal(a_stream, &frame->m_time, sizeof(frame->m_time))) {
            return 0;
        }
        if (!RwStreamReadReal(a_stream, &frame->m_position.x, sizeof(frame->m_position))) {
            return 0;
        }
        if (!RwStreamReadInt16(a_stream, (short*)frame->m_rotation, sizeof(frame->m_rotation))) {
            return 0;
        }
        if (!RwStreamReadInt16(a_stream, (short*)frame->m_scale, sizeof(frame->m_scale))) {
            return 0;
        }
        if (offset < 0) {
            frame->m_prevFrame = 0;
        } else {
            frame->m_prevFrame = &frames[offset / sizeof(PackedKeyFrame)];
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

// 0x802BB7B8
int WritePackedKeys(const RtAnimAnimation* a_anim, RwStream* a_stream)
{
    int count = a_anim->numFrames;
    PackedKeyFrame* frame;
    int i;
    PackedKeyFrame* frames = (PackedKeyFrame*)a_anim->pFrames;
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
        if (!RwStreamWriteReal(a_stream, &frame->m_position.x, sizeof(frame->m_position))) {
            return 0;
        }
        if (!RwStreamWriteInt16(a_stream, (const short*)frame->m_rotation, sizeof(frame->m_rotation))) {
            return 0;
        }
        if (!RwStreamWriteInt16(a_stream, (const short*)frame->m_scale, sizeof(frame->m_scale))) {
            return 0;
        }
    }
    return 1;
}

// 0x802BB8C4
int GetPackedKeysSize(const RtAnimAnimation* a_anim)
{
    int size = sizeof(PackedKeyFrame);
    size *= a_anim->numFrames;
    return size;
}

// 0x802BB8D4
// Turns a_frame into its difference from a_start (the scale as a ratio)
void SubtractPackedKey(PackedKeyFrame* a_frame, PackedKeyFrame* a_start)
{
    RtQuat rotation;
    RtQuat startRotation;
    UnpackQuat(&startRotation, a_start->m_rotation);
    RtQuat inverse;
    InvertQuat(&inverse, &startRotation);
    UnpackQuat(&rotation, a_frame->m_rotation);
    RtQuat turn;
    MultiplyQuats(&turn, &inverse, &rotation);
    PackQuat(&turn, a_frame->m_rotation);
    a_frame->m_position.x -= a_start->m_position.x;
    a_frame->m_position.y -= a_start->m_position.y;
    a_frame->m_position.z -= a_start->m_position.z;
    float scale[3];
    float startScale[3];
    UnpackScale(startScale, a_start->m_scale);
    UnpackScale(scale, a_frame->m_scale);
    for (int i = 0; i < ARRAY_SIZE(scale); i++) {
        scale[i] /= startScale[i];
    }
    PackScale(a_frame->m_scale, scale);
}

// 0x802BBF8C
void AddPackedKeys(PackedInterpFrame* a_out, PackedInterpFrame* a_first, PackedInterpFrame* a_second)
{
    MultiplyQuats(&a_out->m_rotation, &a_first->m_rotation, &a_second->m_rotation);
    a_out->m_position.x = a_first->m_position.x + a_second->m_position.x;
    a_out->m_position.y = a_first->m_position.y + a_second->m_position.y;
    a_out->m_position.z = a_first->m_position.z + a_second->m_position.z;
    //! @bug: the scales are added, but SubtractPackedKey gives ratios, so adding a difference that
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

// 0x802BC0F0
bool RegisterPackedKeyScheme()
{
    RtAnimInterpolatorInfo info;
    info.typeID = 0x102;
    info.animKeyFrameSize = sizeof(PackedKeyFrame);
    info.interpKeyFrameSize = sizeof(PackedInterpFrame);
    info.keyFrameApplyCB = (void (*)(void*, void*))ApplyPackedKey;
    info.keyFrameBlendCB = (void (*)(void*, void*, void*, float))BlendPackedKeys;
    info.keyFrameInterpolateCB = (void (*)(void*, void*, void*, float, void*))InterpolatePackedKeys;
    info.keyFrameAddCB = (void (*)(void*, void*, void*))AddPackedKeys;
    info.keyFrameMulRecipCB = (void (*)(void*, void*))SubtractPackedKey;
    info.keyFrameStreamReadCB = ReadPackedKeys;
    info.keyFrameStreamWriteCB = (int (*)(RtAnimAnimation*, RwStream*))WritePackedKeys;
    info.keyFrameStreamGetSizeCB = (int (*)(RtAnimAnimation*))GetPackedKeysSize;
    info.customDataSize = 0;
    if (!RtAnimRegisterInterpolationScheme(&info)) {
        return false;
    }
    return true;
}
