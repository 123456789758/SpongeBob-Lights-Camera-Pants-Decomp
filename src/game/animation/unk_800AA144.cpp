// The file name is made up (the original's isn't known).
// The skeletal animations' key frames (a rotation as a quaternion, a position and a scale): working
// out a key frame's matrix, interpolating between two of them (a spherical interpolation of the
// rotations) or blending them by an amount, taking one off another or adding two, reading and
// writing them, and registering them with RenderWare. Also setting the trail of a model's particles.
// The names are made up.
#include "game/animation/unk_800AA144.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/animation/unk_8037C768.h"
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

// 0x800AA144
void fn_800AA144(RpClump* clump, int length) {
    RpClumpForAllAtomics(clump, fn_800A9E04, &length);
}

// The matrix of a unit quaternion
static inline void fn_toMatrix(RwMatrixTag* m, const RtQuat* q)
{
    RwV3d square;
    square.x = q->imag.x * q->imag.x;
    square.y = q->imag.y * q->imag.y;
    square.z = q->imag.z * q->imag.z;
    RwV3d cross;
    cross.x = q->imag.y * q->imag.z;
    cross.y = q->imag.z * q->imag.x;
    cross.z = q->imag.x * q->imag.y;
    RwV3d w;
    w.x = q->real * q->imag.x;
    w.y = q->real * q->imag.y;
    w.z = q->real * q->imag.z;
    m->right.x = 1.0f - 2.0f * (square.y + square.z);
    m->right.y = 2.0f * (cross.z + w.z);
    m->right.z = 2.0f * (cross.y - w.y);
    m->up.x = 2.0f * (cross.z - w.z);
    m->up.y = 1.0f - 2.0f * (square.x + square.z);
    m->up.z = 2.0f * (cross.x + w.x);
    m->at.x = 2.0f * (cross.y + w.y);
    m->at.y = 2.0f * (cross.x - w.x);
    m->at.z = 1.0f - 2.0f * (square.x + square.y);
    m->pos.x = 0.0f;
    m->pos.y = 0.0f;
    m->pos.z = 0.0f;
    m->flags = 3;
}

// 0x800AA174
void fn_800AA174(RwMatrixTag* m, Struct_800AA174_Key* key) {
    fn_toMatrix(m, &key->unk8);
    m->pos = key->unk18;
    m->right.x *= key->unk24.x;
    m->right.y *= key->unk24.x;
    m->right.z *= key->unk24.x;
    m->up.x *= key->unk24.y;
    m->up.y *= key->unk24.y;
    m->up.z *= key->unk24.y;
    m->at.x *= key->unk24.z;
    m->at.y *= key->unk24.z;
    m->at.z *= key->unk24.z;
    m->flags &= 0xFFFDFFFE;
}

// The point t of the way from a to b
static inline void fn_lerp(RwV3d& out, RwV3d& a, RwV3d& b, float t) {
    out.x = t * (b.x - a.x) + a.x;
    out.y = t * (b.y - a.y) + a.y;
    out.z = t * (b.z - a.z) + a.z;
}

// x = the sine of x (between -pi and pi), as a polynomial
static inline void fn_sin(float& x)
{
    float z = x * x;
    float v = z * x;
    float r = 8.3333337680e-03f
              + z * (-1.9841270114e-04f
                     + z * (2.7557314297e-06f + z * (-2.5050759689e-08f + z * 1.5896910177e-10f)));
    x += v * (-1.6666667163e-01f + z * r);
}

// The weights of two quaternions whose dot product is d: t is the part of the way from the first on
// entry, and the second's weight afterwards; s is the first's weight
static inline void fn_slerpWeights(float d, float& s, float& t)
{
    s = 1.0f - t;
    if (!(d >= 0.999f)) {
        float omega = acos(d);
        float sine = omega;
        fn_sin(sine);
        float inv = 1.0f / sine;
        s *= omega;
        t *= omega;
        fn_sin(s);
        fn_sin(t);
        s *= inv;
        t *= inv;
    }
}

// q = -q (the same rotation)
static inline void fn_negate(RtQuat* q)
{
    q->imag.x = -q->imag.x;
    q->imag.y = -q->imag.y;
    q->imag.z = -q->imag.z;
    q->real = -q->real;
}

