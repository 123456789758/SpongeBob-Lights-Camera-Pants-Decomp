// The file name is made up (the original's isn't known).
// An object's physical movement part: it spins the object, moves it with a velocity (blending into
// new ones) and an acceleration, bounces it off what its collision hits, follows its animation's
// root motion, and turns it to a rotation or to look at a point over time. Then the scripts'
// functions for it (IMoveSetSpin, IMoveThrow, IMoveLookAt and the rest). The names are made up.
// NON-MATCHING: fn_8004006C (constant folding), fn_vt90, and register allocation in fn_vtA0, fn_8003D610, fn_vt2C and the script functions (about 94% overall).
#include "engine/unk_8003CA18.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_80030B20.h"
#include "engine/unk_80009DAC.h"
#include "engine/unk_80007BC8.h"
#include "engine/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

extern gmType GM_VECTOR3;

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}
// Inverts m; orthonormalises m (giving its axes' scales); the scales of m's axes; m rotated by r
void fn_80094788(Struct_80007BC8* m);
void fn_80094B58(Struct_80007BC8* m, Struct_80007C74* scale);
void fn_80094F10(const RwMatrix* m, Struct_80007C74* scale);
void fn_800953D0(RwMatrix* m, const RwMatrix* r);

// m as the identity
static inline void fn_identity(RwMatrix& m) {
    m.unk0.x = 1.0f;
    m.unk10.x = 0.0f;
    m.unk20.x = 0.0f;
    m.unk30.x = 0.0f;
    m.unk0.y = 0.0f;
    m.unk10.y = 1.0f;
    m.unk20.y = 0.0f;
    m.unk30.y = 0.0f;
    m.unk0.z = 0.0f;
    m.unk10.z = 0.0f;
    m.unk20.z = 1.0f;
    m.unk30.z = 0.0f;
    m.unkC = 0;
    m.unk1C = 0;
    m.unk2C = 0;
    m.unk3C = 0;
}

static inline float fn_lengthSq(const RwV3d& v) {
    return v.z * v.z + v.x * v.x + v.y * v.y;
}

// What the object's data gives the part
struct Struct_8003CB24_Data {
    int unk0;
    // Whether its spin is random (up to the one given), and whether it starts turned randomly
    bool unk4;
    bool unk5;
    unsigned char unk6;
    float unk8;
    float unkC;
    Struct_80007C74 unk10;
    Struct_80007C74 unk1C;
    Struct_80007C74 unk28;
    Struct_8003272C unk34;
};

