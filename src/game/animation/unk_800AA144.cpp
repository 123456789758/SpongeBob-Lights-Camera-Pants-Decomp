// The file name is made up (the original's isn't known).
// The skeletal animations' key frames (a rotation as a quaternion, a position and a scale): working
// out a key frame's matrix, interpolating between two of them (a spherical interpolation of the
// rotations) or blending them by an amount, taking one off another, and reading and writing them.
// Also setting the trail of a model's particles. The names are made up.
// NON-MATCHING: 4 functions
#include "game/animation/unk_800AA144.h"
#include "engine/animation/unk_8001BDBC.h"
#include "game/effects/unk_800A9E04.h"
#include <math.h>
#include "game/rendering/unk_800AAD20.h"

// RenderWare (only the parts used)
extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*callback)(RpAtomic* atomic, void* data),
                              void* data);
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamWriteInt32(RwStream* stream, const int* ints, unsigned int size);
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals, unsigned int size);
}

// What the animations call for a kind of key frame
struct RtAnimInterpolatorInfo {
    /* 0x00 */ int typeID;
    /* 0x04 */ int interpKeyFrameSize;
    /* 0x08 */ int animKeyFrameSize;
    /* 0x0C */ void (*keyFrameApplyCB)(RwMatrix*, Struct_800AA174_Key*);
    /* 0x10 */ void (*keyFrameBlendCB)(Struct_800AA174_Key*, Struct_800AA174_Key*, Struct_800AA174_Key*,
                                       float);
    /* 0x14 */ void (*keyFrameInterpolateCB)(Struct_800AA174_Key*, Struct_800AA174_Key*,
                                             Struct_800AA174_Key*, float);
    /* 0x18 */ void (*keyFrameAddCB)(Struct_800AA174_Key*, Struct_800AA174_Key*,
                                     Struct_800AA174_Key*);
    /* 0x1C */ void (*keyFrameMulRecipCB)(Struct_800AA174_Key*, Struct_800AA174_Key*);
    /* 0x20 */ RtAnimAnimation* (*keyFrameStreamReadCB)(RwStream*, RtAnimAnimation*);
    /* 0x24 */ int (*keyFrameStreamWriteCB)(RtAnimAnimation*, RwStream*);
    /* 0x28 */ int (*keyFrameStreamGetSizeCB)(RtAnimAnimation*);
    /* 0x2C */ int customDataSize;
};

extern "C" int RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* info);

// 0x800AA144
void fn_800AA144(RpClump* clump, int length) {
    RpClumpForAllAtomics(clump, fn_800A9E04, &length);
}

// 0x800AA174
void fn_800AA174(RwMatrix* m, Struct_800AA174_Key* key) {
    // NON-MATCHING: first draft
    float x = key->unk8.imag.x;
    float y = key->unk8.imag.y;
    float z = key->unk8.imag.z;
    float w = key->unk8.real;
    float xx = x * x;
    float yy = y * y;
    float zz = z * z;
    float yz = y * z;
    float zx = z * x;
    float xy = x * y;
    float wx = w * x;
    float wy = w * y;
    float wz = w * z;
    m->unk0.x = 1.0f - 2.0f * (yy + zz);
    m->unk0.y = 2.0f * (xy + wz);
    m->unk0.z = 2.0f * (zx - wy);
    m->unk10.x = 2.0f * (xy - wz);
    m->unk10.y = 1.0f - 2.0f * (xx + zz);
    m->unk10.z = 2.0f * (yz + wx);
    m->unk20.x = 2.0f * (zx + wy);
    m->unk20.y = 2.0f * (yz - wx);
    m->unk20.z = 1.0f - 2.0f * (xx + yy);
    m->unk30.x = 0.0f;
    m->unk30.y = 0.0f;
    m->unk30.z = 0.0f;
    m->unkC = 3;
    m->unk30 = key->unk18;
    m->unk0.x *= key->unk24.x;
    m->unk0.y *= key->unk24.x;
    m->unk0.z *= key->unk24.x;
    m->unk10.x *= key->unk24.y;
    m->unk10.y *= key->unk24.y;
    m->unk10.z *= key->unk24.y;
    m->unk20.x *= key->unk24.z;
    m->unk20.y *= key->unk24.z;
    m->unk20.z *= key->unk24.z;
    m->unkC &= 0xFFFDFFFE;
}

