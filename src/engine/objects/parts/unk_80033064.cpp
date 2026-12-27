// The file name is made up (the original's isn't known).
// The biped movement part: an object walking to a target (a point, a waypoint, a point near or in
// front of something), speeding up, braking and turning, finding its way along the waypoints, pushed
// by impulses and gravity, and tinted by the floor it stands on. Then the scripts' functions for it
// (IMoveBiPedSetTarget and the rest). The names are made up.
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/math/unk_80093884.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/world/unk_8006E550.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include <stdlib.h>

// The scripts' type for objects
extern gmType lbl_804E6800;

inline Struct_80007C74::Struct_80007C74() {}

// What a biped's data gives it
struct Struct_80033064 {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ RwV3d unk20;
    /* 0x2C */ bool unk2C;
    /* 0x30 */ Struct_8003272C unk30;
    /* 0x3C */ int unk3C;
};

// 0x80033064
Struct_80031DC8* fn_80033064(Struct_80021F3C* o, Struct_80024768* data) {
    Struct_80033064* d = (Struct_80033064*)data;
    Struct_800331EC* p = (Struct_800331EC*)fn_800959F4(sizeof(Struct_800331EC), 0);
    new (p) Struct_800331EC;
    p->fn_vt10(o);
    if (d != 0) {
        p->fn_vt98(d->unk4);
        p->fn_vtA0(d->unk8);
        p->fn_vtA8(d->unkC);
        p->fn_vtB8(d->unk10);
        p->fn_vtC8(d->unk14);
        p->fn_vtD0(d->unk18);
        p->fn_vtD4(d->unk1C);
        p->fn_vtEC(&d->unk20);
        p->fn_vt7C(&d->unk30);
        p->unk1E9 = d->unk2C != 0;
        if (d->unk3C == 1) {
            p->fn_vt64(0x80);
        }
    }
    return p;
}

// 0x800331EC
Struct_800331EC::Struct_800331EC() {
    unk214 = -1;
    unk218 = -1;
    unk21C = false;
    unk220.unk10 = 0;
    unkCC = 0.0f;
    unkD0 = 0.0f;
    unkD4 = -1.0f;
    unkD8 = -1.0f;
    unkDC = 0.0f;
    unkE0 = -1.0f;
    unkE4 = -1.0f;
    unkE8 = -1.0f;
    unkC0.x = unkC0.y = unkC0.z = 0.0f;
    fn_identity(&unk80);
    fn_identity(&unkF0);
    unk130.x = unk130.y = unk130.z = 0.0f;
    unk13C = 1.0f;
    unk140 = 1.0f;
    unk150.x = unk150.y = unk150.z = 0.0f;
    unk15C.x = unk15C.y = unk15C.z = 0.0f;
    unk168 = true;
    unk170 = 1.0471976f;
    unk174 = 1.0f;
    unk178 = 1.0f;
    unk17C.x = unk17C.y = unk17C.z = 0.0f;
    unk188.x = unk188.y = unk188.z = 0.0f;
    unk194.x = unk194.y = unk194.z = 0.0f;
    unk1A0 = 1.0f;
    unk16C = 0;
    unk144 = 0;
    unk148 = fn_randRange(0.0f, 5.0f);
    unk14C = false;
    unk1A8 = false;
    unk1A4 = 0.94f;
    unk1AC.x = unk1AC.y = unk1AC.z = 0.0f;
    unk1B8 = false;
    unk1B9 = false;
    unk1BA = false;
    unk1BC.x = unk1BC.y = unk1BC.z = 0.0f;
    unk1C8 = 5.0f;
    unk1CC = 0.5f;
    unk1D0.x = unk1D0.y = unk1D0.z = 0.0f;
    unk1DC.x = -1.0f;
    unk1DC.y = unk1DC.z = 0.0f;
    unk1BB = false;
    unk1E8 = true;
    unk1E9 = false;
    unk20C = 0.0f;
    unk1EC = Struct_80033CF0(1.0f, 1.0f, 1.0f, 1.0f);
    unk1FC = Struct_80033CF0(1.0f, 1.0f, 1.0f, 1.0f);
    unk210[0] = 0xFF;
    unk210[1] = 0xFF;
    unk210[2] = 0xFF;
    unk210[3] = 0xFF;
}

// The world's waypoints
static inline Struct_80062440* fn_waypoints(Struct_800331EC* p) {
    return p->Struct_80023F8C::unk4->unk50->unk5C;
}

inline void Struct_800331EC::fn_stopPath() {
    if (unk21C && unk220.unk10 == 0) {
        fn_waypoints(this)->fn_8006304C(&unk220);
    }
    if (unk220.unk10 != 0) {
        fn_waypoints(this)->fn_8006307C(&unk220);
        unk220.unk10 = 0;
    }
}

// 0x8003347C
void Struct_800331EC::fn_vt0C() {
    fn_stopPath();
    Struct_80031DC8::fn_vt0C();
}

// 0x80033500
Struct_80007C74 Struct_800331EC::fn_vt84() {
    if (fn_vt70(1)) {
        float x = unk80.pos.x;
        float y = unk80.pos.y;
        float z = unk80.pos.z;
        Struct_80007C74* r = fn_vt80();
        return Struct_80007C74(x + r->x, y + r->y, z + r->z);
    }
    return *fn_vt80();
}

// 0x800335F8
Struct_80007C74 Struct_800331EC::fn_vt88() {
    if (fn_vt70(1)) {
        return *fn_vt80();
    }
    float x = unk80.pos.x;
    float y = unk80.pos.y;
    float z = unk80.pos.z;
    Struct_80007C74* r = fn_vt80();
    return Struct_80007C74(r->x - x, r->y - y, r->z - z);
}

// 0x800336F0
void Struct_800331EC::fn_vt8C(const Struct_80007C74* target) {
    if (unk14C) {
        // Gives up on reaching it once it's further than it can turn around in
        RwMatrixTag* m = &(Struct_80023F8C::unk4->unk6C->unk10);
        Struct_80007C74 axis(m->at);
        float scale = sqrtf(axis.fn_lengthSq());
        float speed = unkCC * scale;
        float time = 6.2832f / (0.017453292f * unkDC);
        float limit = 1.5f * (speed * time / 3.14159f);
        Struct_80031DC8_Matrix self = unk80;
        Struct_80007C74 d(self.pos);
        d -= *target;
        float dist = sqrtf(d.fn_lengthSq());
        if (dist > limit) {
            unk14C = false;
        }
    }
    unkC0.x = target->x;
    unkC0.y = target->y;
    unkC0.z = target->z;
    if (unk3C & 0x80) {
        fn_800380A8(target);
    }
}

