// The file name is made up (the original's isn't known).
// The game's second compressed key frame scheme: making a matrix from a frame, interpolating,
// blending and adding frames, reading and writing the animation, turning frames into differences
// from a start frame, and registering the scheme with RenderWare. The names are made up.
#include "game/animation/unk_802BC1DC.h"

// A float's bits
union Struct_802BC1DC_Bits {
    /* 0x00 */ float unk0;
    /* 0x00 */ int unk0i;
};

// A 16 bit float (a sign, 4 bits of exponent and 11 of mantissa) as a float
static inline float fn_fromHalf(unsigned short h)
{
    Struct_802BC1DC_Bits v;
    v.unk0i = (h & 0x8000) << 16;
    if (h & 0x7FFF) {
        v.unk0i |= ((h & 0x7800) << 12) + 0x38000000;
        v.unk0i |= (h & 0x7FF) << 12;
    }
    return v.unk0;
}

// Rounds to the 16 bit float; too large becomes the largest, too small becomes zero
static inline unsigned short fn_toHalf(float x)
{
    // volatile: the value is stored and immediately read back
    volatile Struct_802BC1DC_Bits v;
    v.unk0 = x;
    if ((v.unk0i & 0xFFF) >= 0x800) {
        int e = (v.unk0i >> 23) & 0xFF;
        if (e > 12 && (e < 254 || (v.unk0i & 0x7FF000) != 0x7FF000)) {
            Struct_802BC1DC_Bits half;
            half.unk0i = v.unk0i & 0x80000000;
            half.unk0i |= (e - 12) << 23;
            v.unk0 += half.unk0;
        }
    }
    v.unk0i &= 0xFFFFF000;
    if ((v.unk0i & 0x7F800000) > 0x3F800000) {
        v.unk0i = (v.unk0i & 0x80000000) | 0x7FFFF000;
    }
    if ((v.unk0i & 0x7F800000) < 0x38000000) {
        v.unk0i &= 0x80000000;
    }
    unsigned short h = (v.unk0i >> 16) & 0x8000;
    if (v.unk0i & 0x7FFFFFFF) {
        h |= (((v.unk0i >> 23) & 0xFF) - 112) << 11;
        h |= (v.unk0i >> 12) & 0x7FF;
    }
    return h;
}

// A key frame's quaternion
static inline void fn_unpackQuat(RtQuat* q, const unsigned short* packed)
{
    q->imag.x = fn_fromHalf(packed[0]);
    q->imag.y = fn_fromHalf(packed[1]);
    q->imag.z = fn_fromHalf(packed[2]);
    q->real = fn_fromHalf(packed[3]);
}

