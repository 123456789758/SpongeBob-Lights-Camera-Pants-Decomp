// The file name is made up (the original's isn't known).
// An object's physical movement part: it spins the object, moves it with a velocity (blending into
// new ones) and an acceleration, bounces it off what its collision hits, follows its animation's
// root motion, and turns it to a rotation or to look at a point over time. Then the scripts'
// functions for it (IMoveSetSpin, IMoveThrow, IMoveLookAt and the rest). The names are made up.
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

extern gmType GM_VECTOR3;

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}
// Inverts m; orthonormalises m (giving its axes' scales); the scales of m's axes; m rotated by r
void fn_80094788(Struct_80007BC8* m);
void fn_80094B58(Struct_80007BC8* m, Struct_80007C74* scale);
void fn_80094F10(const RwMatrixTag* m, Struct_80007C74* scale);
void fn_800953D0(RwMatrixTag* m, const RwMatrixTag* r);

static inline float fn_lengthSq(const RwV3d& v) {
    return v.z * v.z + v.x * v.x + v.y * v.y;
}

// What the object's data gives the part
struct Struct_8003CB24_Data {
    /* 0x00 */ int unk0;
    // Whether its spin is random (up to the one given), and whether it starts turned randomly
    /* 0x04 */ bool unk4;
    /* 0x05 */ bool unk5;
    /* 0x06 */ unsigned char unk6;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ Struct_80007C74 unk1C;
    /* 0x28 */ Struct_80007C74 unk28;
    /* 0x34 */ Struct_8003272C unk34;
};

// 0x8003CB24
Struct_80031DC8* fn_8003CB24(Struct_80021F3C* o, Struct_80024768* data) {
    Struct_8003D0B4* p = new (fn_800959F4(sizeof(Struct_8003D0B4), 0)) Struct_8003D0B4;
    p->fn_vt10(o);
    if (data != 0) {
        Struct_8003CB24_Data* d = reinterpret_cast<Struct_8003CB24_Data*>(data);
        if (d->unk5) {
            // Starts turned randomly about each axes it spins about
            Struct_80031DC8_Matrix m;
            fn_copyMatrix(m, o->unk6C->unk10);
            if (fabsf(d->unk10.x) >= 0.1f) {
                fn_turnX(m, fn_randRange(0.0f, 6.2831855f));
            }
            if (fabsf(d->unk10.y) >= 0.1f) {
                fn_turnY(m, fn_randRange(0.0f, 6.2831855f));
            }
            if (fabsf(d->unk10.z) >= 0.1f) {
                fn_turnZ(m, fn_randRange(0.0f, 6.2831855f));
            }
            RwFrameTransform(o->unk6C, &m, 0);
        }
        if (d->unk4) {
            Struct_80007C74 spin;
            spin.x = fn_randRange(-d->unk10.x, d->unk10.x);
            spin.y = fn_randRange(-d->unk10.y, d->unk10.y);
            spin.z = fn_randRange(-d->unk10.z, d->unk10.z);
            p->fn_vt84(0.0f, &spin);
        } else {
            p->fn_vt84(0.0f, &d->unk10);
        }
        p->fn_vt90(0.0f, &d->unk1C);
        p->fn_vt98(&d->unk28);
        p->fn_vt7C(&d->unk34);
        p->unkFC = d->unk8;
        p->unk107 = d->unk6;
        p->unk100 = d->unkC;
    }
    return p;
}

// 0x8003D0B4
void Struct_8003D0B4::fn_vt0C() {
    Struct_80031DC8::fn_vt0C();
}

// from moved back towards to, t of the way (1 leaves it)
static inline void fn_blend(Struct_80007C74& from, const Struct_80007C74& to, float t) {
    from.x = t * (from.x - to.x) + to.x;
    from.y = t * (from.y - to.y) + to.y;
    from.z = t * (from.z - to.z) + to.z;
}

// out set to v scaled by s
static inline void fn_scale(Struct_80007C74& out, const Struct_80007C74& v, float s) {
    out.x = v.x * s;
    out.y = v.y * s;
    out.z = v.z * s;
}