// 0x80033A30
void Struct_800331EC::fn_vt90(const Struct_80007C74* target) {
    if (fn_vt70(1)) {
        Struct_80007C74 r = *target - Struct_80007C74(unk80.pos);
        fn_vt8C(&r);
    } else {
        fn_vt8C(target);
    }
}

// Moves m by v along its own axes
static inline void fn_moveLocal(RwMatrixTag* m, const RwV3d* v) {
    m->pos.x = m->pos.x + (m->right.x * v->x + m->up.x * v->y + m->at.x * v->z);
    m->pos.y = m->pos.y + (m->right.y * v->x + m->up.y * v->y + m->at.y * v->z);
    m->pos.z = m->pos.z + (m->right.z * v->x + m->up.z * v->y + m->at.z * v->z);
}
static inline void fn_moveLocal(RwMatrixTag* m, const Struct_80007C74* v) {
    m->pos.x = m->pos.x + (m->right.x * v->x + m->up.x * v->y + m->at.x * v->z);
    m->pos.y = m->pos.y + (m->right.y * v->x + m->up.y * v->y + m->at.y * v->z);
    m->pos.z = m->pos.z + (m->right.z * v->x + m->up.z * v->y + m->at.z * v->z);
}

// 0x80033AE4
void Struct_800331EC::fn_vt128(const Struct_80007C74* impulse) {
    if (unk1E8) {
        unk1BC.x += impulse->x;
        unk1BC.y += impulse->y;
        unk1BC.z += impulse->z;
        Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
        m.pos.x = 0.0f;
        m.pos.y = 0.0f;
        m.pos.z = 0.0f;
        fn_moveLocal(&m, &unk1BC);
        unk150.y += unk1BC.y;
        unk1BC.y = 0.0f;
        fn_80094840(&m);
        fn_moveLocal(&m, &unk1BC);
    }
}

// The darker of a and b, part by part
static inline void fn_min(Struct_80033CF0& out, const Struct_80033CF0& a, const Struct_80033CF0& b) {
    out.r = a.r < b.r ? a.r : b.r;
    out.g = a.g < b.g ? a.g : b.g;
    out.b = a.b < b.b ? a.b : b.b;
}

// 0x80033CF0
void Struct_800331EC::fn_80033CF0(unsigned char* rgba) {
    // Eases towards the floor's tint
    Struct_80033CF0 d = unk1EC - unk1FC;
    d *= 0.1f;
    unk1FC += d;
    static Struct_80033CF0 lbl_803ABCC0(1.0f, 1.0f, 1.0f, 1.0f);
    static Struct_80033CF0 lbl_803ABCD0(0.3f, 0.3f, 0.3f, 1.0f);
    // A little brighter, up to white
    Struct_80033CF0 tint = unk1FC;
    tint += lbl_803ABCD0;
    fn_min(tint, lbl_803ABCC0, tint);
    rgba[0] = tint.r * unk210[0];
    rgba[1] = tint.g * unk210[1];
    rgba[2] = tint.b * unk210[2];
    rgba[3] = unk210[3];
}

// q multiplied by a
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

// v's length squared
static inline float fn_sumSq(const RwV3d& v) {
    float x = v.x * v.x;
    float y = v.y * v.y;
    float z = v.z * v.z;
    return x + y + z;
}

// 0x80033EB0
void Struct_800331EC::fn_vt2C(float dt) {
    Struct_80031DC8::fn_vt2C(dt);
    fn_80037388(dt);
    unk80 = Struct_80023F8C::unk4->unk6C->unk10;
    unk1BB = false;
    if (unk1B8) {
        // Moved by an impulse at once
        if (sqrtf(fn_sumSq(unk1AC)) > 0.001f) {
            unk1BB = true;
        }
        Struct_80007C74 v(unk80.pos);
        v += unk1AC;
        unk80.pos.x = v.x;
        unk80.pos.y = v.y;
        unk80.pos.z = v.z;
        unk1AC.x = 0.0f;
        unk1AC.y = 0.0f;
        unk1AC.z = 0.0f;
        unk1B8 = false;
        unk1BA = unk1B9;
        unk1B9 = false;
    }
    fn_80096AAC(&unk40, &unk80, 1);
    unk50 = unk80.pos;
    if (unk3C & 0x20) {
        // Takes off the turn its animation gave it
        RtQuat q;
        fn_80096AAC(&q, &unk80, 1);
        RtQuat* a = &unk68;
        float xx = a->imag.x * a->imag.x;
        float yy = a->imag.y * a->imag.y;
        float zz = a->imag.z * a->imag.z;
        float ww = a->real * a->real;
        float n = xx + yy + zz + ww;
        a->imag.x = -a->imag.x;
        a->imag.y = -a->imag.y;
        a->imag.z = -a->imag.z;
        float inv = 1.0f / n;
        a->imag.x *= inv;
        a->imag.y *= inv;
        a->imag.z *= inv;
        a->real *= inv;
        fn_multiply(&q, a);
        float px = unk80.pos.x;
        float py = unk80.pos.y;
        float pz = unk80.pos.z;
        fn_80093DFC(&unk80, &q);
        unk80.pos.x = px;
        unk80.pos.y = py;
        unk80.pos.z = pz;
    } else if (!unk7C) {
        unk7C = true;
        unk68.imag.x = unk68.imag.y = unk68.imag.z = 0.0f;
        unk68.real = 1.0f;
    }
    fn_80036360(dt);
    fn_800371E0(dt);
    unk38 &= ~0xC;
    int state = unk38;
    if (state == 0) {
        if (unkCC > 0.001f) {
            fn_80035774(dt);
            fn_80034FF4(dt);
        }
        fn_8003584C(dt);
    } else if (state & 1) {
        // Moving to the target
        if ((unk3C & 0x80) && unk21C) {
            if (unk220.unk10 == 0) {
                // Waits for its path
                fn_80035774(dt);
                fn_80034FF4(dt);
                fn_8003584C(dt);
                return;
            }
            unk21C = false;
            unk218 = 0;
        }
        unk38 |= 2;
        fn_80034748(dt);
        if (unk38 & 4) {
            if (unk38 & 8) {
                unk38 &= ~4;
                fn_800357AC(dt);
            } else {
                fn_80035774(dt);
            }
        } else if (unk3C & 8) {
            float top = unkD0 * unk174;
            if (unkCC > top) {
                fn_80035774(dt);
                if (unkCC < top) {
                    unkCC = top;
                }
            } else {
                fn_800357E4(dt);
            }
        } else if (unk3C & 2) {
            // Brakes once it's within its braking distance
            float brake = -1.0f;
            if (unkD8 > 0.0f) {
                Struct_80007C74 axis(Struct_80023F8C::unk4->unk6C->unk10.at);
                float speed = unk174 * (unkCC * sqrtf(axis.fn_lengthSq()));
                brake = 0.5f * speed * speed / unkD8;
            }
            Struct_80007C74 d(unkC0);
            d -= unk80.pos;
            if (fabsf(d.y) < 10.0f) {
                d.y = 0.0f;
            }
            if (brake < sqrtf(d.fn_lengthSq())) {
                fn_800357E4(dt);
            } else {
                fn_80035774(dt);
            }
        } else {
            fn_800357E4(dt);
        }
        fn_80034FF4(dt);
        fn_8003584C(dt);
        if (!(unk38 & 1)) {
            fn_8006CA64("DONE");
        }
    } else if (state & 2) {
        // Turning to the target
        fn_80035774(dt);
        if (unkCC > 0.001f) {
            fn_80034FF4(dt);
        }
        fn_80034748(dt);
        fn_8003584C(dt);
        if (!(unk38 & 2)) {
            fn_8006CA64("DONE");
        }
    }
}