Struct_80031DC8* fn_8003CB24(Struct_80021F3C* o, Struct_80024768* data) {
    // NON-MATCHING: float register allocation
    Struct_8003D0B4* p = new (fn_800959F4(sizeof(Struct_8003D0B4), 0)) Struct_8003D0B4;
    p->fn_vt10(o);
    if (data != 0) {
        const Struct_8003CB24_Data* d = reinterpret_cast<const Struct_8003CB24_Data*>(data);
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

void Struct_8003D0B4::fn_vt0C() {
    Struct_80031DC8::fn_vt0C();
}

void Struct_8003D0B4::fn_vt84(float time, const Struct_80007C74* spin) {
    // NON-MATCHING: instruction order; float register allocation
    unk108 = false;
    unk109 = false;
    unkA0 = 0.0f;
    if (time < 0.01f) {
        float length = sqrtf(spin->x * spin->x + spin->y * spin->y + spin->z * spin->z);
        unk105 = length > 0.0001f;
        unk80.x = spin->x * 0.017453292f;
        unk80.y = spin->y * 0.017453292f;
        unk80.z = spin->z * 0.017453292f;
        unk98 = 0.0f;
    } else {
        if (unk105 && unk98 > 0.0f) {
            float t = unk98 / unk9C;
            unk8C.x = t * (unk8C.x - unk80.x) + unk80.x;
            unk8C.y = t * (unk8C.y - unk80.y) + unk80.y;
            unk8C.z = t * (unk8C.z - unk80.z) + unk80.z;
        } else {
            unk8C = unk80;
        }
        unk105 = true;
        unk80.x = spin->x * 0.017453292f;
        unk80.y = spin->y * 0.017453292f;
        unk80.z = spin->z * 0.017453292f;
        unk98 = time;
        unk9C = time;
    }
}

void Struct_8003D0B4::fn_vt88(float time, float ease, const Struct_80007C74* angles) {
    const float k = 0.017453292f;
    unk108 = false;
    unk105 = false;
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    if (time < 0.01f) {
        unk109 = false;
        RtQuat q;
        fn_8004006C(k * angles->x, k * angles->y, k * angles->z, &q);
        Struct_80007C74 pos(m.unk30);
        fn_80093DFC(&m, &q);
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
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

void Struct_8003D0B4::fn_vt90(float time, const Struct_80007C74* v) {
    // NON-MATCHING: float loads and stores; float register allocation (3 fewer instructions than the original)
    if (time < 0.01f) {
        unk104 = v->fn_lengthSq() > 0.01f;
        unkD0 = *v;
        unkE8 = 0.0f;
        return;
    }
    if (unkE8 > 0.0f) {
        float t = unkE8 / unkEC;
        unkDC.x = t * (unkDC.x - unkD0.x) + unkD0.x;
        unkDC.y = t * (unkDC.y - unkD0.y) + unkD0.y;
        unkDC.z = t * (unkDC.z - unkD0.z) + unkD0.z;
    } else {
        unkDC = unkD0;
    }
    unk104 = true;
    unkD0 = *v;
    unkEC = time;
    unkE8 = time;
}

void Struct_8003D0B4::fn_vt94(const Struct_80007C74* v) {
    unkD0.x += v->x;
    unkD0.y += v->y;
    unkD0.z += v->z;
    unk104 = unkD0.fn_lengthSq() > 0.01f;
}

// v made one unit long (zero stays zero); gives its old length
static inline float fn_normalize(Struct_80007C74& v) {
    float length = sqrtf(v.fn_lengthSq());
    if (0.0f == length) {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
    } else {
        float inv = 1.0f / length;
        v.x = v.x * inv;
        v.y = v.y * inv;
        v.z = v.z * inv;
    }
    return length;
}

void Struct_8003D0B4::fn_8003D610(float time, const Struct_80007C74* target) {
    // NON-MATCHING: multiply-adds fused differently, float arithmetic; register allocation (integer and float), stack layout (3 fewer instructions than the original)
    RwMatrix* ltm = RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
    Struct_80007C74 g(unkF0);
    float dz = target->z - ltm->unk30.z;
    float glen = fn_normalize(g);
    float dy = target->y - ltm->unk30.y;
    float dx = target->x - ltm->unk30.x;
    // Across, and along the ground towards the target
    Struct_80007C74 c(g.y * dz - g.z * dy, g.z * dx - g.x * dz, g.x * dy - g.y * dx);
    fn_normalize(c);
    Struct_80007C74 h(c.y * g.z - c.z * g.y, c.z * g.x - c.x * g.z, c.x * g.y - c.y * g.x);
    float along = (h.z * dz + (h.x * dx + h.y * dy)) / time;
    float fall = -(time * ((0.5f * -glen) * time) - -(g.z * dz + (g.x * dx + g.y * dy))) / time;
    Struct_80007C74 v = g * -fall + h * along;
    fn_vt90(0.0f, &v);
}

void Struct_8003D0B4::fn_vt98(const Struct_80007C74* a) {
    unkF0 = *a;
    unk106 = unkF0.fn_lengthSq() > 0.01f;
}

void Struct_8003D0B4::fn_vt9C(float bounce, bool on) {
    unk107 = on;
    unkFC = bounce;
}

// v moved by m into out
template <class Out, class In>
static inline void fn_transformPoint(Out* out, const In* v, const RwMatrix* m) {
    float x = v->x;
    float y = v->y;
    float z = v->z;
    out->x = m->unk30.x + (x * m->unk0.x + y * m->unk10.x + z * m->unk20.x);
    out->y = m->unk30.y + (x * m->unk0.y + y * m->unk10.y + z * m->unk20.y);
    out->z = m->unk30.z + (x * m->unk0.z + y * m->unk10.z + z * m->unk20.z);
}

void Struct_8003D0B4::fn_vtA0(float time, float ease, float minPitch, float maxPitch,
                              const Struct_80007C74* target) {
    // NON-MATCHING: float loads and stores, loads and stores; register allocation (integer and float), stack layout (4 fewer instructions than the original)
    unk105 = false;
    unk109 = false;
    RwFrame* frame = Struct_80023F8C::unk4->unk6C;
    RwMatrix* local = &frame->unk10;
    // The target in the frame's parent's space (m holds the parent's matrix first)
    Struct_80031DC8_Matrix m;
    if ((RwFrame*)frame->unk0[1] != 0) {
        fn_copyMatrix(m, *RwFrameGetLTM((RwFrame*)frame->unk0[1]));
        fn_80094788((Struct_80007BC8*)&m);
    } else {
        fn_identity(m);
    }
    RwV3d p;
    fn_transformPoint(&p, target, &m);
    float dz = local->unk30.z - p.z;
    float dx = local->unk30.x - p.x;
    float h = sqrtf(dz * dz + dx * dx);
    float pitch = atan2(local->unk30.y - p.y, h);
    float yaw = atan2(dz, dx);
    m.unk0.x = 1.0f;
    m.unk10.x = 0.0f;
    m.unk20.x = 0.0f;
    m.unk0.y = 0.0f;
    m.unk10.y = 1.0f;
    m.unk20.y = 0.0f;
    m.unk0.z = 0.0f;
    m.unk10.z = 0.0f;
    m.unk20.z = 1.0f;
    m.unkC = 0;
    m.unk1C = 0;
    m.unk2C = 0;
    m.unk3C = 0;
    m.unk30 = local->unk30;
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
static inline void fn_multiply(RtQuat& q, const RtQuat& a) {
    float x = q.real * a.imag.x + q.imag.x * a.real + q.imag.y * a.imag.z - q.imag.z * a.imag.y;
    float y = q.real * a.imag.y - q.imag.x * a.imag.z + q.imag.y * a.real + q.imag.z * a.imag.x;
    float z = q.real * a.imag.z + q.imag.x * a.imag.y - q.imag.y * a.imag.x + q.imag.z * a.real;
    float w = q.real * a.real - q.imag.x * a.imag.x - q.imag.y * a.imag.y - q.imag.z * a.imag.z;
    q.imag.x = x;
    q.imag.y = y;
    q.imag.z = z;
    q.real = w;
}


void Struct_8003D0B4::fn_vt2C(float dt) {
    // NON-MATCHING: float loads and stores, register moves, loads and stores; register allocation (integer and float), stack layout (5 more instructions than the original)
    Struct_80031DC8::fn_vt2C(dt);
    if (fn_vt4C() == 1) {
        // Follows the parts of the object's animation that move it
        Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
        fn_80096AAC(&unk40, &m, 1);
        unk50 = m.unk30;
        if (unk3C & 0x20) {
            // Takes the animation's last turn back out
            RtQuat q;
            fn_80096AAC(&q, &m, 1);
            fn_reciprocal(unk68);
            fn_multiply(q, unk68);
            Struct_80007C74 pos(m.unk30);
            fn_80093DFC(&m, &q);
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unk30.z = pos.z;
        } else if (!unk7C) {
            unk7C = true;
            unk68.imag.x = unk68.imag.y = unk68.imag.z = 0.0f;
            unk68.real = 1.0f;
        }
        Struct_80007C74 pos(m.unk30);
        if (unk3C & 0x10) {
            Struct_8001DA18* anim = fn_anim(Struct_80023F8C::unk4);
            if (anim != 0 && (anim->Struct_8001BF64::unk2C & 1)) {
                // Takes the last root movement back out, and puts the new one in
                pos.x -= unk5C.x;
                pos.y -= unk5C.y;
                pos.z -= unk5C.z;
                anim->fn_8001C1EC();
                unk5C.x = anim->Struct_8001BF64::unk14;
                unk5C.y = anim->Struct_8001BF64::unk18;
                unk5C.z = anim->Struct_8001BF64::unk1C;
                RwMatrix r = m;
                r.unk30.x = 0.0f;
                r.unk30.y = 0.0f;
                r.unk30.z = 0.0f;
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
                Struct_80031DC8_Matrix r;
                r.unkC = 0;
                unk68.imag.x = anim->Struct_8001BF64::unk30;
                unk68.imag.y = anim->Struct_8001BF64::unk34;
                unk68.imag.z = anim->Struct_8001BF64::unk38;
                unk68.real = anim->Struct_8001BF64::unk3C;
                fn_80093DFC(&r, &unk68);
                m.unk30.x = 0.0f;
                m.unk30.y = 0.0f;
                m.unk30.z = 0.0f;
                fn_800953D0(&m, &r);
            }
        }
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
    }
    Struct_80030D80* collision = Struct_80023F8C::unk4->unk2C;
    if (unk107 && unk104 && collision != 0 && (collision->unk14->unk9C & 2) == 2) {
        // Bounces off what it hit
        collision->unk14->unk9C &= ~2;
        float speed = sqrtf(unkD0.fn_lengthSq());
        float s = (1.0f - unkFC) * (speed - unk100);
        Struct_80007C74 n = collision->unk14->unk18;
        float length = sqrtf(n.fn_lengthSq());
        if (0.0f == length) {
            n.x = 0.0f;
            n.y = 0.0f;
            n.z = 0.0f;
        } else {
            float inv = 1.0f / length;
            n.x = n.x * inv;
            n.y = n.y * inv;
            n.z = n.z * inv;
        }
        if (0.0f == length || s < 0.0f) {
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
            float t = unkE8 / unkEC;
            v.x = t * (unkDC.x - unkD0.x) + unkD0.x;
            v.y = t * (unkDC.y - unkD0.y) + unkD0.y;
            v.z = t * (unkDC.z - unkD0.z) + unkD0.z;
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
                float t = unk98 / unk9C;
                spin.x = t * (unk8C.x - unk80.x) + unk80.x;
                spin.y = t * (unk8C.y - unk80.y) + unk80.y;
                spin.z = t * (unk8C.z - unk80.z) + unk80.z;
            }
        }
        float ax = spin.x * dt;
        float ay = spin.y * dt;
        float az = spin.z * dt;
        RwFrame* frame = Struct_80023F8C::unk4->unk6C;
        Struct_80031DC8_Matrix m;
        fn_copyMatrix(m, frame->unk10);
        float px = frame->unk10.unk30.x;
        float py = frame->unk10.unk30.y;
        float pz = frame->unk10.unk30.z;
        m.unk30.x = m.unk30.y = m.unk30.z = 0.0f;
        if (fabsf(ax) > 1e-6f) {
            fn_turnX(m, ax);
        }
        if (fabsf(ay) > 1e-6f) {
            fn_turnY(m, ay);
        }
        if (fabsf(az) > 1e-6f) {
            fn_turnZ(m, az);
        }
        if (unk104) {
            px = v.x * dt + px;
            py = v.y * dt + py;
            pz = v.z * dt + pz;
        }
        m.unk30.x = px;
        m.unk30.y = py;
        m.unk30.z = pz;
        // Straightens its axes up now and then
        unkA0 += dt;
        if (unkA0 > 5.0f) {
            unkA0 = 0.0f;
            Struct_80007C74 scale;
            fn_80094F10(&m, &scale);
            fn_80094B58((Struct_80007BC8*)&m, 0);
            Struct_80007C74 at(m.unk20);
            Struct_80007C74 up(m.unk10);
            fn_normalize(at);
            fn_normalize(up);
            float rz = up.x * at.y - up.y * at.x;
            float ry = up.z * at.x - up.x * at.z;
            float rx = up.y * at.z - up.z * at.y;
            m.unk0.x = rx;
            m.unk0.y = ry;
            m.unk0.z = rz;
            m.unk10.x = at.y * rz - at.z * ry;
            m.unk10.y = at.z * rx - at.x * rz;
            m.unk10.z = at.x * ry - at.y * rx;
            m.unk20.x = at.x;
            m.unk20.y = at.y;
            m.unk20.z = at.z;
            // Puts the scales back
            m.unk0.x *= scale.x;
            m.unk0.y *= scale.x;
            m.unk0.z *= scale.x;
            m.unk10.x *= scale.y;
            m.unk10.y *= scale.y;
            m.unk10.z *= scale.y;
            m.unk20.x *= scale.z;
            m.unk20.y *= scale.z;
            m.unk20.z *= scale.z;
        }
        if (collision != 0) {
            collision->fn_80030BD8(&m, true, !unk104);
        } else {
            m.unkC &= ~0x20000;
            RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
        }
    } else if (unk108 || unk109) {
        // Turning
        RtQuat q;
        const RtQuat* from = &unkA4;
        const RtQuat* to = &unkB4;
        unkC4 = unkC4 + dt;
        if (unkC4 < unkC8) {
            float t = unkC4 / unkC8;
            float ease = unkCC;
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
        Struct_80031DC8_Matrix m;
        m.unkC = 0;
        fn_80093DFC(&m, &q);
        RwFrame* frame = Struct_80023F8C::unk4->unk6C;
        float px = frame->unk10.unk30.x;
        float py = frame->unk10.unk30.y;
        float pz = frame->unk10.unk30.z;
        if (unk104) {
            px = v.x * dt + px;
            py = v.y * dt + py;
            pz = v.z * dt + pz;
        }
        m.unk30.x = px;
        m.unk30.y = py;
        m.unk30.z = pz;
        if (collision != 0) {
            collision->fn_80030BD8(&m, true, !unk104);
        } else {
            m.unkC &= ~0x20000;
            RwFrameTransform(Struct_80023F8C::unk4->unk6C, &m, 0);
        }
    } else if (unk104) {
        // Moving
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        float dx = v.x * dt;
        float dy = v.y * dt;
        float dz = v.z * dt;
        Struct_80031DC8_Matrix m;
        fn_copyMatrix(m, o->unk6C->unk10);
        m.unk30.x = o->unk6C->unk10.unk30.x + dx;
        m.unk30.y = o->unk6C->unk10.unk30.y + dy;
        m.unk30.z = o->unk6C->unk10.unk30.z + dz;
        if (o->unk2C != 0) {
            o->unk2C->fn_80030BD8(&m, false, false);
        } else {
            m.unkC &= ~0x20000;
            RwFrameTransform(o->unk6C, &m, 0);
        }
    }
}

// The scripts' functions (on objects with this part)

// Whether o has this part
static inline bool fn_hasPart(Struct_80021F3C* o) {
    if (o->unk28 == 0) {
        return false;
    }
    return o->unk28->fn_vt4C() == 1;
}

// IMoveSetSpin(spin = 0, time = 0)
int fn_8003F358(gmThread* a_thread) {
    // NON-MATCHING: branch layout; stack layout (1 fewer instruction than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 spin;
        spin.x = spin.y = spin.z = 0.0f;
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

// IMoveSetVelocity(v = 0, time = 0)
int fn_8003F50C(gmThread* a_thread) {
    // NON-MATCHING: branch layout; stack layout (1 fewer instruction than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 velocity;
        velocity.x = velocity.y = velocity.z = 0.0f;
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

// IMoveApplyImpulse(v = 0)
int fn_8003F6C0(gmThread* a_thread) {
    // NON-MATCHING: branch layout; stack layout (1 fewer instruction than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 impulse;
        impulse.x = impulse.y = impulse.z = 0.0f;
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

// IMoveSetAcceleration(a = 0)
int fn_8003F808(gmThread* a_thread) {
    // NON-MATCHING: branch layout; stack layout (1 fewer instruction than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_hasPart(o)) {
        Struct_80007C74 accel;
        accel.x = accel.y = accel.z = 0.0f;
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

// IMoveThrow(target, time = 1): throws it to land on target after time
int fn_8003F950(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores; register allocation (1 fewer instruction than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (o->unk28 != 0 && o->unk28->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(o->unk28);
            GM_CHECK_NUM_PARAMS(2);
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
            float time = a_thread->ParamFloat(1, 1.0f);
            p->fn_8003D610(time, target);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// IMoveSetBounce(on = 1, bounce = 0.1)
int fn_8003FA78(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores; register allocation (1 fewer instruction than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (o->unk28 != 0 && o->unk28->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(o->unk28);
            int on = a_thread->ParamInt(0, 1);
            float bounce = a_thread->ParamFloat(1, 0.1f);
            p->fn_vt9C(bounce, on != 0);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// IMoveLookAt(target, time = 0, ease = 0, minPitch = -90, maxPitch = 90): turns it to look at target,
// returning its handle (signalled DONE when it's done) if it takes time
int fn_8003FBC4(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores; register allocation
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (o->unk28 != 0 && o->unk28->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(o->unk28);
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
            float time = a_thread->ParamFloat(1, 0.0f);
            float ease = a_thread->ParamFloat(2, 0.0f);
            float minPitch = a_thread->ParamFloat(3, -90.0f);
            float maxPitch = a_thread->ParamFloat(4, 90.0f);
            p->fn_vtA0(time, ease, 0.017453292f * minPitch, 0.017453292f * maxPitch, target);
            if (time >= 0.01f) {
                a_thread->PushUser(p->fn_8006CA14());
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// IMoveSetRotate(angles, time = 0, ease = 0): turns it to a rotation, returning its handle if it
// takes time
int fn_8003FE5C(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores; register allocation
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (o->unk28 != 0 && o->unk28->fn_vt4C() == 1) {
            Struct_8003D0B4* p = static_cast<Struct_8003D0B4*>(o->unk28);
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, angles, 0);
            float time = a_thread->ParamFloat(1, 0.0f);
            float ease = a_thread->ParamFloat(2, 0.0f);
            p->fn_vt88(time, ease, angles);
            if (time >= 0.01f) {
                a_thread->PushUser(p->fn_8006CA14());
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

void fn_80040040(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393B70, 8);
}

// v turned about x, y and z (by an angle with sine s and cosine c)
static inline void fn_turnAboutX(RwV3d& v, float s, float c) {
    float a = v.y;
    v.y = a * c + v.z * -s;
    v.z = a * s + v.z * c;
}

static inline void fn_turnAboutY(RwV3d& v, float s, float c) {
    float a = v.x;
    v.x = a * c + v.z * s;
    v.z = a * -s + v.z * c;
}

static inline void fn_turnAboutZ(RwV3d& v, float s, float c) {
    float a = v.x;
    v.x = a * c + v.y * -s;
    v.y = a * s + v.y * c;
}

void fn_8004006C(float x, float y, float z, RtQuat* q) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, loads and stores, float arithmetic; float register allocation, stack layout (27 more instructions than the original)
    Struct_80031DC8_Matrix m;
    fn_identity(m);
    // Turned about x, then y, then z
    float s = sin(x);
    float c = cos(x);
    fn_turnAboutX(m.unk0, s, c);
    fn_turnAboutX(m.unk10, s, c);
    fn_turnAboutX(m.unk20, s, c);
    fn_turnAboutX(m.unk30, s, c);
    s = sin(y);
    c = cos(y);
    fn_turnAboutY(m.unk0, s, c);
    fn_turnAboutY(m.unk10, s, c);
    fn_turnAboutY(m.unk20, s, c);
    fn_turnAboutY(m.unk30, s, c);
    s = sin(z);
    c = cos(z);
    fn_turnAboutZ(m.unk0, s, c);
    fn_turnAboutZ(m.unk10, s, c);
    fn_turnAboutZ(m.unk20, s, c);
    fn_turnAboutZ(m.unk30, s, c);
    fn_80096AAC(q, &m, 0);
}
