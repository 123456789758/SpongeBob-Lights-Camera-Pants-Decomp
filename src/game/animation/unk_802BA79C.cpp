// The file name is made up (the original's isn't known).
// The title movie screen's state changes, and the game's first compressed key frame scheme:
// packing a quaternion, making a matrix from a frame, interpolating, blending and adding frames,
// reading and writing the animation, turning frames into differences from a start frame, and
// registering the scheme with RenderWare. The names are made up.
#include "game/animation/unk_802BA79C.h"
#include "game/menus/unk_802BA06C.h"

// The packed values' ranges (each scale's, and the quaternions')
#pragma push
#pragma explicit_zero_data on
int lbl_804E6328 = 0;
int lbl_804E632C = 0xFFFF;
int lbl_804E6330 = 0;
int lbl_804E6334 = 0xFFFF;
int lbl_804E6338 = 0;
int lbl_804E633C = 0xFFFF;
int lbl_804E6340 = 0;
int lbl_804E6344 = 0x7FFF;
#pragma pop

extern "C" double sqrt(double x);

// The quaternions' parts are within 1/sqrt(2) (but for the largest)
const float lbl_804E6AA8 = 1.0 / sqrt(2.0);

// v kept from min to max
static inline int fn_limit(const int& v, const int& min, const int& max)
{
    if (v < min) {
        return min;
    }
    if (v > max) {
        return max;
    }
    return v;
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

static inline void fn_lerp(RwV3d* out, const float* a, const float* b, float t)
{
    out->x = fn_lerp(a[0], b[0], t);
    out->y = fn_lerp(a[1], b[1], t);
    out->z = fn_lerp(a[2], b[2], t);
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

// v *= s
static inline void fn_scale(RwV3d* v, const float& s)
{
    v->x *= s;
    v->y *= s;
    v->z *= s;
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

// A vector of four, 16 byte aligned
struct Struct_802BA89C {
    Struct_802BA89C(const RtQuat& q) : x(q.imag.x), y(q.imag.y), z(q.imag.z), w(q.real) {}
    float& operator[](int i) { return (&x)[i]; }
    float fn_length() const { return sqrtf(x * x + y * y + z * z + w * w); }
    void fn_normalize()
    {
        float len = fn_length();
        if (len == 0.0f) {
            x = y = z = w = 0.0f;
        } else {
            float inv = 1.0f / len;
            x *= inv;
            y *= inv;
            z *= inv;
            w *= inv;
        }
    }

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0C */ float w;
} __attribute__((aligned(16)));

// The largest of four (0-3)
static inline int fn_largest(float x, float y, float z, float w)
{
    if (x > y && x > z && x > w) {
        return 0;
    }
    if (y > z && y > w) {
        return 1;
    }
    if (z > w) {
        return 2;
    }
    return 3;
}

// Shows or hides the movie
static inline void fn_show(Struct_800B18E0* movie, bool show)
{
    movie->unkD = show;
    movie->fn_vt20(show);
}

// 0x802BA79C
bool Struct_802BA06C::fn_vt24(int state)
{
    if (state == unk14) {
        return true;
    }
    switch (state) {
    case 1:
        return fn_vt24(2);
    case 3:
        return fn_vt24(4);
    case 2:
        fn_show(unk10, false);
        break;
    case 4:
        fn_show(unk10, true);
        break;
    default:
        return false;
    }
    unk14 = state;
    return true;
}

// 0x802BA894
int Struct_802BA06C::fn_vt20()
{
    return 4;
}

// A scale as a key frame keeps it (rounded to 1/8192). Like fn_unpackScale and fn_unpackQuat below it
// isn't in the game by itself, only as part of the functions that use it; the names are ours
static void fn_packScale(unsigned short* packed, const float* scale)
{
    int x = 8192.0f * scale[0] + 0.5f;
    int y = 8192.0f * scale[1] + 0.5f;
    int z = 8192.0f * scale[2] + 0.5f;
    packed[0] = fn_limit(x, lbl_804E6328, lbl_804E632C);
    packed[1] = fn_limit(y, lbl_804E6330, lbl_804E6334);
    packed[2] = fn_limit(z, lbl_804E6338, lbl_804E633C);
}

// A key frame's scale (8192 is 1)
static void fn_unpackScale(float* scale, const unsigned short* packed)
{
    for (int i = 0; i < 3; i++) {
        scale[i] = packed[i] * (1.0f / 8192.0f);
    }
}

// 0x802BA89C
void fn_802BA89C(RtQuat* q, unsigned short* packed)
{
    Struct_802BA89C n(*q);
    n.fn_normalize();
    int i = fn_largest(fabsf(n.x), fabsf(n.y), fabsf(n.z), fabsf(n.w));
    packed[0] = (n[i] < 0.0f ? 1 : 0) << 15;
    packed[1] = (i / 2) << 15;
    packed[2] = i << 15;
    for (int k = 0; k < 3; k++) {
        i = (i + 1) % 4;
        int v = n[i] * (16384.0f / lbl_804E6AA8) + 16384.5f;
        packed[k] |= (unsigned short)fn_limit(v, lbl_804E6340, lbl_804E6344);
    }
}

// A packed quaternion: three parts, and which the other (the largest) is and its sign
static void fn_unpackQuat(RtQuat* q, const unsigned short* packed)
{
    float scale = lbl_804E6AA8 / 16384.0f;
    int negative = packed[0] >> 15;
    int i = (packed[1] >> 15) * 2 + (packed[2] >> 15);
    float a = ((packed[0] & 0x7FFF) - 0x4000) * scale;
    float b = ((packed[1] & 0x7FFF) - 0x4000) * scale;
    float c = ((packed[2] & 0x7FFF) - 0x4000) * scale;
    ((float*)q)[(i + 1) % 4] = a;
    ((float*)q)[(i + 2) % 4] = b;
    ((float*)q)[(i + 3) % 4] = c;
    ((float*)q)[i] = sqrtf(1.0f - a * a - b * b - c * c);
    if (negative) {
        ((float*)q)[i] = -((float*)q)[i];
    }
}

// 0x802BAB70
void fn_802BAB70(RwMatrixTag* m, Struct_802BA79C_Interp* f)
{
    fn_toMatrix(m, &f->unk8);
    m->pos = f->unk18;
    fn_scale(&m->right, f->unk24.x);
    fn_scale(&m->up, f->unk24.y);
    fn_scale(&m->at, f->unk24.z);
    m->flags &= ~0x20001;
}

// 0x802BAD28
void fn_802BAD28(Struct_802BA79C_Interp* out, Struct_802BA79C_Key* a,
                 Struct_802BA79C_Key* b, float time)
{
    float t = (time - a->unk4) / (b->unk4 - a->unk4);
    RtQuat qa;
    RtQuat qb;
    float sa[3];
    float sb[3];
    fn_unpackScale(sa, a->unk1A);
    fn_unpackScale(sb, b->unk1A);
    fn_unpackQuat(&qa, a->unk14);
    fn_unpackQuat(&qb, b->unk14);
    float d = qa.imag.x * qb.imag.x + qa.imag.y * qb.imag.y + qa.imag.z * qb.imag.z
              + qa.real * qb.real;
    fn_lerp(&out->unk18, &a->unk8, &b->unk8, t);
    fn_lerp(&out->unk24, sa, sb, t);
    if (d < 0.0f) {
        d = -d;
        fn_negate(&qb);
    }
    float s;
    fn_slerpWeights(d, s, t);
    fn_blend(&out->unk8, &qa, &qb, s, t);
}

// 0x802BB40C
void fn_802BB40C(Struct_802BA79C_Interp* out, Struct_802BA79C_Interp* a,
                 Struct_802BA79C_Interp* b, float alpha)
{
    float d = a->unk8.imag.x * b->unk8.imag.x + a->unk8.imag.y * b->unk8.imag.y
              + a->unk8.imag.z * b->unk8.imag.z + a->unk8.real * b->unk8.real;
    fn_lerp(&out->unk18, &a->unk18, &b->unk18, alpha);
    fn_lerp(&out->unk24, &a->unk24, &b->unk24, alpha);
    if (d < 0.0f) {
        d = -d;
        fn_negate(&b->unk8);
    }
    float s;
    fn_slerpWeights(d, s, alpha);
    fn_blend(&out->unk8, &a->unk8, &b->unk8, s, alpha);
}

// 0x802BB658
RtAnimAnimation* fn_802BB658(RwStream* stream, RtAnimAnimation* anim)
{
    Struct_802BA79C_Key* f;
    int i;
    Struct_802BA79C_Key* frames = (Struct_802BA79C_Key*)anim->pFrames;
    for (f = frames, i = 0; i < anim->numFrames; f++, i++) {
        int offset;
        if (!RwStreamReadInt32(stream, &offset, sizeof(offset))) {
            return 0;
        }
        if (!RwStreamReadReal(stream, &f->unk4, sizeof(f->unk4))) {
            return 0;
        }
        if (!RwStreamReadReal(stream, &f->unk8.x, sizeof(f->unk8))) {
            return 0;
        }
        if (!RwStreamReadInt16(stream, (short*)f->unk14, sizeof(f->unk14))) {
            return 0;
        }
        if (!RwStreamReadInt16(stream, (short*)f->unk1A, sizeof(f->unk1A))) {
            return 0;
        }
        if (offset < 0) {
            f->unk0 = 0;
        } else {
            f->unk0 = &frames[offset / sizeof(Struct_802BA79C_Key)];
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

// 0x802BB7B8
int fn_802BB7B8(const RtAnimAnimation* anim, RwStream* stream)
{
    int n = anim->numFrames;
    Struct_802BA79C_Key* f;
    int i;
    Struct_802BA79C_Key* frames = (Struct_802BA79C_Key*)anim->pFrames;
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
        if (!RwStreamWriteReal(stream, &f->unk8.x, sizeof(f->unk8))) {
            return 0;
        }
        if (!RwStreamWriteInt16(stream, (const short*)f->unk14, sizeof(f->unk14))) {
            return 0;
        }
        if (!RwStreamWriteInt16(stream, (const short*)f->unk1A, sizeof(f->unk1A))) {
            return 0;
        }
    }
    return 1;
}

// 0x802BB8C4
int fn_802BB8C4(const RtAnimAnimation* anim)
{
    int size = sizeof(Struct_802BA79C_Key);
    size *= anim->numFrames;
    return size;
}

// 0x802BB8D4
void fn_802BB8D4(Struct_802BA79C_Key* f, Struct_802BA79C_Key* start)
{
    RtQuat q;
    RtQuat from;
    fn_unpackQuat(&from, start->unk14);
    RtQuat inverse;
    fn_reciprocal(&inverse, &from);
    fn_unpackQuat(&q, f->unk14);
    RtQuat turn;
    fn_multiply(&turn, &inverse, &q);
    fn_802BA89C(&turn, f->unk14);
    f->unk8.x -= start->unk8.x;
    f->unk8.y -= start->unk8.y;
    f->unk8.z -= start->unk8.z;
    float scale[3];
    float startScale[3];
    fn_unpackScale(startScale, start->unk1A);
    fn_unpackScale(scale, f->unk1A);
    for (int i = 0; i < 3; i++) {
        scale[i] /= startScale[i];
    }
    fn_packScale(f->unk1A, scale);
}

// 0x802BBF8C
void fn_802BBF8C(Struct_802BA79C_Interp* out, Struct_802BA79C_Interp* a,
                 Struct_802BA79C_Interp* b)
{
    fn_multiply(&out->unk8, &a->unk8, &b->unk8);
    out->unk18.x = a->unk18.x + b->unk18.x;
    out->unk18.y = a->unk18.y + b->unk18.y;
    out->unk18.z = a->unk18.z + b->unk18.z;
    out->unk24.x = a->unk24.x + b->unk24.x;
    out->unk24.y = a->unk24.y + b->unk24.y;
    out->unk24.z = a->unk24.z + b->unk24.z;
}

// 0x802BC0F0
bool fn_802BC0F0()
{
    RtAnimInterpolatorInfo info;
    info.typeID = 0x102;
    info.animKeyFrameSize = sizeof(Struct_802BA79C_Key);
    info.interpKeyFrameSize = sizeof(Struct_802BA79C_Interp);
    info.keyFrameApplyCB = (void (*)(void*, void*))fn_802BAB70;
    info.keyFrameBlendCB = (void (*)(void*, void*, void*, float))fn_802BB40C;
    info.keyFrameInterpolateCB = (void (*)(void*, void*, void*, float, void*))fn_802BAD28;
    info.keyFrameAddCB = (void (*)(void*, void*, void*))fn_802BBF8C;
    info.keyFrameMulRecipCB = (void (*)(void*, void*))fn_802BB8D4;
    info.keyFrameStreamReadCB = fn_802BB658;
    info.keyFrameStreamWriteCB = (int (*)(RtAnimAnimation*, RwStream*))fn_802BB7B8;
    info.keyFrameStreamGetSizeCB = (int (*)(RtAnimAnimation*))fn_802BB8C4;
    info.customDataSize = 0;
    if (!RtAnimRegisterInterpolationScheme(&info)) {
        return false;
    }
    return true;
}