// The sine of x, from its series
static inline float fn_sine(float x) {
    float x2 = x * x;
    return x * x2 *
               (x2 * (x2 * (x2 * (x2 * (1.589691e-10f * x2 + -2.505076e-8f) + 2.7557314e-6f) + -0.0001984127f) +
                      0.008333334f) + -0.16666667f) + x;
}

// The point t of the way from a to b
static inline void fn_lerp(RwV3d& out, RwV3d& a, RwV3d& b, float t) {
    out.x = t * (b.x - a.x) + a.x;
    out.y = t * (b.y - a.y) + a.y;
    out.z = t * (b.z - a.z) + a.z;
}

// Turns the weights a and b of two rotations (dot is their dot product) into those of the spherical
// interpolation, when the rotations aren't nearly the same
static inline void fn_slerpWeights(float dot, float& a, float& b) {
    if (!(dot >= 0.999f)) {
        float angle = acos(dot);
        float inv = 1.0f / fn_sine(angle);
        a = fn_sine(a * angle) * inv;
        b = fn_sine(b * angle) * inv;
    }
}

// The rotation t of the way from a to b (dot is their dot product). b is negated when that makes
// the way shorter.
static inline void fn_slerp(RtQuat& out, RtQuat& a, RtQuat& b, float& dot, float& t) {
    if (dot < 0.0f) {
        dot = -dot;
        b.imag.x = -b.imag.x;
        b.imag.y = -b.imag.y;
        b.imag.z = -b.imag.z;
        b.real = -b.real;
    }
    float s = 1.0f - t;
    fn_slerpWeights(dot, s, t);
    out.imag.x = s * a.imag.x + t * b.imag.x;
    out.imag.y = s * a.imag.y + t * b.imag.y;
    out.imag.z = s * a.imag.z + t * b.imag.z;
    out.real = s * a.real + t * b.real;
}

// 0x800AA32C
void fn_800AA32C(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b,
                 float time) {
    // NON-MATCHING: first draft
    float t = (time - a->unk4) / (b->unk4 - a->unk4);
    RtQuat& qa = a->unk8;
    RtQuat& qb = b->unk8;
    float dot = qa.imag.x * qb.imag.x + qa.imag.y * qb.imag.y + qa.imag.z * qb.imag.z + qa.real * qb.real;
    fn_lerp(out->unk18, a->unk18, b->unk18, t);
    fn_lerp(out->unk24, a->unk24, b->unk24, t);
    fn_slerp(out->unk8, qa, qb, dot, t);
}

// 0x800AA588
void fn_800AA588(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b,
                 float t) {
    // NON-MATCHING: first draft
    RtQuat& qa = a->unk8;
    RtQuat& qb = b->unk8;
    float dot = qa.imag.x * qb.imag.x + qa.imag.y * qb.imag.y + qa.imag.z * qb.imag.z + qa.real * qb.real;
    fn_lerp(out->unk18, a->unk18, b->unk18, t);
    fn_lerp(out->unk24, a->unk24, b->unk24, t);
    fn_slerp(out->unk8, qa, qb, dot, t);
}

// 0x800AA7D4
RtAnimAnimation* fn_800AA7D4(RwStream* stream, RtAnimAnimation* anim) {
    Struct_800AA174_Key* keys = (Struct_800AA174_Key*)anim->unk10;
    int i;
    for (i = 0; i < anim->unk4; i++) {
        if (RwStreamReadReal(stream, &keys[i].unk4, sizeof(Struct_800AA174_Key) - sizeof(void*)) == 0) {
            return 0;
        }
        int offset;
        if (RwStreamReadInt32(stream, &offset, sizeof(int)) == 0) {
            return 0;
        }
        if (offset < 0) {
            keys[i].unk0 = 0;
        } else {
            keys[i].unk0 = &keys[offset / sizeof(Struct_800AA174_Key)];
        }
    }
    if (anim->unk4 > 0 && keys[0].unk0 != 0) {
        for (i = 0; i < anim->unk4; i++) {
            if (keys[i].unk0 == keys) {
                break;
            }
            keys[i].unk0 = 0;
        }
    }
    return anim;
}