// Scales m's axes by scale
static inline void fn_scaleAxes(RwMatrixTag* m, const Struct_80007C74* scale) {
    m->right.x *= scale->x;
    m->right.y *= scale->x;
    m->right.z *= scale->x;
    m->up.x *= scale->y;
    m->up.y *= scale->y;
    m->up.z *= scale->y;
    m->at.x *= scale->z;
    m->at.y *= scale->z;
    m->at.z *= scale->z;
}

// v made a unit vector (or 0)
static inline void fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// v placed by m
static inline void fn_transform(Struct_80007C74* v, const RwMatrixTag* m) {
    float x = m->pos.x + (v->x * m->right.x + v->y * m->up.x + v->z * m->at.x);
    float y = m->pos.y + (v->x * m->right.y + v->y * m->up.y + v->z * m->at.y);
    float z = m->pos.z + (v->x * m->right.z + v->y * m->up.z + v->z * m->at.z);
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void fn_transform(Struct_80007C74& v, const RwMatrixTag& m) {
    fn_transform(&v, &m);
}

// The angle to v from straight ahead, placed by m
static inline float fn_heading(Struct_80007C74& v, const RwMatrixTag& m) {
    fn_transform(v, m);
    if (fabsf(v.z) <= 1e-6f) {
        v.z = 2e-6f;
    }
    v.y = 0.0f;
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
    return atan2(v.x, v.z);
}

// m as a turn about the y axis
static inline void fn_turnY(RwMatrixTag* m, float angle) {
    fn_identity(m);
    float s = sin(angle);
    float c = cos(angle);
    m->right.x = c;
    m->at.x = s;
    m->at.z = c;
    m->right.z = -s;
}

// 0x80034748
void Struct_800331EC::fn_80034748(float dt) {
    // Turns towards the target (or the next waypoint on its path)
    Struct_80007C74 scale;
    fn_80094F10(&unk80, &scale);
    fn_80094B58((Struct_80007BC8*)&unk80, 0);
    Struct_80031DC8_Matrix m = unk80;
    float x = m.pos.x;
    float z = m.pos.z;
    fn_800953D0(&m, &unkF0);
    m.pos.x = 0.0f;
    m.pos.y = 0.0f;
    m.pos.z = 0.0f;
    Struct_80007C74 to(unkC0);
    if ((unk38 & 1) && (unk3C & 0x80)) {
        if (unk21C) {
            if (unk220.unk10 == 0) {
                return;
            }
            unk21C = false;
            unk218 = 0;
        }
        if (unk220.unk10 != 0 && unk218 >= 0 && unk220.unk10->unk4 != 0) {
            Struct_80062440_Point* p = &fn_waypoints(this)->unk14[(*unk220.unk10)[unk218] & 0xFFFF];
            to.x = p->unk0;
            to.y = p->unk4;
            to.z = p->unk8;
        }
    }
    float dist = 1000.0f;
    if (!(unk3C & 1)) {
        to.x -= x;
        to.y = 0.0f;
        to.z -= z;
        dist = sqrtf(to.fn_lengthSq());
    }
    // The angle to it, from straight ahead
    fn_80094840(&m);
    float angle = fn_heading(to, m);
    float turn = angle;
    if (unkE0 > 0.0f && fabsf(angle) > 0.017453292f * unkE0) {
        // Too far round: it stops to turn
        unk38 |= 4;
        if (unkE4 > 0.0f && unkCC > unkE4) {
            unk38 |= 8;
            fn_scaleAxes(&unk80, &scale);
            return;
        }
    }
    if (unkDC < 1e-6f && fabsf(angle) < 0.005f) {
        unk38 &= ~2;
    } else {
        float most = 0.017453292f * unkDC * dt;
        if (angle > most) {
            turn = most;
        } else if (angle < -most) {
            turn = -most;
        } else {
            unk38 &= ~2;
        }
    }
    if ((unk38 & 2) && (unk38 & 1) && dt > 0.001f) {
        // Brakes while the target is inside the circle it turns in
        Struct_80007C74 axis(Struct_80023F8C::unk4->unk6C->unk10.at);
        float s = sqrtf(axis.fn_lengthSq());
        float r;
        do {
            float speed = unkCC * s;
            float time = 6.2832f / (0.017453292f * unkDC);
            r = 1.5f * (speed * time / 3.14159f);
            if (dist < r) {
                if (unk3C & 0x100) {
                    unk38 = 0;
                    fn_8006CA64("CLOSE ENOUGH");
                    break;
                }
                fn_80035774(dt);
                unk14C = true;
            }
        } while (dist < r);
    }
    fn_turnY(&m, turn);
    fn_800953D0(&unk80, &m);
    fn_scaleAxes(&unk80, &scale);
}

template <class V>
static inline void fn_normalize(V* v) {
    float len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float inv = 1.0f / len;
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
}

// 0x80034FF4
void Struct_800331EC::fn_80034FF4(float dt) {
    // Walks forwards (towards the target, or the next waypoint on its path)
    Struct_80031DC8_Matrix m = unk80;
    if (unk3C & 0x400) {
        fn_80094B58((Struct_80007BC8*)&m, 0);
    }
    Struct_80007C74 pos(m.pos);
    fn_800953D0(&m, &unkF0);
    if (!(unk3C & 1)) {
        float tx = unkC0.x;
        float ty = unkC0.y;
        float tz = unkC0.z;
        if (unk3C & 0x80) {
            if (unk21C) {
                if (unk220.unk10 == 0) {
                    return;
                }
                unk21C = false;
                unk218 = 0;
            }
            if (unk220.unk10 != 0 && unk218 >= 0 && unk220.unk10->unk4 != 0) {
                Struct_80062440_Point* p = &fn_waypoints(this)->unk14[(*unk220.unk10)[unk218] & 0xFFFF];
                tx = p->unk0;
                ty = p->unk4;
                tz = p->unk8;
            }
        }
        tx -= pos.x;
        ty -= pos.y;
        tz -= pos.z;
        if (fabsf(ty) < 10.0f) {
            ty = 0.0f;
        }
        float speed = unkCC;
        if (speed < 0.1f) {
            speed = 0.1f;
        }
        float dist = sqrtf(tx * tx + ty * ty + tz * tz);
        float reach = 1.1f * (speed * dt);
        if (dist <= reach) {
            // Got there: on to the next waypoint, if there's one
            unk38 &= ~1;
            if ((unk3C & 0x80) && unk220.unk10 != 0 && unk218 >= 0) {
                unk218++;
                if (unk218 >= (int)unk220.unk10->unk4) {
                    unk218 = -1;
                    float ez = unkC0.z - tz;
                    float ey = 0.0f;
                    float ex = unkC0.x - tx;
                    if (sqrtf(ex * ex + ey * ey + ez * ez) > reach) {
                        unk38 |= 1;
                    }
                    fn_waypoints(this)->fn_8006307C(&unk220);
                    unk220.unk10 = 0;
                } else {
                    unk38 |= 1;
                }
            }
        }
    }
    Struct_80007C74 step(m.at);
    step *= unkCC;
    step *= dt;
    float grip = unk140;
    grip *= unk13C;
    if (grip > 1.0f) {
        grip = 1.0f;
    }
    step *= grip;
    if (!unk169) {
        pos += step;
    } else {
        // Held: it can't move
        if (unk38 & 1) {
            unk38 = 0;
            fn_8006CA64("STUCK");
        }
        unkCC = 0.0f;
    }
    unk80.pos.x = pos.x;
    unk80.pos.y = pos.y;
    unk80.pos.z = pos.z;
    if (unk16C != 0) {
        // On the floor, it's pushed a little along its gravity
        if (sqrtf(unk15C.x * unk15C.x + unk15C.y * unk15C.y + unk15C.z * unk15C.z) > 0.001f) {
            Struct_80007C74 g(unk15C);
            fn_normalize(g);
            g *= 0.01f;
            pos += g;
            unk80.pos.x = pos.x;
            unk80.pos.y = pos.y;
            unk80.pos.z = pos.z;
        }
    }
}

// 0x80035774
void Struct_800331EC::fn_80035774(float dt) {
    if (unkD8 < 0.0f) {
        unkCC = 0.0f;
        return;
    }
    unkCC -= unkD8 * dt;
    if (unkCC < 0.0f) {
        unkCC = 0.0f;
    }
}

// 0x800357AC
void Struct_800331EC::fn_800357AC(float dt) {
    if (unkE8 < 0.0f) {
        unkCC = 0.0f;
        return;
    }
    unkCC -= unkE8 * dt;
    if (unkCC < 0.0f) {
        unkCC = 0.0f;
    }
}

// 0x800357E4
void Struct_800331EC::fn_800357E4(float dt) {
    if (unk14C) {
        if (unk38 & 2) {
            return;
        }
        unk14C = false;
        return;
    }
    float top = unkD0 * unk174;
    if (unkD4 < 0.0f) {
        unkCC = top;
        return;
    }
    unkCC += unkD4 * dt;
    if (unkCC > top) {
        unkCC = top;
    }
}

// Moves the object's frame to m
static inline void fn_place(Struct_80021F3C* o, RwMatrixTag* m) {
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// 0x8003584C
void Struct_800331EC::fn_8003584C(float dt) {
    // Moves it by its velocity and the impulse it's been given
    float x = unk80.pos.x;
    float y = unk80.pos.y;
    float z = unk80.pos.z;
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    m.pos.x = 0.0f;
    m.pos.y = 0.0f;
    m.pos.z = 0.0f;
    fn_moveLocal(&m, &unk130);
    fn_moveLocal(&m, &unk1BC);
    unk130.y = 0.0f;
    unk150.y += unk1BC.y;
    unk1BC.y = 0.0f;
    fn_80094840(&m);
    fn_moveLocal(&m, &unk130);
    fn_moveLocal(&m, &unk1BC);
    // The floor's grip takes some of its velocity
    float grip = unk140;
    grip *= unk13C;
    if (grip > 1.0f) {
        grip = 1.0f;
    }
    float slip = 1.0f - grip;
    unk130.x *= slip;
    unk130.y *= slip;
    unk130.z *= slip;
    if (dt > 0.001f) {
        x += unk130.x;
        y += unk130.y;
        z += unk130.z;
        unk130.x = x;
        unk130.y = y;
        unk130.z = z;
        unk130.x -= unk50.x;
        unk130.y -= unk50.y;
        unk130.z -= unk50.z;
    }
    Struct_80007C74 push(unk1BC);
    push *= dt;
    x += push.x;
    y += push.y;
    z += push.z;
    unk80.pos.x = x;
    unk80.pos.y = y;
    unk80.pos.z = z;
    fn_80036088();
    Struct_80030D80* c = Struct_80023F8C::unk4->unk2C;
    unk148 += dt;
    if (unk148 > 5.0f) {
        // Every few seconds, squares its axes up again
        unk148 -= 5.0f;
        Struct_80007C74 scale;
        fn_80094F10(&unk80, &scale);
        fn_80094B58((Struct_80007BC8*)&unk80, 0);
        Struct_80007C74 at(unk80.at);
        Struct_80007C74 up(unk80.up);
        fn_normalize(at);
        fn_normalize(up);
        Struct_80007C74 right(up.y * at.z - up.z * at.y, up.z * at.x - up.x * at.z, up.x * at.y - up.y * at.x);
        unk80.right.x = right.x;
        unk80.right.y = right.y;
        unk80.right.z = right.z;
        unk80.up.x = at.y * right.z - at.z * right.y;
        unk80.up.y = at.z * right.x - at.x * right.z;
        unk80.up.z = at.x * right.y - at.y * right.x;
        unk80.at.x = at.x;
        unk80.at.y = at.y;
        unk80.at.z = at.z;
        fn_scaleAxes(&unk80, &scale);
    }
    if (c != 0) {
        Struct_80007C74 pos(unk80.pos);
        if (unk1BB || pos.x != unk50.x || pos.y != unk50.y || pos.z != unk50.z) {
            c->fn_80030BD8(&unk80, true, false);
        } else {
            // It hasn't moved, so there's nothing to collide with
            unk1BA = false;
            fn_place(Struct_80023F8C::unk4, &unk80);
        }
    } else {
        fn_place(Struct_80023F8C::unk4, &unk80);
    }
    Struct_80007C74 last(Struct_80023F8C::unk4->unk6C->unk10.pos);
    unk17C.x = unk80.pos.x;
    unk17C.y = unk80.pos.y;
    unk17C.z = unk80.pos.z;
    unk17C.x -= last.x;
    unk17C.y -= last.y;
    unk17C.z -= last.z;
}

// 0x80036088
void Struct_800331EC::fn_80036088() {
    // Moves it by its animation's root motion (and turn) when the flags say so
    float x = unk80.pos.x;
    float y = unk80.pos.y;
    float z = unk80.pos.z;
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    if (unk3C & 0x10) {
        if (anim != 0) {
            x -= unk5C.x;
            y -= unk5C.y;
            z -= unk5C.z;
            anim->fn_8001C1EC();
            if (unk144 < 2) {
                unk5C.x = anim->Struct_8001BF64::unk14.x;
                unk5C.y = anim->Struct_8001BF64::unk14.y;
                unk5C.z = anim->Struct_8001BF64::unk14.z;
            }
            Struct_80031DC8_Matrix m = unk80;
            m.pos.x = 0.0f;
            m.pos.y = 0.0f;
            m.pos.z = 0.0f;
            float vx = m.pos.x + (unk5C.x * m.right.x + unk5C.y * m.up.x + unk5C.z * m.at.x);
            float vy = m.pos.y + (unk5C.x * m.right.y + unk5C.y * m.up.y + unk5C.z * m.at.y);
            float vz = m.pos.z + (unk5C.x * m.right.z + unk5C.y * m.up.z + unk5C.z * m.at.z);
            unk5C.x = vx;
            unk5C.y = vy;
            unk5C.z = vz;
            if (unk144 == 0) {
                x += unk5C.x;
                y += unk5C.y;
                z += unk5C.z;
            } else {
                unk144--;
            }
            unk7D = false;
        }
    } else if (anim != 0) {
        unk5C.x = anim->Struct_8001BF64::unk14.x;
        unk5C.y = anim->Struct_8001BF64::unk14.y;
        unk5C.z = anim->Struct_8001BF64::unk14.z;
    }
    if ((unk3C & 0x20) && (anim = Struct_80023F8C::unk4->unk30) != 0 &&
        (anim->Struct_8001BF64::unk2C & 2)) {
        anim->fn_8001C1EC();
        Struct_800331EC_Matrix r;
        unk68.imag.x = anim->Struct_8001BF64::unk30;
        unk68.imag.y = anim->Struct_8001BF64::unk34;
        unk68.imag.z = anim->Struct_8001BF64::unk38;
        unk68.real = anim->Struct_8001BF64::unk3C;
        fn_80093DFC(&r, &unk68);
        unk80.pos.x = 0.0f;
        unk80.pos.y = 0.0f;
        unk80.pos.z = 0.0f;
        fn_800953D0(&unk80, &r);
    }
    unk80.pos.x = x;
    unk80.pos.y = y;
    unk80.pos.z = z;
}

// The angle between unit vectors a and b
static inline float fn_angle(const Struct_80007C74& a, const Struct_80007C74& b) {
    float c = a.x * b.x + a.y * b.y + a.z * b.z;
    if (c > 1.0f) {
        c = 1.0f;
    }
    return acos(c);
}

// How well surface grips
static inline float fn_grip(const Struct_8001EBCC_Material* surface) {
    return surface->unkC;
}

// Whether the collision part has flag set
static inline bool fn_hasFlag(const Struct_80009DAC* c, int flag) {
    return (c->unk9C & flag) == flag;
}

// 0x80036360
void Struct_800331EC::fn_80036360(float dt) {
    // Stands it on the floor it's touching (or lets it fall), taking the floor's tint and grip,
    // slowing it on slopes and sliding it down steep ones
    unk174 = 1.0f;
    unk178 = 1.0f;
    unk169 = false;
    if (unk16C > 0) {
        unk16C--;
    }
    Struct_80030D80* part;
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    part = o->unk2C;
    if (part != 0 && part->unk18 && o->unk10) {
        Struct_80009DAC* c = part->unk14;
        bool squashed = false;
        Struct_80009DAC* floor = c->unk78;
        if (c->unk10 == 4 && fn_hasFlag(c, 8)) {
            squashed = true;
        }
        bool falls = true;
        // Whether it's moving along its gravity
        bool along = false;
        Struct_80007C74 gdir(unk15C);
        float gl = sqrtf(gdir.fn_lengthSq());
        if (gl > 0.001f) {
            gdir *= 1.0f / gl;
            Struct_80007C74 vdir(unk150);
            float vl = sqrtf(vdir.fn_lengthSq());
            if (vl > 0.001f) {
                vdir *= 1.0f / vl;
                if (gdir.x * vdir.x + gdir.y * vdir.y + gdir.z * vdir.z > -0.01f) {
                    along = true;
                }
            }
        }
        if (floor != 0 && along) {
            bool landed = true;
            Struct_80007C74 n(c->unk7C);
            int index = c->unk92;
            fn_normalize(n);
            Struct_8000DBA0 poly;
            if (floor->fn_8000A5D4(index, &poly)) {
                unk1EC.r = poly.unk1C.bytes[0] / 255.0f;
                unk1EC.g = poly.unk1C.bytes[1] / 255.0f;
                unk1EC.b = poly.unk1C.bytes[2] / 255.0f;
                unk1EC.a = poly.unk1C.bytes[3] / 255.0f;
                Struct_8001EBCC_Material* surface = Struct_80023F8C::unk4->unk50->unk58->fn_8001F7B8(poly.unk14);
                if (surface != 0) {
                    if (fabsf(fn_grip(surface) - unk13C) > 0.01f) {
                        fn_vtD8(surface->unkC);
                    }
                } else {
                    fn_vtD8(1.0f);
                }
            }
            // How steep the floor is
            Struct_80007C74 g(unk15C);
            fn_normalize(g);
            Struct_80007C74 up(-g.x, -g.y, -g.z);
            float slope = fn_angle(up, n);
            Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
            m.pos.x = 0.0f;
            m.pos.y = 0.0f;
            m.pos.z = 0.0f;
            fn_800953D0(&m, &unkF0);
            fn_80094840(&m);
            Struct_80007C74 t(n);
            fn_transform(t, m);
            unk178 = n.y;
            float ty = t.y;
            if (ty > 1.0f) {
                ty = 1.0f;
            }
            if (ty < 0.96f && ty > 0.5f) {
                // Walking up a slope slows it
                t.x = 0.0f;
                float len = sqrtf(t.fn_lengthSq());
                if (len > 0.001f) {
                    if (len == 0.0f) {
                        t.x = t.y = t.z = 0.0f;
                    }
                    t *= 1.0f / len;
                    if (t.z < 0.0f) {
                        unk174 = 0.9f * t.z + 1.0f;
                    }
                }
            }
            if (slope > unk170 && !squashed) {
                // Too steep to stand on
                landed = false;
                unk130.x = 0.0f;
                unk130.y = 0.0f;
                unk130.z = 0.0f;
                RwMatrixTag* ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
                if (ltm->at.x * n.x + ltm->at.y * n.y + ltm->at.z * n.z < 0.0f) {
                    unk169 = true;
                }
            } else if (fn_vtE0() < 1.0f) {
                // Slides down it
                n.y = 0.0f;
                Struct_80007C74 push(n);
                push *= dt * sqrtf(unk15C.x * unk15C.x + unk15C.y * unk15C.y + unk15C.z * unk15C.z);
                push *= 0.25f * dt;
                unk130.x += push.x;
                unk130.y += push.y;
                unk130.z += push.z;
            }
            if (landed) {
                unk150 = unk15C;
                unk150.x *= dt;
                unk150.y *= dt;
                unk150.z *= dt;
                unk150.x *= 0.00999999f;
                unk150.y *= 0.00999999f;
                unk150.z *= 0.00999999f;
                // Its impulse wears off
                float s = sqrtf(unk1BC.x * unk1BC.x + unk1BC.y * unk1BC.y + unk1BC.z * unk1BC.z);
                float f = unk1C8 * dt;
                if (s > f) {
                    fn_normalize(&unk1BC);
                    s -= f;
                    unk1BC.x *= s;
                    unk1BC.y *= s;
                    unk1BC.z *= s;
                } else {
                    unk1BC.x = 0.0f;
                    unk1BC.y = 0.0f;
                    unk1BC.z = 0.0f;
                }
                if (unk168) {
                    falls = false;
                }
                unk16C = 3;
            }
        }
        if (falls && unk168) {
            // Falls
            Struct_80007C74 grav(unk15C);
            grav *= dt;
            unk150.x += grav.x;
            unk150.y += grav.y;
            unk150.z += grav.z;
            Struct_80007C74 pos(unk80.pos);
            Struct_80007C74 by(unk150);
            by *= dt;
            pos += by;
            unk80.pos.x = pos.x;
            unk80.pos.y = pos.y;
            unk80.pos.z = pos.z;
        }
    }
}

// 0x800371E0
void Struct_800331EC::fn_800371E0(float dt) {
    if (!unk1E9) {
        return;
    }
    if (unk16C == 0) {
        if (unk20C == 0.0f) {
            // Looks at the floor's tint every half second
            Struct_80021F3C* o = Struct_80023F8C::unk4;
            if (o->unk5C != 0) {
                Struct_80009DAC* c = o->unk60[0]->unk30;
                if (c != 0) {
                    Struct_80007C74 down(unk50);
                    down.y -= 4.0f;
                    Struct_8000A870 hit;
                    Struct_8000DBA0 poly;
                    if (c->fn_8000A5BC((const Struct_80007C74*)&unk50, &down, &hit) &&
                        c->fn_8000A5D4(hit.unk1C, &poly)) {
                        unk1EC.r = poly.unk1C.bytes[0] / 255.0f;
                        unk1EC.g = poly.unk1C.bytes[1] / 255.0f;
                        unk1EC.b = poly.unk1C.bytes[2] / 255.0f;
                        unk1EC.a = poly.unk1C.bytes[3] / 255.0f;
                    }
                }
            }
            unk20C = 0.5f;
        } else {
            unk20C -= dt;
            if (unk20C <= 0.0f) {
                unk20C = 0.0f;
            }
        }
    }
    unsigned char rgba[4];
    fn_80033CF0(rgba);
    Struct_80023F8C::unk4->fn_80023B6C(true, rgba);
}

// How much of n to take off v (of length s) for it to bounce off a wall facing n
static inline float fn_bounce(const Struct_80007C74& v, const Struct_80007C74& n, float s) {
    float k = v.x * n.x + v.y * n.y + v.z * n.z;
    k = 2.0f * k;
    return k * s;
}

// 0x80037388
void Struct_800331EC::fn_80037388(float dt) {
    // Works out how it moved last frame, and what pushed it
    unk1A8 = false;
    unk188.x = 0.0f;
    unk188.y = 0.0f;
    unk188.z = 0.0f;
    unk194.x = 0.0f;
    unk194.y = 0.0f;
    unk194.z = 0.0f;
    unk1D0.x = 0.0f;
    unk1D0.y = 0.0f;
    unk1D0.z = 0.0f;
    Struct_80030D80* part;
    Struct_80009DAC* c;
    if (unk1A0 > 0.001f &&
        (part = Struct_80023F8C::unk4->unk2C) != 0 &&
        fn_hasFlag(c = part->unk14, 1)) {
        // Something pushed it: it's pushed away
        c->unk9C &= ~1;
        Struct_80007C74 v(Struct_80023F8C::unk4->unk6C->unk10.pos);
        v.x -= unk50.x;
        v.y -= unk50.y;
        v.z -= unk50.z;
        v.y = 0.0f;
        float moved = sqrtf(v.fn_lengthSq());
        if (moved > 0.01f) {
            v = Struct_80023F8C::unk4->unk6C->unk10.pos;
            Struct_80007C74 back(unk50.x - v.x, unk50.y - v.y, unk50.z - v.z);
            unk1D0.x = back.x;
            unk1D0.y = back.y;
            unk1D0.z = back.z;
            unk1D0.y = 0.0f;
            float inv = 1.0f / unk1A0;
            unk1D0.x *= inv;
            unk1D0.y *= inv;
            unk1D0.z *= inv;
            if (unk1DC.x > 0.0f && moved / unk1A0 > unk1DC.x) {
                v = unk1D0;
                float speed = sqrtf(v.fn_lengthSq());
                fn_normalize(v);
                v *= unk1DC.y;
                v.y = unk1DC.z;
                v *= speed;
                fn_vt128(&v);
            }
        }
    }
    if (!unk1BA) {
        unk1BA = true;
        return;
    }
    if (unk1A0 > 0.001f) {
        unk194 = unk130;
        Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
        m.pos.x = 0.0f;
        m.pos.y = 0.0f;
        m.pos.z = 0.0f;
        fn_moveLocal(&m, &unk194);
        unk194.y = 0.0f;
        fn_80094840(&m);
        fn_moveLocal(&m, &unk194);
        float inv = 1.0f / unk1A0;
        unk194.x *= inv;
        unk194.y *= inv;
        unk194.z *= inv;
        Struct_80030D80* part = Struct_80023F8C::unk4->unk2C;
        if (part != 0) {
            // How the collision moved it, and whether it's standing on what it hit
            Struct_80009DAC* c = part->unk14;
            unk188.x = c->unk18.x;
            unk188.y = c->unk18.y;
            unk188.z = c->unk18.z;
            Struct_80007C74 n(unk80.pos);
            n -= c->unk30;
            Struct_80031DC8_Matrix m2 = Struct_80023F8C::unk4->unk6C->unk10;
            m2.pos.x = 0.0f;
            m2.pos.y = 0.0f;
            m2.pos.z = 0.0f;
            fn_moveLocal(&m2, &n);
            n.y = 0.0f;
            fn_80094840(&m2);
            fn_moveLocal(&m2, &n);
            float len = sqrtf(n.fn_lengthSq());
            if (len > 0.01f) {
                n *= 1.0f / len;
                RwMatrixTag* ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
                if (n.x * ltm->at.x + n.y * ltm->at.y + n.z * ltm->at.z > unk1A4) {
                    unk1A8 = true;
                    unk130.x = 0.0f;
                    unk130.y = 0.0f;
                    unk130.z = 0.0f;
                }
                float s = sqrtf(unk1BC.x * unk1BC.x + unk1BC.y * unk1BC.y + unk1BC.z * unk1BC.z);
                if (s > 0.001f) {
                    // Its impulse bounces off what it hit
                    Struct_80007C74 i(unk1BC);
                    fn_normalize(i);
                    Struct_80007C74 by(n);
                    by *= fn_bounce(i, n, s);
                    unk1BC.x -= by.x;
                    unk1BC.y -= by.y;
                    unk1BC.z -= by.z;
                    float bounce = unk1CC;
                    unk1BC.x *= bounce;
                    unk1BC.y *= bounce;
                    unk1BC.z *= bounce;
                }
            }
        }
        unk188.x /= unk1A0;
        unk188.y /= unk1A0;
        unk188.z /= unk1A0;
    }
    unk1A0 = dt;
}

// 0x800380A8
void Struct_800331EC::fn_800380A8(const Struct_80007C74* target) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (fn_waypoints(this) == 0) {
        return;
    }
    Struct_8006E550* room = 0;
    if (o->unk5C > 0) {
        room = o->unk60[0];
    }
    unsigned int to = o->unk50->unk5C->fn_800626D4(target, 0, -1, true);
    if (to == unk214 && unk220.unk10 != 0 && unk218 >= 0 && unk220.unk10->unk4 != 0) {
        return;
    }
    unk214 = to;
    // Starts from where it is on its path (or the waypoint nearest it)
    unsigned int from = -1;
    if (unk220.unk10 != 0 && unk218 >= 0 && unk220.unk10->unk4 != 0) {
        from = (*unk220.unk10)[unk218];
    }
    if (unk21C && unk220.unk10 == 0) {
        fn_waypoints(this)->fn_8006304C(&unk220);
    }
    if (unk220.unk10 != 0) {
        fn_waypoints(this)->fn_8006307C(&unk220);
        unk220.unk10 = 0;
    }
    RwMatrixTag* m = &(Struct_80023F8C::unk4->unk6C->unk10);
    Struct_80007C74 pos;
    pos.x = m->pos.x;
    pos.y = m->pos.y;
    pos.z = m->pos.z;
    from = from == -1 ? fn_waypoints(this)->fn_800626D4(&pos, room, -1, true) : from;
    unk21C = true;
    unk220.unkC = unk214;
    unk218 = -1;
    if (from != -1) {
        unk220.unk8 = from;
        fn_waypoints(this)->fn_80062FC4(&unk220, false);
    }
}

// The scripts' functions for bipeds

// The object's biped part (0 if it isn't a biped)
static inline Struct_800331EC* fn_biped(Struct_80021F3C* o) {
    return static_cast<Struct_800331EC*>(o->unk28);
}

// 0x80038268
// IMoveBiPedSetTarget(point)
int fn_80038268(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
        fn_biped(o)->fn_vt8C(target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038334
// IMoveBiPedSetTargetDirection(direction)
int fn_80038334(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
        fn_biped(o)->fn_vt8C(target);
        fn_biped(o)->fn_vt68(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038418
// IMoveBiPedSetTargetWaypoint(name)
int fn_80038418(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        if (a_thread->ParamType(0) != GM_STRING) {
            return GM_EXCEPTION;
        }
        gmStringObject* id = (gmStringObject*)GM_OBJECT(a_thread->ParamRef(0));
        Struct_80062440* w = o->unk50->unk5C;
        const char* name = id->GetString();
        if (w != 0) {
            unsigned int i = w->fn_80062820(name);
            if (i != 0xFFFFFFFF) {
                Struct_80062440_Point* p = &o->unk50->unk5C->unk14[i & 0xFFFF];
                Struct_80007C74 target;
                target.x = p->unk0;
                target.y = p->unk4;
                target.z = p->unk8;
                fn_biped(o)->fn_vt8C(&target);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038520
// IMoveBiPedSetTargetNear(point, distance = 0): the point the given distance short of point
int fn_80038520(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, p, 0);
        float dist = a_thread->ParamFloat(1, 0.0f);
        Struct_80007C74 v(o->unk6C->unk10.pos);
        v -= *p;
        float len = sqrtf(v.fn_lengthSq());
        if (len == 0.0f) {
            v.x = v.y = v.z = 0.0f;
        } else {
            v *= 1.0f / len;
        }
        v *= dist;
        v += *p;
        fn_biped(o)->fn_vt8C(&v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038804
// IMoveBiPedSetTargetInFront(object, distance = 0): the point the given distance in front of it
int fn_80038804(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        float dist = a_thread->ParamFloat(1, 0.0f);
        GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, other, 0);
        RwMatrixTag* m = &other->unk6C->unk10;
        Struct_80007C74 target(m->pos);
        Struct_80007C74 ahead(m->at);
        ahead *= dist;
        target += ahead;
        fn_biped(o)->fn_vt8C(&target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003898C
// IMoveBiPedMoveToTarget(topSpeed = -1): walks to the target (signalling "MOVETOTARGET")
int fn_8003898C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        fn_biped(o)->fn_vt6C(2);
        fn_biped(o)->fn_vt54(1);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            fn_biped(o)->fn_vt98(speed);
        }
        fn_biped(o)->fn_8006CA64("MOVETOTARGET");
        a_thread->PushUser(fn_biped(o)->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038B1C
// IMoveBiPedMoveToTargetAndStop(topSpeed = -1): walks to the target and stops there
int fn_80038B1C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        fn_biped(o)->fn_vt68(2);
        fn_biped(o)->fn_vt54(1);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            fn_biped(o)->fn_vt98(speed);
        }
        fn_biped(o)->fn_8006CA64("MOVETOTARGETANDSTOP");
        a_thread->PushUser(fn_biped(o)->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038CAC
// IMoveBiPedTurnToTarget()
int fn_80038CAC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        fn_biped(o)->fn_vt54(2);
        fn_biped(o)->fn_8006CA64("TURNTOTARGET");
        a_thread->PushUser(fn_biped(o)->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038D9C
// IMoveBiPedStopped(): whether it's stopped
int fn_80038D9C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3) && fn_biped(o)->fn_vt50() == 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x80038E54
// IMoveBiPedSetGripMultiplier(f = 1)
int fn_80038E54(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        float f = a_thread->ParamFloat(0, 1.0f);
        fn_biped(o)->fn_vtDC(f);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80038F74
// IMoveBiPedSetPushAwayImpulseOnPush(x, y, z)
int fn_80038F74(gmThread* a_thread) {
    GM_CHECK_FLOAT_PARAM(x, 0);
    GM_CHECK_FLOAT_PARAM(y, 1);
    GM_CHECK_FLOAT_PARAM(z, 2);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        fn_biped(o)->fn_vt13C(x, y, z);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003912C
// IMoveBiPedApplyPhysicsImpulseObject(name, strength): pushes it away from the named object
int fn_8003912C(gmThread* a_thread) {
    GM_CHECK_FLOAT_PARAM(strength, 1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80021F3C* from = o->unk50->fn_8005E4E0(name);
    if (o != 0 && from != 0 && fn_80032788(o, 3)) {
        Struct_80007C74 fromPos(from->unk6C->unk10.pos);
        Struct_80007C74 d(o->unk6C->unk10.pos);
        d -= fromPos;
        if (sqrtf(d.fn_lengthSq()) > 0.001f) {
            fn_normalize(d);
            d *= strength;
            fn_biped(o)->fn_vt128(&d);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800394F4
// IMoveBiPedApplyPhysicsImpulse(impulse)
int fn_800394F4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, impulse, 0);
        fn_biped(o)->fn_vt128(impulse);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800395C0
// IMoveBiPedStopPhysics(): stops it, and returns the velocity it had
int fn_800395C0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        float v[3];
        Struct_80007C74* a = fn_biped(o)->fn_vt100();
        v[0] = a->x;
        v[1] = a->y;
        v[2] = a->z;
        RwV3d* b = fn_biped(o)->fn_vtF8();
        v[0] += b->x;
        v[1] += b->y;
        v[2] += b->z;
        gmVector3_Push(a_thread, v);
        fn_biped(o)->fn_vt12C();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800396C4
// IMoveBiPedSetGravityVector(g)
int fn_800396C4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, g, 0);
        fn_biped(o)->fn_vtEC(g);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003977C
// IMoveBiPedSetTopSpeed(speed)
int fn_8003977C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_FLOAT_PARAM(speed, 0);
        fn_biped(o)->fn_vt98(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Drops the path o's biped is following, as the scripts see it (through the object's own room)
static inline void fn_stopPathOf(Struct_80021F3C* o) {
    if (fn_biped(o)->unk21C && fn_biped(o)->unk220.unk10 == 0) {
        o->unk50->unk5C->fn_8006304C(&fn_biped(o)->unk220);
    }
    if (fn_biped(o)->unk220.unk10 != 0) {
        o->unk50->unk5C->fn_8006307C(&fn_biped(o)->unk220);
        fn_biped(o)->unk220.unk10 = 0;
    }
}

// 0x80039864
// IMoveBiPedEnablePathSearching(on)
int fn_80039864(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_INT_PARAM(on, 0);
        if (on != 0) {
            fn_biped(o)->fn_vt64(0x80);
        } else {
            fn_biped(o)->fn_vt6C(0x80);
        }
        fn_stopPathOf(o);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80039994
// IMoveBiPedStop(now): stops walking (at once if now)
int fn_80039994(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_INT_PARAM(now, 0);
        fn_biped(o)->fn_vt54(0);
        if (now != 0) {
            fn_biped(o)->fn_vtB0(0.0f);
        }
        fn_stopPathOf(o);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80039AC0
// IMoveBiPedSetTintMultiplier(r = 255, g = 255, b = 255, a = 255)
int fn_80039AC0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        int r = a_thread->ParamInt(0, 0xFF);
        int g = a_thread->ParamInt(1, 0xFF);
        int b = a_thread->ParamInt(2, 0xFF);
        int a = a_thread->ParamInt(3, 0xFF);
        Struct_800331EC* p = fn_biped(o);
        p->unk210[0] = r;
        p->unk210[1] = g;
        p->unk210[2] = b;
        p->unk210[3] = a;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_803938A0[] = {
    {"IMoveBiPedSetTarget", fn_80038268},
    {"IMoveBiPedSetTargetDirection", fn_80038334},
    {"IMoveBiPedSetTargetWaypoint", fn_80038418},
    {"IMoveBiPedSetTargetNear", fn_80038520},
    {"IMoveBiPedSetTargetInFront", fn_80038804},
    {"IMoveBiPedMoveToTarget", fn_8003898C},
    {"IMoveBiPedMoveToTargetAndStop", fn_80038B1C},
    {"IMoveBiPedTurnToTarget", fn_80038CAC},
    {"IMoveBiPedStopped", fn_80038D9C},
    {"IMoveBiPedSetGripMultiplier", fn_80038E54},
    {"IMoveBiPedSetPushAwayImpulseOnPush", fn_80038F74},
    {"IMoveBiPedApplyPhysicsImpulseObject", fn_8003912C},
    {"IMoveBiPedApplyPhysicsImpulse", fn_800394F4},
    {"IMoveBiPedStopPhysics", fn_800395C0},
    {"IMoveBiPedSetGravityVector", fn_800396C4},
    {"IMoveBiPedSetTopSpeed", fn_8003977C},
    {"IMoveBiPedEnablePathSearching", fn_80039864},
    {"IMoveBiPedStop", fn_80039994},
    {"IMoveBiPedSetTintMultiplier", fn_80039AC0},
};

// 0x80039C38
void fn_80039C38(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_803938A0, 19);
}