// 0x8003D0D4
void Struct_8003D0B4::fn_vt84(float time, const Struct_80007C74* spin) {
    unk108 = false;
    unk109 = false;
    unkA0 = 0.0f;
    if (time < 0.01f) {
        float length = sqrtf(spin->x * spin->x + spin->y * spin->y + spin->z * spin->z);
        unk105 = length > 0.0001f;
        fn_scale(unk80, *spin, 0.017453292f);
        unk98 = 0.0f;
    } else {
        if (unk105 && unk98 > 0.0f) {
            fn_blend(unk8C, unk80, unk98 / unk9C);
        } else {
            unk8C = unk80;
        }
        unk105 = true;
        fn_scale(unk80, *spin, 0.017453292f);
        unk98 = time;
        unk9C = time;
    }
}

// 0x8003D2EC
void Struct_8003D0B4::fn_vt88(float time, float ease, const Struct_80007C74* angles) {
    const float k = 0.017453292f;
    unk108 = false;
    unk105 = false;
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    if (time < 0.01f) {
        unk109 = false;
        RtQuat q;
        fn_8004006C(k * angles->x, k * angles->y, k * angles->z, &q);
        Struct_80007C74 pos(m.pos);
        fn_80093DFC(&m, &q);
        m.pos.x = pos.x;
        m.pos.y = pos.y;
        m.pos.z = pos.z;
        RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
    } else {
        unk109 = true;
        fn_8004006C(k * angles->x, k * angles->y, k * angles->z, &unkB4);
        fn_80096AAC(&unkA4, &m, 1);
        unkC4 = 0.0f;
        unkC8 = time;
        unkCC = ease;
    }
}

// 0x8003D4AC
void Struct_8003D0B4::fn_vt90(float time, const Struct_80007C74* v) {
    if (time < 0.01f) {
        unk104 = v->fn_lengthSq() > 0.01f;
        // The cast drops const, so v's fields are read again after the test
        Struct_80007C74* from = (Struct_80007C74*)v;
        unkD0.x = from->x;
        unkD0.y = from->y;
        unkD0.z = from->z;
        unkE8 = 0.0f;
        return;
    }
    if (unkE8 > 0.0f) {
        fn_blend(unkDC, unkD0, unkE8 / unkEC);
    } else {
        unkDC = unkD0;
    }
    unk104 = true;
    unkD0 = *v;
    unkEC = time;
    unkE8 = time;
}

// 0x8003D5A8
void Struct_8003D0B4::fn_vt94(const Struct_80007C74* v) {
    unkD0.x += v->x;
    unkD0.y += v->y;
    unkD0.z += v->z;
    unk104 = unkD0.fn_lengthSq() > 0.01f;
}

// The direction x, y, z made one unit long (zero stays zero); gives its old length
static inline float fn_normalize(float& x, float& y, float& z) {
    float length = sqrtf(x * x + y * y + z * z);
    if (length == 0.0f) {
        x = y = z = 0.0f;
    } else {
        float r = 1.0f / length;
        x *= r;
        y *= r;
        z *= r;
    }
    return length;
}

static inline float fn_normalize(Struct_80007C74& v) {
    return fn_normalize(v.x, v.y, v.z);
}