// o = q's inverse (o isn't set if q is zero)
static inline void fn_reciprocal(RtQuat* o, const RtQuat* q)
{
    float len = q->imag.x * q->imag.x + q->imag.y * q->imag.y + q->imag.z * q->imag.z
                + q->real * q->real;
    if (len > 0.0f) {
        float inv = 1.0f / len;
        float neg = -inv;
        o->real = q->real * inv;
        o->imag.x = q->imag.x * neg;
        o->imag.y = q->imag.y * neg;
        o->imag.z = q->imag.z * neg;
    }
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

static inline void fn_lerp(RwV3d* out, const RwV3d* a, const RwV3d* b, float t)
{
    out->x = fn_lerp(a->x, b->x, t);
    out->y = fn_lerp(a->y, b->y, t);
    out->z = fn_lerp(a->z, b->z, t);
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

// o = a * b (o is neither of them)
static inline void fn_multiply(RtQuat* o, RtQuat* a, RtQuat* b)
{
    o->real = a->real * b->real
              - (a->imag.x * b->imag.x + a->imag.y * b->imag.y + a->imag.z * b->imag.z);
    o->imag.x = a->imag.y * b->imag.z - a->imag.z * b->imag.y;
    o->imag.y = a->imag.z * b->imag.x - a->imag.x * b->imag.z;
    o->imag.z = a->imag.x * b->imag.y - a->imag.y * b->imag.x;
    o->imag.x += b->imag.x * a->real;
    o->imag.y += b->imag.y * a->real;
    o->imag.z += b->imag.z * a->real;
    o->imag.x += a->imag.x * b->real;
    o->imag.y += a->imag.y * b->real;
    o->imag.z += a->imag.z * b->real;
}

// m from a unit quaternion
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

// 0x802BC1DC
void fn_802BC1DC(RwMatrixTag* m, Struct_802BC1DC_Interp* f)
{
    fn_toMatrix(m, &f->unk8);
    m->pos = f->unk18;
}

// 0x802BC2F0
void fn_802BC2F0(Struct_802BC1DC_Interp* out, Struct_802BC1DC_Key* a,
                 Struct_802BC1DC_Key* b, float time)
{
    float t = (time - a->unk4) / (b->unk4 - a->unk4);
    RtQuat qa;
    fn_unpackQuat(&qa, a->unk8);
    RtQuat qb;
    fn_unpackQuat(&qb, b->unk8);
    float d = qa.imag.x * qb.imag.x + qa.imag.y * qb.imag.y + qa.imag.z * qb.imag.z
              + qa.real * qb.real;
    fn_lerp(&out->unk18, &a->unk10, &b->unk10, t);
    if (d < 0.0f) {
        d = -d;
        fn_negate(&qb);
    }
    float s;
    fn_slerpWeights(d, s, t);
    fn_blend(&out->unk8, &qa, &qb, s, t);
}

// 0x802BC694
void fn_802BC694(Struct_802BC1DC_Interp* out, Struct_802BC1DC_Interp* a,
                 Struct_802BC1DC_Interp* b, float alpha)
{
    float d = a->unk8.imag.x * b->unk8.imag.x + a->unk8.imag.y * b->unk8.imag.y
              + a->unk8.imag.z * b->unk8.imag.z + a->unk8.real * b->unk8.real;
    fn_lerp(&out->unk18, &a->unk18, &b->unk18, alpha);
    if (d < 0.0f) {
        d = -d;
        fn_negate(&b->unk8);
    }
    float s;
    fn_slerpWeights(d, s, alpha);
    fn_blend(&out->unk8, &a->unk8, &b->unk8, s, alpha);
}

// 0x802BC8A4
RtAnimAnimation* fn_802BC8A4(RwStream* stream, RtAnimAnimation* anim)
{
    Struct_802BC1DC_Key* frames = (Struct_802BC1DC_Key*)anim->pFrames;
    Struct_802BC1DC_Key* f = frames;
    int i;
    for (i = 0; i < anim->numFrames; f++, i++) {
        int offset;
        if (!RwStreamReadInt32(stream, &offset, sizeof(offset))) {
            return 0;
        }
        if (!RwStreamReadReal(stream, &f->unk4, sizeof(f->unk4))) {
            return 0;
        }
        if (!RwStreamReadInt16(stream, (short*)f->unk8, sizeof(f->unk8))) {
            return 0;
        }
        if (!RwStreamReadReal(stream, &f->unk10.x, sizeof(f->unk10))) {
            return 0;
        }
        if (offset < 0) {
            f->unk0 = 0;
        } else {
            f->unk0 = &frames[offset / sizeof(Struct_802BC1DC_Key)];
        }
    }
    // The first frames have none before them
    if (anim->numFrames > 0 && frames->unk0 != 0) {
        f = frames;
        for (i = 0; i < anim->numFrames; f++, i++) {
            if (f->unk0 == frames) {
                break;
            }
            f->unk0 = 0;
        }
    }
    return anim;
}

// 0x802BCA00
int fn_802BCA00(const RtAnimAnimation* anim, RwStream* stream)
{
    int n = anim->numFrames;
    Struct_802BC1DC_Key* f;
    int i;
    Struct_802BC1DC_Key* frames = (Struct_802BC1DC_Key*)anim->pFrames;
    for (f = frames, i = 0; i < n; f++, i++) {
        int offset;
        if (f->unk0 == 0) {
            offset = -1;
        } else {
            offset = (const char*)f->unk0 - (const char*)frames;
        }
        if (!RwStreamWriteInt32(stream, &offset, sizeof(offset))) {
            return 0;
        }
        if (!RwStreamWriteReal(stream, &f->unk4, sizeof(f->unk4))) {
            return 0;
        }
        if (!RwStreamWriteInt16(stream, (const short*)f->unk8, sizeof(f->unk8))) {
            return 0;
        }
        if (!RwStreamWriteReal(stream, &f->unk10.x, sizeof(f->unk10))) {
            return 0;
        }
    }
    return 1;
}

// 0x802BCAEC
int fn_802BCAEC(const RtAnimAnimation* anim)
{
    int size = sizeof(Struct_802BC1DC_Key);
    size *= anim->numFrames;
    return size;
}

// 0x802BCAFC
void fn_802BCAFC(Struct_802BC1DC_Key* f, Struct_802BC1DC_Key* start)
{
    RtQuat from;
    from.imag.x = fn_fromHalf(start->unk8[0]);
    from.imag.y = fn_fromHalf(start->unk8[1]);
    from.imag.z = fn_fromHalf(start->unk8[2]);
    from.real = fn_fromHalf(start->unk8[3]);
    RtQuat inverse;
    fn_reciprocal(&inverse, &from);
    RtQuat q;
    q.imag.x = fn_fromHalf(f->unk8[0]);
    q.imag.y = fn_fromHalf(f->unk8[1]);
    q.imag.z = fn_fromHalf(f->unk8[2]);
    q.real = fn_fromHalf(f->unk8[3]);
    RtQuat turn;
    fn_multiply(&turn, &inverse, &q);
    f->unk8[0] = fn_toHalf(turn.imag.x);
    f->unk8[1] = fn_toHalf(turn.imag.y);
    f->unk8[2] = fn_toHalf(turn.imag.z);
    f->unk8[3] = fn_toHalf(turn.real);
    f->unk10.x -= start->unk10.x;
    f->unk10.y -= start->unk10.y;
    f->unk10.z -= start->unk10.z;
}

// 0x802BD150
void fn_802BD150(Struct_802BC1DC_Interp* out, Struct_802BC1DC_Interp* a,
                 Struct_802BC1DC_Interp* b)
{
    fn_multiply(&out->unk8, &a->unk8, &b->unk8);
    out->unk18.x = a->unk18.x + b->unk18.x;
    out->unk18.y = a->unk18.y + b->unk18.y;
    out->unk18.z = a->unk18.z + b->unk18.z;
}

// 0x802BD284
bool fn_802BD284()
{
    RtAnimInterpolatorInfo info;
    info.typeID = 0x103;
    info.animKeyFrameSize = sizeof(Struct_802BC1DC_Key);
    info.interpKeyFrameSize = sizeof(Struct_802BC1DC_Interp);
    info.keyFrameApplyCB = (void (*)(void*, void*))fn_802BC1DC;
    info.keyFrameBlendCB = (void (*)(void*, void*, void*, float))fn_802BC694;
    info.keyFrameInterpolateCB = (void (*)(void*, void*, void*, float, void*))fn_802BC2F0;
    info.keyFrameAddCB = (void (*)(void*, void*, void*))fn_802BD150;
    info.keyFrameMulRecipCB = (void (*)(void*, void*))fn_802BCAFC;
    info.keyFrameStreamReadCB = fn_802BC8A4;
    info.keyFrameStreamWriteCB = (int (*)(RtAnimAnimation*, RwStream*))fn_802BCA00;
    info.keyFrameStreamGetSizeCB = (int (*)(RtAnimAnimation*))fn_802BCAEC;
    info.customDataSize = 0;
    if (!RtAnimRegisterInterpolationScheme(&info)) {
        return false;
    }
    return true;
}