// 0x800AA8E4
int fn_800AA8E4(RtAnimAnimation* anim, RwStream* stream) {
    // NON-MATCHING: first draft
    Struct_800AA174_Key* keys = (Struct_800AA174_Key*)anim->unk10;
    int count = anim->unk4;
    for (int i = 0; i < count; i++) {
        if (RwStreamWriteReal(stream, &keys[i].unk4, sizeof(Struct_800AA174_Key) - sizeof(void*)) == 0) {
            return 0;
        }
        int offset;
        if (keys[i].unk0 == 0) {
            offset = -1;
        } else {
            offset = (char*)keys[i].unk0 - (char*)keys;
        }
        if (RwStreamWriteInt32(stream, &offset, sizeof(int)) == 0) {
            return 0;
        }
    }
    return 1;
}

// 0x800AA990
int fn_800AA990(RtAnimAnimation* anim) {
    int size = sizeof(Struct_800AA174_Key);
    size *= anim->unk4;
    return size;
}

// The rotation b and then a
static inline void fn_multiply(RtQuat& out, RtQuat& a, RtQuat& b) {
    out.real = a.real * b.real - (a.imag.x * b.imag.x + a.imag.y * b.imag.y + a.imag.z * b.imag.z);
    out.imag.x = a.imag.y * b.imag.z - a.imag.z * b.imag.y;
    out.imag.y = a.imag.z * b.imag.x - a.imag.x * b.imag.z;
    out.imag.z = a.imag.x * b.imag.y - a.imag.y * b.imag.x;
    out.imag.x += b.imag.x * a.real;
    out.imag.y += b.imag.y * a.real;
    out.imag.z += b.imag.z * a.real;
    out.imag.x += a.imag.x * b.real;
    out.imag.y += a.imag.y * b.real;
    out.imag.z += a.imag.z * b.real;
}

// The opposite rotation
static inline void fn_inverse(RtQuat& out, RtQuat& q) {
    float xx = q.imag.x * q.imag.x;
    float yy = q.imag.y * q.imag.y;
    float zz = q.imag.z * q.imag.z;
    float ww = q.real * q.real;
    float norm = ww + (zz + (xx + yy));
    if (norm > 0.0f) {
        norm = 1.0f / norm;
        out.real = q.real * norm;
        norm = -norm;
        out.imag.x = q.imag.x * norm;
        out.imag.y = q.imag.y * norm;
        out.imag.z = q.imag.z * norm;
    }
}

// 0x800AA9A0
void fn_800AA9A0(Struct_800AA174_Key* a, Struct_800AA174_Key* b) {
    RtQuat inverse;
    fn_inverse(inverse, b->unk8);
    RtQuat q = a->unk8;
    fn_multiply(a->unk8, inverse, q);
    a->unk18.x -= b->unk18.x;
    a->unk18.y -= b->unk18.y;
    a->unk18.z -= b->unk18.z;
    a->unk24.x /= b->unk24.x;
    a->unk24.y /= b->unk24.y;
    a->unk24.z /= b->unk24.z;
}

// 0x800AAB10
// Adds two key frames
void fn_800AAB10(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b) {
    fn_multiply(out->unk8, a->unk8, b->unk8);
    out->unk18.x = a->unk18.x + b->unk18.x;
    out->unk18.y = a->unk18.y + b->unk18.y;
    out->unk18.z = a->unk18.z + b->unk18.z;
    out->unk24.x = a->unk24.x + b->unk24.x;
    out->unk24.y = a->unk24.y + b->unk24.y;
    out->unk24.z = a->unk24.z + b->unk24.z;
}

// 0x800AAC74
bool fn_800AAC74() {
    RtAnimInterpolatorInfo info;
    info.typeID = 0x101;
    info.animKeyFrameSize = sizeof(Struct_800AA174_Key);
    info.interpKeyFrameSize = sizeof(Struct_800AA174_Key);
    info.keyFrameApplyCB = fn_800AA174;
    info.keyFrameBlendCB = fn_800AA588;
    info.keyFrameInterpolateCB = fn_800AA32C;
    info.keyFrameAddCB = fn_800AAB10;
    info.keyFrameMulRecipCB = fn_800AA9A0;
    info.keyFrameStreamReadCB = fn_800AA7D4;
    info.keyFrameStreamWriteCB = fn_800AA8E4;
    info.keyFrameStreamGetSizeCB = fn_800AA990;
    info.customDataSize = 0;
    return RtAnimRegisterInterpolationScheme(&info) != 0;
}