// Sets v's components
static inline void fn_set(Struct_80007C74& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}
// Sets v to the cross product of a and b
static inline void fn_setCross(Struct_80007C74& v, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(v, a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// 0x8003D610
void Struct_8003D0B4::fn_8003D610(float time, const Struct_80007C74* target) {
    RwMatrixTag* ltm = RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
    Struct_80007C74 d(target->x - ltm->pos.x, target->y - ltm->pos.y,
                      target->z - ltm->pos.z);
    float x = unkF0.x;
    float y = unkF0.y;
    float z = unkF0.z;
    float length = fn_normalize(x, y, z);
    Struct_80007C74 g(x, y, z);
    // Across, and along the ground towards the target
    Struct_80007C74 c;
    fn_setCross(c, g, d);
    fn_normalize(c);
    Struct_80007C74 h;
    fn_setCross(h, c, g);
    Struct_80007C74 up = -g;
    // How fast it goes along the ground, and up to land there after time
    float along = fn_dot(h, d) / time;
    float rise = (-fn_dot(g, d) - 0.5f * -length * time * time) / time;
    Struct_80007C74 v = up * rise + h * along;
    fn_vt90(0.0f, &v);
}

// 0x8003D9A4
void Struct_8003D0B4::fn_vt98(const Struct_80007C74* a) {
    unkF0 = *a;
    unk106 = unkF0.fn_lengthSq() > 0.01f;
}

// 0x8003D9F4
void Struct_8003D0B4::fn_vt9C(float bounce, bool on) {
    unk107 = on;
    unkFC = bounce;
}

// v moved by m into out
static inline void fn_transform(Struct_80007C74* out, const Struct_80007C74* v, const RwMatrixTag* m) {
    out->x = m->pos.x + (v->x * m->right.x + v->y * m->up.x + v->z * m->at.x);
    out->y = m->pos.y + (v->x * m->right.y + v->y * m->up.y + v->z * m->at.y);
    out->z = m->pos.z + (v->x * m->right.z + v->y * m->up.z + v->z * m->at.z);
}

// The angle of (x, y)
static inline float fn_angle(float y, float x) {
    return atan2(y, x);
}

// 0x8003DA00
void Struct_8003D0B4::fn_vtA0(float time, float ease, float minPitch, float maxPitch,
                              const Struct_80007C74* target) {
    unk105 = false;
    unk109 = false;
    RwFrame* frame = Struct_80023F8C::unk4->unk6C;
    RwMatrixTag* local = &frame->unk10;
    // The target in the frame's parent's space (m holds the parent's matrix first)
    Struct_800331EC_Matrix m;
    if ((RwFrame*)frame->unk0[1] != 0) {
        fn_copyMatrix(m, *RwFrameGetLTM((RwFrame*)frame->unk0[1]));
        fn_80094788((Struct_80007BC8*)&m);
    } else {
        fn_identity(&m);
    }
    Struct_80007C74 p;
    fn_transform(&p, target, &m);
    Struct_80007C74 d(local->pos);
    d -= p;
    float h = sqrtf(d.x * d.x + d.z * d.z);
    float pitch = fn_angle(d.y, h);
    float yaw = fn_angle(d.z, d.x);
    Struct_80007C74 pos(local->pos);
    fn_identity(&m);
    m.pos.x = pos.x;
    m.pos.y = pos.y;
    m.pos.z = pos.z;
    fn_turnY(m, -1.5707964f - yaw);
    fn_turnX(m, -fn_clamp(-pitch, minPitch, maxPitch));
    if (time < 0.01f) {
        unk108 = false;
        RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
    } else {
        fn_80096AAC(&unkB4, &m, 1);
        fn_80096AAC(&unkA4, local, 1);
        unk108 = true;
        unkC4 = 0.0f;
        unkC8 = time;
        unkCC = ease;
    }
}

// The object's animation part
static inline Struct_8001DA18* fn_anim(Struct_80021F3C* o) {
    return o->unk30;
}

// q's inverse
static inline void fn_reciprocal(RtQuat& q) {
    float n = q.imag.x * q.imag.x + q.imag.y * q.imag.y + q.imag.z * q.imag.z + q.real * q.real;
    q.imag.x = -q.imag.x;
    q.imag.y = -q.imag.y;
    float recip = 1.0f / n;
    q.imag.z = -q.imag.z;
    q.imag.x *= recip;
    q.imag.y *= recip;
    q.imag.z *= recip;
    q.real *= recip;
}

// q times a
static inline void fn_multiply(RtQuat* q, const RtQuat* a) {
    float x = q->imag.x;
    float w = q->real;
    float z = q->imag.z;
    float y = q->imag.y;
    q->imag.x = w * a->imag.x + x * a->real + y * a->imag.z - z * a->imag.y;
    q->imag.y = w * a->imag.y - x * a->imag.z + y * a->real + z * a->imag.x;
    q->imag.z = w * a->imag.z + x * a->imag.y - y * a->imag.x + z * a->real;
    q->real = w * a->real - x * a->imag.x - y * a->imag.y - z * a->imag.z;
}

// v moved by m into out
template <class Out, class In>
static inline void fn_transformPoint(Out* out, const In* v, const RwMatrixTag* m) {
    float rx = m->pos.x + (v->x * m->right.x + v->y * m->up.x + v->z * m->at.x);
    float ry = m->pos.y + (v->x * m->right.y + v->y * m->up.y + v->z * m->at.y);
    float rz = m->pos.z + (v->x * m->right.z + v->y * m->up.z + v->z * m->at.z);
    out->x = rx;
    out->y = ry;
    out->z = rz;
}

// Moves the object's frame to m
static inline void fn_place(Struct_80021F3C* o, RwMatrixTag* m) {
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// Where the object's frame is
static inline const RwMatrixTag& fn_matrix(const Struct_80021F3C* o) {
    return o->unk6C->unk10;
}

// Whether the collision part has flag set
static inline bool fn_hasFlag(const Struct_80009DAC* c, int flag) {
    return (c->unk9C & flag) == flag;
}

// The speed left of v after a bounce that takes loss (0-1) of it
static inline float fn_bounceSpeed(float v, float loss) {
    return (1.0f - loss) * v;
}

// 0x8003DF34
void Struct_8003D0B4::fn_vt2C(float dt) {
    Struct_80031DC8::fn_vt2C(dt);
    if (fn_vt4C() == 1) {
        // Follows the parts of the object's animation that move it
        Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
        fn_80096AAC(&unk40, &m, 1);
        unk50 = m.pos;
        if (unk3C & 0x20) {
            // Takes the animation's last turn back out
            RtQuat q;
            fn_80096AAC(&q, &m, 1);
            fn_reciprocal(unk68);
            fn_multiply(&q, &unk68);
            Struct_80007C74 pos(m.pos);
            fn_80093DFC(&m, &q);
            m.pos.x = pos.x;
            m.pos.y = pos.y;
            m.pos.z = pos.z;
        } else if (!unk7C) {
            unk7C = true;
            unk68.imag.x = unk68.imag.y = unk68.imag.z = 0.0f;
            unk68.real = 1.0f;
        }
        Struct_80007C74 pos(m.pos);
        if (unk3C & 0x10) {
            Struct_8001DA18* anim = fn_anim(Struct_80023F8C::unk4);
            if (anim != 0 && (anim->Struct_8001BF64::unk2C & 1)) {
                // Takes the last root movement back out, and puts the new one in
                pos.x -= unk5C.x;
                pos.y -= unk5C.y;
                pos.z -= unk5C.z;
                anim->fn_8001C1EC();
                unk5C.x = anim->Struct_8001BF64::unk14.x;
                unk5C.y = anim->Struct_8001BF64::unk14.y;
                unk5C.z = anim->Struct_8001BF64::unk14.z;
                RwMatrixTag r = m;
                r.pos.x = 0.0f;
                r.pos.y = 0.0f;
                r.pos.z = 0.0f;
                fn_transformPoint(&unk5C, &unk5C, &r);
                pos.x += unk5C.x;
                pos.y += unk5C.y;
                pos.z += unk5C.z;
                unk7D = false;
            }
        } else if (!unk7D) {
            unk7D = true;
            unk5C.x = 0.0f;
            unk5C.y = 0.0f;
            unk5C.z = 0.0f;
        }
        if (unk3C & 0x20) {
            Struct_8001DA18* anim = fn_anim(Struct_80023F8C::unk4);
            if (anim != 0 && (anim->Struct_8001BF64::unk2C & 2)) {
                anim->fn_8001C1EC();
                Struct_800331EC_Matrix r;
                unk68.imag.x = anim->Struct_8001BF64::unk30;
                unk68.imag.y = anim->Struct_8001BF64::unk34;
                unk68.imag.z = anim->Struct_8001BF64::unk38;
                unk68.real = anim->Struct_8001BF64::unk3C;
                fn_80093DFC(&r, &unk68);
                m.pos.x = 0.0f;
                m.pos.y = 0.0f;
                m.pos.z = 0.0f;
                fn_800953D0(&m, &r);
            }
        }
        m.pos.x = pos.x;
        m.pos.y = pos.y;
        m.pos.z = pos.z;
        fn_place(Struct_80023F8C::unk4, &m);
    }
    Struct_80030D80* collision = Struct_80023F8C::unk4->unk2C;
    if (unk107 && unk104 && collision != 0 && fn_hasFlag(collision->unk14, 2)) {
        // Bounces off what it hit
        collision->unk14->unk9C &= ~2;
        float speed = sqrtf(unkD0.fn_lengthSq());
        Struct_80007C74 n = collision->unk14->unk18;
        float s = fn_bounceSpeed(speed - unk100, unkFC);
        float length = fn_normalize(n);
        if (length == 0.0f || s < 0.0f) {
            unkE8 = 0.0f;
            unk106 = false;
            unk104 = false;
            unkD0.x = unkD0.y = unkD0.z = 0.0f;
            unkF0.x = unkF0.y = unkF0.z = 0.0f;
            unk107 = false;
            unk105 = false;
        } else {
            unkD0.x = n.x * s;
            unkD0.y = n.y * s;
            unkD0.z = n.z * s;
        }
    }
    if (unk106) {
        unk104 = true;
        unkD0.x = unkF0.x * dt + unkD0.x;
        unkD0.y = unkF0.y * dt + unkD0.y;
        unkD0.z = unkF0.z * dt + unkD0.z;
    }
    Struct_80007C74 v(unkD0);
    if (unk104 && unkE8 > 0.0f) {
        if (unkE8 <= dt) {
            unkE8 = 0.0f;
            unk104 = sqrtf(unkD0.fn_lengthSq()) > 0.0001f;
        } else {
            unkE8 = unkE8 - dt;
            v = unkDC;
            fn_blend(v, unkD0, unkE8 / unkEC);
        }
    }
    if (unk105) {
        // Spinning
        Struct_80007C74 spin(unk80);
        if (unk98 > 0.0f) {
            if (unk98 <= dt) {
                unk98 = 0.0f;
                unk105 = sqrtf(unk80.fn_lengthSq()) > 0.0001f;
            } else {
                unk98 = unk98 - dt;
                spin = unk8C;
                fn_blend(spin, unk80, unk98 / unk9C);
            }
        }
        spin *= dt;
        RwFrame* frame = Struct_80023F8C::unk4->unk6C;
        Struct_80031DC8_Matrix m;
        fn_copyMatrix(m, frame->unk10);
        Struct_80007C74 pos(m.pos);
        m.pos.x = 0.0f;
        m.pos.y = 0.0f;
        m.pos.z = 0.0f;
        if (fabsf(spin.x) > 1e-6f) {
            fn_turnX(m, spin.x);
        }
        if (fabsf(spin.y) > 1e-6f) {
            fn_turnY(m, spin.y);
        }
        if (fabsf(spin.z) > 1e-6f) {
            fn_turnZ(m, spin.z);
        }
        if (unk104) {
            pos.x += v.x * dt;
            pos.y += v.y * dt;
            pos.z += v.z * dt;
        }
        m.pos.x = pos.x;
        m.pos.y = pos.y;
        m.pos.z = pos.z;
        // Straightens its axes up now and then
        unkA0 += dt;
        if (unkA0 > 5.0f) {
            unkA0 = 0.0f;
            Struct_80007C74 scale;
            fn_80094F10(&m, &scale);
            fn_80094B58((Struct_80007BC8*)&m, 0);
            Struct_80007C74 at(m.at);
            Struct_80007C74 up(m.up);
            fn_normalize(at);
            fn_normalize(up);
            Struct_80007C74 right(up.y * at.z - up.z * at.y, up.z * at.x - up.x * at.z,
                                  up.x * at.y - up.y * at.x);
            m.right.x = right.x;
            m.right.y = right.y;
            m.right.z = right.z;
            m.up.x = at.y * right.z - at.z * right.y;
            m.up.y = at.z * right.x - at.x * right.z;
            m.up.z = at.x * right.y - at.y * right.x;
            m.at.x = at.x;
            m.at.y = at.y;
            m.at.z = at.z;
            // Puts the scales back
            m.right.x *= scale.x;
            m.right.y *= scale.x;
            m.right.z *= scale.x;
            m.up.x *= scale.y;
            m.up.y *= scale.y;
            m.up.z *= scale.y;
            m.at.x *= scale.z;
            m.at.y *= scale.z;
            m.at.z *= scale.z;
        }
        if (collision != 0) {
            collision->fn_80030BD8(&m, true, !unk104);
        } else {
            fn_place(Struct_80023F8C::unk4, &m);
        }
    } else if (unk108 || unk109) {
        // Turning
        RtQuat q;
        const RtQuat* from = &unkA4;
        const RtQuat* to = &unkB4;
        unkC4 = unkC4 + dt;
        if (unkC4 < unkC8) {
            float ease = unkCC;
            float t = unkC4 / unkC8;
            if (ease > 0.01f) {
                float c = cos(3.1415927f * t);
                t = ease * ((-0.5f * c + 0.5f) - t) + t;
            }
            fn_800973CC(&q, from, to, t);
        } else {
            unk108 = false;
            unk109 = false;
            fn_8006CA64("DONE");
            q.imag.x = to->imag.x;
            q.imag.y = to->imag.y;
            q.imag.z = to->imag.z;
            q.real = to->real;
        }
        Struct_800331EC_Matrix m;
        fn_80093DFC(&m, &q);
        RwFrame* frame = Struct_80023F8C::unk4->unk6C;
        float px = frame->unk10.pos.x;
        float py = frame->unk10.pos.y;
        float pz = frame->unk10.pos.z;
        if (unk104) {
            px = v.x * dt + px;
            py = v.y * dt + py;
            pz = v.z * dt + pz;
        }
        m.pos.x = px;
        m.pos.y = py;
        m.pos.z = pz;
        if (collision != 0) {
            collision->fn_80030BD8(&m, true, !unk104);
        } else {
            fn_place(Struct_80023F8C::unk4, &m);
        }
    } else if (unk104) {
        // Moving
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        float dx = v.x * dt;
        float dy = v.y * dt;
        float dz = v.z * dt;
        Struct_80031DC8_Matrix m;
        fn_copyMatrix(m, fn_matrix(o));
        m.pos.x += dx;
        m.pos.y += dy;
        m.pos.z += dz;
        if (o->unk2C != 0) {
            o->unk2C->fn_80030BD8(&m, false, false);
        } else {
            fn_place(o, &m);
        }
    }
}

// The scripts' functions (on objects with this part)

// p as the movement part it is
static inline Struct_80031DC8* fn_part(Struct_8003D0B4* p) {
    return p;
}

// Whether o has this part
static inline bool fn_hasPart(Struct_80021F3C* o) {
    if (o != 0 && o->unk28 != 0) {
        return o->unk28->fn_vt4C() == 1;
    }
    return false;
}

// 0x8003F358
// IMoveSetSpin(spin = 0, time = 0)
int fn_8003F358(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 spin;
        spin.x = 0.0f;
        spin.y = 0.0f;
        spin.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
            spin = *v;
        }
        float time = a_thread->ParamFloat(1, 0.0f);
        static_cast<Struct_8003D0B4*>(o->unk28)->fn_vt84(time, &spin);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F50C
// IMoveSetVelocity(v = 0, time = 0)
int fn_8003F50C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 velocity;
        velocity.x = 0.0f;
        velocity.y = 0.0f;
        velocity.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
            velocity = *v;
        }
        float time = a_thread->ParamFloat(1, 0.0f);
        static_cast<Struct_8003D0B4*>(o->unk28)->fn_vt90(time, &velocity);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F6C0
// IMoveApplyImpulse(v = 0)
int fn_8003F6C0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 impulse;
        impulse.x = 0.0f;
        impulse.y = 0.0f;
        impulse.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
            impulse = *v;
        }
        static_cast<Struct_8003D0B4*>(o->unk28)->fn_vt94(&impulse);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F808
// IMoveSetAcceleration(a = 0)
int fn_8003F808(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 accel;
        accel.x = 0.0f;
        accel.y = 0.0f;
        accel.z = 0.0f;
        if (a_thread->GetNumParams() != 0) {
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
            accel = *v;
        }
        static_cast<Struct_8003D0B4*>(o->unk28)->fn_vt98(&accel);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003F950
// IMoveThrow(target, time = 1): throws it to land on target after time
int fn_8003F950(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8003D0B4* physical = static_cast<Struct_8003D0B4*>(o->unk28);
        Struct_80031DC8* part;
        if (physical != 0 && (part = fn_part(physical))->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(part);
            GM_CHECK_NUM_PARAMS(2);
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
            float time = a_thread->ParamFloat(1, 1.0f);
            p->fn_8003D610(time, target);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x8003FA78
// IMoveSetBounce(on = 1, bounce = 0.1)
int fn_8003FA78(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8003D0B4* physical = static_cast<Struct_8003D0B4*>(o->unk28);
        Struct_80031DC8* part;
        if (physical != 0 && (part = fn_part(physical))->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(part);
            int on = a_thread->ParamInt(0, 1);
            float bounce = a_thread->ParamFloat(1, 0.1f);
            p->fn_vt9C(bounce, on != 0);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x8003FBC4
// IMoveLookAt(target, time = 0, ease = 0, minPitch = -90, maxPitch = 90): turns it to look at target,
// returning its handle (signalled DONE when it's done) if it takes time
int fn_8003FBC4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8003D0B4* physical = static_cast<Struct_8003D0B4*>(o->unk28);
        Struct_80031DC8* part;
        if (physical != 0 && (part = fn_part(physical))->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(part);
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
            float time = a_thread->ParamFloat(1, 0.0f);
            float ease = a_thread->ParamFloat(2, 0.0f);
            float minPitch = a_thread->ParamFloat(3, -90.0f);
            float maxPitch = a_thread->ParamFloat(4, 90.0f);
            p->fn_vtA0(time, ease, 0.017453292f * minPitch, 0.017453292f * maxPitch, target);
            if (time >= 0.01f) {
                a_thread->PushUser(part->fn_8006CA14());
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x8003FE5C
// IMoveSetRotate(angles, time = 0, ease = 0): turns it to a rotation, returning its handle if it
// takes time
int fn_8003FE5C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8003D0B4* physical = static_cast<Struct_8003D0B4*>(o->unk28);
        Struct_80031DC8* part;
        if (physical != 0 && (part = fn_part(physical))->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(part);
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, angles, 0);
            float time = a_thread->ParamFloat(1, 0.0f);
            float ease = a_thread->ParamFloat(2, 0.0f);
            p->fn_vt88(time, ease, angles);
            if (time >= 0.01f) {
                a_thread->PushUser(part->fn_8006CA14());
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393B70[] = {
    {"IMoveSetSpin", fn_8003F358},
    {"IMoveSetVelocity", fn_8003F50C},
    {"IMoveApplyImpulse", fn_8003F6C0},
    {"IMoveSetAcceleration", fn_8003F808},
    {"IMoveThrow", fn_8003F950},
    {"IMoveSetBounce", fn_8003FA78},
    {"IMoveLookAt", fn_8003FBC4},
    {"IMoveSetRotate", fn_8003FE5C},
};

// 0x80040040
void fn_80040040(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393B70, 8);
}

// A row of a matrix turned about y and about z
static inline void fn_turnAboutY(RwV3d& v, float s, float c) {
    float x = v.x;
    v.x = v.x * c + v.z * s;
    v.z = x * -s + v.z * c;
}

static inline void fn_turnAboutZ(RwV3d& v, float s, float c) {
    float x = v.x;
    v.x = v.x * c + v.y * -s;
    v.y = x * s + v.y * c;
}

// 0x8004006C
void fn_8004006C(float x, float y, float z, RtQuat* q) {
    Struct_800331EC_Matrix m;
    fn_identity(&m);
    // Turned about x, then y, then z
    float s = sin(x);
    double c = cos(x);
    m.up.y = c;
    m.up.z = s;
    m.at.z = c;
    m.at.y = -s;
    s = sin(y);
    c = cos(y);
    fn_turnAboutY(m.right, s, c);
    fn_turnAboutY(m.up, s, c);
    fn_turnAboutY(m.at, s, c);
    fn_turnAboutY(m.pos, s, c);
    s = sin(z);
    c = cos(z);
    fn_turnAboutZ(m.right, s, c);
    fn_turnAboutZ(m.up, s, c);
    fn_turnAboutZ(m.at, s, c);
    fn_turnAboutZ(m.pos, s, c);
    fn_80096AAC(q, &m, 0);
}