// o = a * s + b * t
static inline void fn_blend(RtQuat* o, const RtQuat* a, const RtQuat* b, float s, float t)
{
    o->imag.x = s * a->imag.x + t * b->imag.x;
    o->imag.y = s * a->imag.y + t * b->imag.y;
    o->imag.z = s * a->imag.z + t * b->imag.z;
    o->real = s * a->real + t * b->real;
}

// 0x800AA32C
void fn_800AA32C(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b,
                 float time) {
    float t = (time - a->unk4) / (b->unk4 - a->unk4);
    RtQuat& qa = a->unk8;
    RtQuat& qb = b->unk8;
    float dot = qa.imag.x * qb.imag.x + qa.imag.y * qb.imag.y + qa.imag.z * qb.imag.z + qa.real * qb.real;
    fn_lerp(out->unk18, a->unk18, b->unk18, t);
    fn_lerp(out->unk24, a->unk24, b->unk24, t);
    if (dot < 0.0f) {
        dot = -dot;
        fn_negate(&qb);
    }
    float s;
    fn_slerpWeights(dot, s, t);
    fn_blend(&out->unk8, &qa, &qb, s, t);
}

// 0x800AA588
void fn_800AA588(Struct_800AA174_Key* out, Struct_800AA174_Key* a, Struct_800AA174_Key* b,
                 float t) {
    RtQuat& qa = a->unk8;
    RtQuat& qb = b->unk8;
    float dot = qa.imag.x * qb.imag.x + qa.imag.y * qb.imag.y + qa.imag.z * qb.imag.z + qa.real * qb.real;
    fn_lerp(out->unk18, a->unk18, b->unk18, t);
    fn_lerp(out->unk24, a->unk24, b->unk24, t);
    if (dot < 0.0f) {
        dot = -dot;
        fn_negate(&qb);
    }
    float s;
    fn_slerpWeights(dot, s, t);
    fn_blend(&out->unk8, &qa, &qb, s, t);
}

// 0x800AA7D4
RtAnimAnimation* fn_800AA7D4(RwStream* stream, RtAnimAnimation* anim) {
    Struct_800AA174_Key* keys = (Struct_800AA174_Key*)anim->pFrames;
    int i;
    for (i = 0; i < anim->numFrames; i++) {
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
    if (anim->numFrames > 0 && keys[0].unk0 != 0) {
        for (i = 0; i < anim->numFrames; i++) {
            if (keys[i].unk0 == keys) {
                break;
            }
            keys[i].unk0 = 0;
        }
    }
    return anim;
}

// 0x800AA8E4
int fn_800AA8E4(const RtAnimAnimation* anim, RwStream* stream) {
    int n = anim->numFrames;
    Struct_800AA174_Key* key;
    int i;
    Struct_800AA174_Key* keys = (Struct_800AA174_Key*)anim->pFrames;
    for (key = keys, i = 0; i < n; key++, i++) {
        if (RwStreamWriteReal(stream, &key->unk4, sizeof(Struct_800AA174_Key) - sizeof(void*)) == 0) {
            return 0;
        }
        int offset;
        if (key->unk0 == 0) {
            offset = -1;
        } else {
            offset = (char*)key->unk0 - (char*)keys;
        }
        if (RwStreamWriteInt32(stream, &offset, sizeof(int)) == 0) {
            return 0;
        }
    }
    return 1;
}

// 0x800AA990
int fn_800AA990(const RtAnimAnimation* anim) {
    int size = sizeof(Struct_800AA174_Key);
    size *= anim->numFrames;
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
    info.keyFrameApplyCB = (void (*)(void*, void*))fn_800AA174;
    info.keyFrameBlendCB = (void (*)(void*, void*, void*, float))fn_800AA588;
    info.keyFrameInterpolateCB = (void (*)(void*, void*, void*, float, void*))fn_800AA32C;
    info.keyFrameAddCB = (void (*)(void*, void*, void*))fn_800AAB10;
    info.keyFrameMulRecipCB = (void (*)(void*, void*))fn_800AA9A0;
    info.keyFrameStreamReadCB = fn_800AA7D4;
    info.keyFrameStreamWriteCB = (int (*)(RtAnimAnimation*, RwStream*))fn_800AA8E4;
    info.keyFrameStreamGetSizeCB = (int (*)(RtAnimAnimation*))fn_800AA990;
    info.customDataSize = 0;
    return RtAnimRegisterInterpolationScheme(&info) != 0;
}
