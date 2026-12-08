// The file name is made up (the original's isn't known).
// The biped movement part: an object walking to a target (a point, a waypoint, a point near or in
// front of something), speeding up, braking and turning, finding its way along the waypoints, pushed
// by impulses and gravity, and tinted by the floor it stands on. Then the scripts' functions for it
// (IMoveBiPedSetTarget and the rest). The names are made up.
// NON-MATCHING: the physics functions (fn_vt2C, fn_80034748, fn_80034FF4, fn_8003584C,
// fn_80036360, fn_80037388) are at 80-96% and about a dozen others at 88-99%; the rest match.
#include "engine/unk_80032EE0.h"
#include "engine/unk_80009DAC.h"
#include "engine/unk_8000C478.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_80093884.h"
#include "engine/unk_80030B20.h"
#include "engine/unk_80007BC8.h"
#include "engine/unk_8006E550.h"
#include "engine/unk_8000B700.h"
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
    int unk0;
    float unk4;
    float unk8;
    float unkC;
    float unk10;
    float unk14;
    float unk18;
    float unk1C;
    RwV3d unk20;
    bool unk2C;
    Struct_8003272C unk30;
    int unk3C;
};

Struct_80031DC8* fn_80033064(Struct_80021F3C* o, Struct_80024768* data) {
    // NON-MATCHING: register moves, comparisons, branch layout; register allocation (4 more instructions than the original)
    Struct_80033064* d = (Struct_80033064*)data;
    Struct_800331EC* p = new (fn_800959F4(sizeof(Struct_800331EC), 0)) Struct_800331EC;
    static_cast<Struct_80023F8C*>(p)->fn_vt10(o);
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

// Makes m the identity
static inline void fn_identity(RwMatrix* m) {
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
}

Struct_800331EC::Struct_800331EC() {
    // NON-MATCHING: loads and stores; register allocation (2 fewer instructions than the original)
    unk220.unk10 = 0;
    unk220.unk4 = 0;
    unk220.unk0 = 0;
    unk220.unkC = -1;
    unk220.unk8 = -1;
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
    unkC0.z = unkC0.y = unkC0.x = 0.0f;
    fn_identity(&unk80);
    fn_identity(&unkF0);
    unk130.z = unk130.y = unk130.x = 0.0f;
    unk13C = 1.0f;
    unk140 = 1.0f;
    unk150.z = unk150.y = unk150.x = 0.0f;
    unk15C.z = unk15C.y = unk15C.x = 0.0f;
    unk168 = true;
    unk170 = 1.0471976f;
    unk174 = 1.0f;
    unk178 = 1.0f;
    unk17C.z = unk17C.y = unk17C.x = 0.0f;
    unk188.z = unk188.y = unk188.x = 0.0f;
    unk194.z = unk194.y = unk194.x = 0.0f;
    unk1A0 = 1.0f;
    unk16C = 0;
    unk144 = 0;
    unk148 = fn_randRange(0.0f, 5.0f);
    unk14C = false;
    unk1A8 = false;
    unk1A4 = 0.94f;
    unk1AC.z = unk1AC.y = unk1AC.x = 0.0f;
    unk1B8 = false;
    unk1B9 = false;
    unk1BA = false;
    unk1BC.z = unk1BC.y = unk1BC.x = 0.0f;
    unk1C8 = 5.0f;
    unk1CC = 0.5f;
    unk1D0.z = unk1D0.y = unk1D0.x = 0.0f;
    unk1DC.x = -1.0f;
    unk1DC.z = unk1DC.y = 0.0f;
    unk1BB = false;
    unk1E8 = true;
    unk1E9 = false;
    unk20C = 0.0f;
    for (int i = 0; i < 4; i++) {
        unk1EC[i] = 1.0f;
        unk1FC[i] = 1.0f;
    }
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

void Struct_800331EC::fn_vt0C() {
    fn_stopPath();
    Struct_80031DC8::fn_vt0C();
}

Struct_80007C74 Struct_800331EC::fn_vt84() {
    if (fn_vt70(1)) {
        float x = unk80.unk30.x;
        float y = unk80.unk30.y;
        float z = unk80.unk30.z;
        RwV3d* r = fn_vt80();
        return Struct_80007C74(x + r->x, y + r->y, z + r->z);
    }
    return *fn_vt80();
}

Struct_80007C74 Struct_800331EC::fn_vt88() {
    if (fn_vt70(1)) {
        return *fn_vt80();
    }
    float x = unk80.unk30.x;
    float y = unk80.unk30.y;
    float z = unk80.unk30.z;
    RwV3d* r = fn_vt80();
    return Struct_80007C74(r->x - x, r->y - y, r->z - z);
}

void Struct_800331EC::fn_vt8C(const Struct_80007C74* target) {
    // NON-MATCHING: float register allocation, stack layout, offsets or constants
    if (unk14C) {
        // Gives up on reaching it once it's further than it can turn around in
        RwMatrix* m = &(Struct_80023F8C::unk4->unk6C->unk10);
        Struct_80007C74 axis(m->unk20);
        float scale = sqrtf(axis.fn_lengthSq());
        float limit = 1.5f * ((unkCC * scale) * (6.2832f / (0.017453292f * unkDC)) / 3.14159f);
        Struct_80031DC8_Matrix self = unk80;
        float dy = self.unk30.y - target->y;
        float dx = self.unk30.x - target->x;
        float dz = self.unk30.z - target->z;
        float dist = sqrtf(dy * dy + dx * dx + dz * dz);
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

void Struct_800331EC::fn_vt90(const Struct_80007C74* target) {
    if (fn_vt70(1)) {
        Struct_80007C74 r = *target - Struct_80007C74(unk80.unk30);
        fn_vt8C(&r);
    } else {
        fn_vt8C(target);
    }
}

// Moves m by v along its own axes
static inline void fn_moveLocal(RwMatrix* m, const RwV3d* v) {
    m->unk30.x = m->unk30.x + (m->unk0.x * v->x + m->unk10.x * v->y + m->unk20.x * v->z);
    m->unk30.y = m->unk30.y + (m->unk0.y * v->x + m->unk10.y * v->y + m->unk20.y * v->z);
    m->unk30.z = m->unk30.z + (m->unk0.z * v->x + m->unk10.z * v->y + m->unk20.z * v->z);
}

void Struct_800331EC::fn_vt128(const Struct_80007C74* impulse) {
    if (unk1E8) {
        unk1BC.x += impulse->x;
        unk1BC.y += impulse->y;
        unk1BC.z += impulse->z;
        Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
        m.unk30.x = 0.0f;
        m.unk30.y = 0.0f;
        m.unk30.z = 0.0f;
        fn_moveLocal(&m, &unk1BC);
        unk150.y += unk1BC.y;
        unk1BC.y = 0.0f;
        fn_80094840(&m);
        fn_moveLocal(&m, &unk1BC);
    }
}

// A colour
struct Struct_80033CF0 {
    Struct_80033CF0(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}
    float r;
    float g;
    float b;
    float a;
};

void Struct_800331EC::fn_80033CF0(unsigned char* rgba) {
    // NON-MATCHING: float loads and stores, register moves, branch layout; float register allocation (1 fewer instruction than the original)
    // Eases towards the floor's tint
    float k = 0.1f;
    float dr = (unk1EC[0] - unk1FC[0]) * k;
    float dg = (unk1EC[1] - unk1FC[1]) * k;
    float db = (unk1EC[2] - unk1FC[2]) * k;
    unk1FC[0] += dr;
    unk1FC[1] += dg;
    unk1FC[2] += db;
    static Struct_80033CF0 lbl_803ABCC0(1.0f, 1.0f, 1.0f, 1.0f);
    static Struct_80033CF0 lbl_803ABCD0(0.3f, 0.3f, 0.3f, 1.0f);
    float r = unk1FC[0] + lbl_803ABCD0.r;
    float g = unk1FC[1] + lbl_803ABCD0.g;
    float b = unk1FC[2] + lbl_803ABCD0.b;
    float cr;
    if (lbl_803ABCC0.r < r) {
        cr = lbl_803ABCC0.r;
    } else {
        cr = r;
    }
    float cg;
    if (lbl_803ABCC0.g < g) {
        cg = lbl_803ABCC0.g;
    } else {
        cg = g;
    }
    float cb;
    if (lbl_803ABCC0.b < b) {
        cb = lbl_803ABCC0.b;
    } else {
        cb = b;
    }
    rgba[0] = cr * unk210[0];
    rgba[1] = cg * unk210[1];
    rgba[2] = cb * unk210[2];
    rgba[3] = unk210[3];
}

void Struct_800331EC::fn_vt2C(float dt) {
    // NON-MATCHING: multiply-adds fused differently, comparisons, float arithmetic, branch layout; register allocation (integer and float), stack layout (4 more instructions than the original)
    Struct_80031DC8::fn_vt2C(dt);
    fn_80037388(dt);
    unk80 = Struct_80023F8C::unk4->unk6C->unk10;
    unk1BB = false;
    if (unk1B8) {
        // Moved by an impulse at once
        if (sqrtf(unk1AC.x * unk1AC.x + unk1AC.y * unk1AC.y + unk1AC.z * unk1AC.z) > 0.001f) {
            unk1BB = true;
        }
        float x = unk80.unk30.x + unk1AC.x;
        float y = unk80.unk30.y + unk1AC.y;
        float z = unk80.unk30.z + unk1AC.z;
        unk80.unk30.x = x;
        unk80.unk30.y = y;
        unk80.unk30.z = z;
        unk1AC.x = 0.0f;
        unk1AC.y = 0.0f;
        unk1AC.z = 0.0f;
        unk1B8 = false;
        unk1BA = unk1B9;
        unk1B9 = false;
    }
    fn_80096AAC(&unk40, &unk80, 1);
    unk50 = unk80.unk30;
    if (unk3C & 0x20) {
        // Takes off the turn its animation gave it
        RtQuat q;
        fn_80096AAC(&q, &unk80, 1);
        RtQuat* a = &unk68;
        float n = a->imag.x * a->imag.x + a->imag.y * a->imag.y + a->imag.z * a->imag.z +
                  a->real * a->real;
        a->imag.x = -a->imag.x;
        a->imag.y = -a->imag.y;
        a->imag.z = -a->imag.z;
        float inv = 1.0f / n;
        a->imag.x *= inv;
        a->imag.y *= inv;
        a->imag.z *= inv;
        a->real *= inv;
        float rx = q.real * a->imag.x + q.imag.x * a->real + q.imag.y * a->imag.z -
                   q.imag.z * a->imag.y;
        float ry = q.real * a->imag.y - q.imag.x * a->imag.z + q.imag.y * a->real +
                   q.imag.z * a->imag.x;
        float rz = q.real * a->imag.z + q.imag.x * a->imag.y - q.imag.y * a->imag.x +
                   q.imag.z * a->real;
        float rw = q.real * a->real - q.imag.x * a->imag.x - q.imag.y * a->imag.y -
                   q.imag.z * a->imag.z;
        q.imag.x = rx;
        q.imag.y = ry;
        q.imag.z = rz;
        q.real = rw;
        float px = unk80.unk30.x;
        float py = unk80.unk30.y;
        float pz = unk80.unk30.z;
        fn_80093DFC(&unk80, &q);
        unk80.unk30.x = px;
        unk80.unk30.y = py;
        unk80.unk30.z = pz;
    } else if (!unk7C) {
        unk7C = true;
        unk68.imag.z = unk68.imag.y = unk68.imag.x = 0.0f;
        unk68.real = 1.0f;
    }
    fn_80036360(dt);
    fn_800371E0(dt);
    unk38 &= ~0xC;
    if (unk38 == 0) {
        if (unkCC > 0.001f) {
            fn_80035774(dt);
            fn_80034FF4(dt);
        }
        fn_8003584C(dt);
    } else if (!(unk38 & 1)) {
        if (unk38 & 2) {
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
    } else {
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
            if (!(unk38 & 8)) {
                fn_80035774(dt);
            } else {
                unk38 &= ~4;
                fn_800357AC(dt);
            }
        } else if (unk3C & 8) {
            float top = unkD0 * unk174;
            if (unkCC <= top) {
                fn_800357E4(dt);
            } else {
                fn_80035774(dt);
                if (unkCC < top) {
                    unkCC = top;
                }
            }
        } else if (!(unk3C & 2)) {
            fn_800357E4(dt);
        } else {
            // Brakes once it's within its braking distance
            float brake = -1.0f;
            if (unkD8 > 0.0f) {
                RwMatrix* m = &(Struct_80023F8C::unk4->unk6C->unk10);
                float scale = sqrtf(m->unk20.z * m->unk20.z + m->unk20.x * m->unk20.x +
                                    m->unk20.y * m->unk20.y);
                float speed = unk174 * (unkCC * scale);
                brake = (0.5f * speed * speed) / unkD8;
            }
            float dy = unkC0.y - unk80.unk30.y;
            float dx = unkC0.x - unk80.unk30.x;
            float dz = unkC0.z - unk80.unk30.z;
            if (fabsf(dy) < 10.0f) {
                dy = 0.0f;
            }
            if (sqrtf(dz * dz + dx * dx + dy * dy) <= brake) {
                fn_80035774(dt);
            } else {
                fn_800357E4(dt);
            }
        }
        fn_80034FF4(dt);
        fn_8003584C(dt);
        if (!(unk38 & 1)) {
            fn_8006CA64("DONE");
        }
    }
}

// Scales m's axes by scale
static inline void fn_scaleAxes(RwMatrix* m, const Struct_80007C74* scale) {
    m->unk0.x *= scale->x;
    m->unk0.y *= scale->x;
    m->unk0.z *= scale->x;
    m->unk10.x *= scale->y;
    m->unk10.y *= scale->y;
    m->unk10.z *= scale->y;
    m->unk20.x *= scale->z;
    m->unk20.y *= scale->z;
    m->unk20.z *= scale->z;
}

void Struct_800331EC::fn_80034748(float dt) {
    // NON-MATCHING: multiply-adds fused differently, register moves, float arithmetic, branch layout; register allocation (integer and float), stack layout (2 more instructions than the original)
    // Turns towards the target (or the next waypoint on its path)
    Struct_80007C74 scale;
    fn_80094F10(&unk80, &scale);
    fn_80094B58((Struct_80007BC8*)&unk80, 0);
    Struct_80031DC8_Matrix m = unk80;
    float x = m.unk30.x;
    float z = m.unk30.z;
    fn_800953D0(&m, &unkF0);
    m.unk30.x = 0.0f;
    m.unk30.y = 0.0f;
    m.unk30.z = 0.0f;
    float tx = unkC0.x;
    float ty = unkC0.y;
    float tz = unkC0.z;
    if ((unk38 & 1) && (unk3C & 0x80)) {
        if (unk21C) {
            if (unk220.unk10 == 0) {
                return;
            }
            unk21C = false;
            unk218 = 0;
        }
        Struct_80009A94<unsigned long>* path = unk220.unk10;
        if (path != 0 && unk218 >= 0 && path->unk4 != 0) {
            Struct_80062440_Point* p = &fn_waypoints(this)->unk14[path->unk0[unk218] & 0xFFFF];
            tx = p->unk0;
            ty = p->unk4;
            tz = p->unk8;
        }
    }
    float dist = 1000.0f;
    if (!(unk3C & 1)) {
        tx -= x;
        ty = 0.0f;
        tz -= z;
        dist = sqrtf(tz * tz + (tx * tx + ty * ty));
    }
    // The angle to it, from straight ahead
    fn_80094840(&m);
    float lz = m.unk30.z + (tz * m.unk20.z + (tx * m.unk0.z + ty * m.unk10.z));
    float lx = m.unk30.x + (tz * m.unk20.x + (tx * m.unk0.x + ty * m.unk10.x));
    if (fabsf(lz) <= 1e-6f) {
        lz = 2e-6f;
    }
    float len = sqrtf(lz * lz + (lx * lx + 0.0f));
    float nx = 0.0f;
    float nz = 0.0f;
    if (0.0f != len) {
        nx = lx * (1.0f / len);
        nz = lz * (1.0f / len);
    }
    float angle = atan2(nx, nz);
    if (unkE0 > 0.0f && 0.017453292f * unkE0 < fabsf(angle)) {
        // Too far round: it stops to turn
        unk38 |= 4;
        if (unkE4 > 0.0f && unkE4 < unkCC) {
            unk38 |= 8;
            fn_scaleAxes(&unk80, &scale);
            return;
        }
    }
    float turn;
    if (unkDC >= 1e-6f || fabsf(angle) >= 0.005f) {
        turn = 0.017453292f * unkDC * dt;
        if (angle <= turn && (turn = -turn) <= angle) {
            unk38 &= ~2;
            turn = angle;
        }
    } else {
        unk38 &= ~2;
        turn = angle;
    }
    if ((unk38 & 2) && (unk38 & 1) && dt > 0.001f) {
        // Brakes while the target is inside the circle it turns in
        RwMatrix* ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
        float s = sqrtf(ltm->unk20.z * ltm->unk20.z + ltm->unk20.x * ltm->unk20.x +
                        ltm->unk20.y * ltm->unk20.y);
        float r;
        do {
            r = 1.5f * ((unkCC * s) * (6.2832f / (0.017453292f * unkDC)) / 3.14159f);
            if (dist < r) {
                if (unk3C & 0x100) {
                    unk38 = 0;
                    fn_8006CA64("CLOSE_ENOUGH");
                    break;
                }
                fn_80035774(dt);
                unk14C = true;
            }
        } while (dist < r);
    }
    Struct_80031DC8_Matrix rot;
    rot.unk0.x = 1.0f;
    rot.unk10.x = 0.0f;
    rot.unk20.x = 0.0f;
    rot.unk30.x = 0.0f;
    rot.unk0.y = 0.0f;
    rot.unk10.y = 1.0f;
    rot.unk20.y = 0.0f;
    rot.unk30.y = 0.0f;
    rot.unk0.z = 0.0f;
    rot.unk10.z = 0.0f;
    rot.unk20.z = 1.0f;
    rot.unk30.z = 0.0f;
    rot.unkC = 0;
    rot.unk1C = 0;
    rot.unk2C = 0;
    rot.unk3C = 0;
    float sn = sin(turn);
    rot.unk0.x = cos(turn);
    rot.unk20.x = sn;
    rot.unk0.z = -sn;
    rot.unk20.z = rot.unk0.x;
    fn_800953D0(&unk80, &rot);
    fn_scaleAxes(&unk80, &scale);
}

// How long v is
static inline float fn_length(const RwV3d& v) {
    Struct_80007C74 t(v);
    return sqrtf(t.fn_lengthSq());
}

// v made a unit vector (or 0)
static inline void fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (0.0f == len) {
        v.z = v.y = v.x = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

template <class V>
static inline void fn_normalize(V* v) {
    float len = sqrtf(v->z * v->z + v->x * v->x + v->y * v->y);
    if (0.0f == len) {
        v->z = v->y = v->x = 0.0f;
    } else {
        float inv = 1.0f / len;
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
}

void Struct_800331EC::fn_80034FF4(float dt) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, register moves, loads and stores, comparisons, float arithmetic, branch layout; register allocation (integer and float), stack layout (11 more instructions than the original)
    // Walks forwards (towards the target, or the next waypoint on its path)
    Struct_80031DC8_Matrix m = unk80;
    if (unk3C & 0x400) {
        fn_80094B58((Struct_80007BC8*)&m, 0);
    }
    float x = m.unk30.x;
    float y = m.unk30.y;
    float z = m.unk30.z;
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
            Struct_80009A94<unsigned long>* path = unk220.unk10;
            if (path != 0 && unk218 >= 0 && path->unk4 != 0) {
                Struct_80062440_Point* p =
                    &fn_waypoints(this)->unk14[path->unk0[unk218] & 0xFFFF];
                tx = p->unk0;
                ty = p->unk4;
                tz = p->unk8;
            }
        }
        float dx = tx - x;
        float dz = tz - z;
        float dy = ty - y;
        if (fabsf(dy) < 10.0f) {
            dy = 0.0f;
        }
        float speed = unkCC;
        if (speed < 0.1f) {
            speed = 0.1f;
        }
        float dist = sqrtf(dz * dz + dx * dx + dy * dy);
        float reach = 1.1f * (speed * dt);
        if (dist <= reach) {
            // Got there: on to the next waypoint, if there's one
            unk38 &= ~1;
            if ((unk3C & 0x80) && unk220.unk10 != 0 && unk218 >= 0) {
                unk218++;
                if (unk218 < unk220.unk10->unk4) {
                    unk38 |= 1;
                } else {
                    unk218 = -1;
                    float ex = unkC0.x - dx;
                    float ez = unkC0.z - dz;
                    if (sqrtf(ez * ez + (ex * ex + 0.0f)) > reach) {
                        unk38 |= 1;
                    }
                    fn_waypoints(this)->fn_8006307C(&unk220);
                    unk220.unk10 = 0;
                }
            }
        }
    }
    float speed = unkCC;
    float grip = unk140 * unk13C;
    if (grip > 1.0f) {
        grip = 1.0f;
    }
    if (!unk169) {
        x += m.unk20.x * speed * dt * grip;
        y += m.unk20.y * speed * dt * grip;
        z += m.unk20.z * speed * dt * grip;
    } else {
        // Held: it can't move
        if (unk38 & 1) {
            unk38 = 0;
            fn_8006CA64("STUCK");
        }
        unkCC = 0.0f;
    }
    unk80.unk30.x = x;
    unk80.unk30.y = y;
    unk80.unk30.z = z;
    if (unk16C != 0) {
        // On the floor, it's pushed a little along its gravity
        if (sqrtf(unk15C.z * unk15C.z + unk15C.x * unk15C.x + unk15C.y * unk15C.y) > 0.001f) {
            RwV3d g = unk15C;
            fn_normalize(&g);
            unk80.unk30.x = x + g.x * 0.01f;
            unk80.unk30.y = y + g.y * 0.01f;
            unk80.unk30.z = z + g.z * 0.01f;
        }
    }
}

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

void Struct_800331EC::fn_8003584C(float dt) {
    // NON-MATCHING: register moves; register allocation (integer and float) (1 more instruction than the original)
    // Moves it by its velocity and the impulse it's been given
    float x = unk80.unk30.x;
    float y = unk80.unk30.y;
    float z = unk80.unk30.z;
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    m.unk30.x = 0.0f;
    m.unk30.y = 0.0f;
    m.unk30.z = 0.0f;
    fn_moveLocal(&m, &unk130);
    fn_moveLocal(&m, &unk1BC);
    unk130.y = 0.0f;
    unk150.y += unk1BC.y;
    unk1BC.y = 0.0f;
    fn_80094840(&m);
    fn_moveLocal(&m, &unk130);
    fn_moveLocal(&m, &unk1BC);
    // The floor's grip takes some of its velocity
    float grip = unk140 * unk13C;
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
    Struct_80007C74 moved(x, y, z);
    moved += push * dt;
    unk80.unk30.x = moved.x;
    unk80.unk30.y = moved.y;
    unk80.unk30.z = moved.z;
    fn_80036088(dt);
    Struct_80030D80* c = Struct_80023F8C::unk4->unk2C;
    unk148 += dt;
    if (unk148 > 5.0f) {
        // Every few seconds, squares its axes up again
        unk148 -= 5.0f;
        Struct_80007C74 scale;
        fn_80094F10(&unk80, &scale);
        fn_80094B58((Struct_80007BC8*)&unk80, 0);
        Struct_80007C74 at(unk80.unk20);
        Struct_80007C74 up(unk80.unk10);
        fn_normalize(at);
        fn_normalize(up);
        RwV3d right;
        right.y = up.z * at.x - up.x * at.z;
        right.x = up.y * at.z - up.z * at.y;
        right.z = up.x * at.y - up.y * at.x;
        unk80.unk0 = right;
        unk80.unk10.x = at.y * right.z - at.z * right.y;
        unk80.unk10.y = at.z * right.x - at.x * right.z;
        unk80.unk10.z = at.x * right.y - at.y * right.x;
        unk80.unk20.x = at.x;
        unk80.unk20.y = at.y;
        unk80.unk20.z = at.z;
        fn_scaleAxes(&unk80, &scale);
    }
    if (c != 0) {
        if (unk1BB || unk80.unk30.x != unk50.x || unk80.unk30.y != unk50.y ||
            unk80.unk30.z != unk50.z) {
            c->fn_80030BD8(&unk80, true, false);
        } else {
            // It hasn't moved, so there's nothing to collide with
            unk1BA = false;
            unk80.unkC &= ~0x20000;
            RwFrameTransform(Struct_80023F8C::unk4->unk6C, &unk80, 0);
        }
    } else {
        unk80.unkC &= ~0x20000;
        RwFrameTransform(Struct_80023F8C::unk4->unk6C, &unk80, 0);
    }
    RwMatrix* ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
    unk17C = unk80.unk30;
    unk17C.x -= ltm->unk30.x;
    unk17C.y -= ltm->unk30.y;
    unk17C.z -= ltm->unk30.z;
}

void Struct_800331EC::fn_80036088(float dt) {
    // NON-MATCHING: register moves, loads and stores; register allocation (integer and float) (2 fewer instructions than the original)
    // Moves it by its animation's root motion (and turn) when the flags say so
    float x = unk80.unk30.x;
    float y = unk80.unk30.y;
    float z = unk80.unk30.z;
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    if (unk3C & 0x10) {
        if (anim != 0) {
            x -= unk5C.x;
            y -= unk5C.y;
            z -= unk5C.z;
            anim->fn_8001C1EC();
            if (unk144 < 2) {
                unk5C.x = anim->Struct_8001BF64::unk14;
                unk5C.y = anim->Struct_8001BF64::unk18;
                unk5C.z = anim->Struct_8001BF64::unk1C;
            }
            Struct_80031DC8_Matrix m = unk80;
            m.unk30.x = 0.0f;
            m.unk30.y = 0.0f;
            m.unk30.z = 0.0f;
            float vy = unk5C.y;
            float vx = unk5C.x;
            float vz = unk5C.z;
            unk5C.x = vx * m.unk0.x + vy * m.unk10.x + vz * m.unk20.x + m.unk30.x;
            unk5C.y = vx * m.unk0.y + vy * m.unk10.y + vz * m.unk20.y + m.unk30.y;
            unk5C.z = vx * m.unk0.z + vy * m.unk10.z + vz * m.unk20.z + m.unk30.z;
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
        unk5C.x = anim->Struct_8001BF64::unk14;
        unk5C.y = anim->Struct_8001BF64::unk18;
        unk5C.z = anim->Struct_8001BF64::unk1C;
    }
    if ((unk3C & 0x20) && (anim = Struct_80023F8C::unk4->unk30) != 0 &&
        (anim->Struct_8001BF64::unk2C & 2)) {
        anim->fn_8001C1EC();
        unk68.imag.x = anim->Struct_8001BF64::unk30;
        unk68.imag.y = anim->Struct_8001BF64::unk34;
        unk68.imag.z = anim->Struct_8001BF64::unk38;
        unk68.real = anim->Struct_8001BF64::unk3C;
        Struct_80031DC8_Matrix r;
        fn_80093DFC(&r, &unk68);
        unk80.unk30.x = 0.0f;
        unk80.unk30.y = 0.0f;
        unk80.unk30.z = 0.0f;
        fn_800953D0(&unk80, &r);
    }
    unk80.unk30.x = x;
    unk80.unk30.y = y;
    unk80.unk30.z = z;
}

void Struct_800331EC::fn_80036360(float dt) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, register moves, comparisons, float arithmetic, integer arithmetic; register allocation (integer and float), stack layout (8 fewer instructions than the original)
    // Stands it on the floor it's touching (or lets it fall), taking the floor's tint and grip,
    // slowing it on slopes and sliding it down steep ones
    unk174 = 1.0f;
    unk178 = 1.0f;
    unk169 = false;
    if (unk16C > 0) {
        unk16C--;
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80030D80* part = o->unk2C;
    if (part != 0 && part->unk18 && o->unk10) {
        Struct_80009DAC* c = part->unk14;
        bool squashed = false;
        Struct_80009DAC* floor = c->unk78;
        if (c->unk10 == 4 && (c->unk9C & 8) == 8) {
            squashed = true;
        }
        bool falls = true;
        bool landed = false;
        // Whether it's moving along its gravity
        Struct_80007C74 gdir(unk15C);
        float gl = sqrtf(gdir.fn_lengthSq());
        if (gl > 0.001f) {
            gdir *= 1.0f / gl;
            Struct_80007C74 vdir(unk150);
            float vl = sqrtf(vdir.fn_lengthSq());
            if (vl > 0.001f) {
                vdir *= 1.0f / vl;
                if (gdir.x * vdir.x + gdir.y * vdir.y + gdir.z * vdir.z > -0.01f) {
                    landed = true;
                }
            }
        }
        if (floor != 0 && landed) {
            landed = true;
            Struct_80007C74 n(c->unk7C);
            fn_normalize(n);
            Struct_8000DBA0 poly;
            if (floor->fn_8000A5D4(c->unk92, &poly)) {
                unk1EC[0] = poly.unk1C.bytes[0] / 255.0f;
                unk1EC[1] = poly.unk1C.bytes[1] / 255.0f;
                unk1EC[2] = poly.unk1C.bytes[2] / 255.0f;
                unk1EC[3] = poly.unk1C.bytes[3] / 255.0f;
                Struct_8001EBCC_Material* surface = Struct_80023F8C::unk4->unk50->unk58->fn_8001F7B8(poly.unk14);
                if (surface != 0) {
                    if (fabsf(surface->unkC - unk13C) > 0.01f) {
                        fn_vtD8(surface->unkC);
                    }
                } else {
                    fn_vtD8(1.0f);
                }
            }
            // How steep the floor is
            Struct_80007C74 g(unk15C);
            fn_normalize(g);
            float cosA = -g.z * n.z + (-g.x * n.x + -g.y * n.y);
            if (cosA > 1.0f) {
                cosA = 1.0f;
            }
            float slope = acos(cosA);
            Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
            m.unk30.x = 0.0f;
            m.unk30.y = 0.0f;
            m.unk30.z = 0.0f;
            fn_800953D0(&m, &unkF0);
            fn_80094840(&m);
            float fy = m.unk30.y + (n.z * m.unk20.y + (n.x * m.unk0.y + n.y * m.unk10.y));
            unk178 = n.y;
            float fz = m.unk30.z + (n.z * m.unk20.z + (n.x * m.unk0.z + n.y * m.unk10.z));
            float up = fy;
            if (up > 1.0f) {
                up = 1.0f;
            }
            if (up < 0.96f && up > 0.5f) {
                // Walking up a slope slows it
                float len = sqrtf(fz * fz + (fy * fy + 0.0f));
                if (len > 0.001f) {
                    if (0.0f == len) {
                        fz = 0.0f;
                    }
                    fz = fz * (1.0f / len);
                    if (fz < 0.0f) {
                        unk174 = 0.9f * fz + 1.0f;
                    }
                }
            }
            if (slope > unk170 && !squashed) {
                // Too steep to stand on
                landed = false;
                unk130.x = 0.0f;
                unk130.y = 0.0f;
                unk130.z = 0.0f;
                RwMatrix* ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
                if (ltm->unk20.x * n.x + ltm->unk20.y * n.y + ltm->unk20.z * n.z < 0.0f) {
                    unk169 = true;
                }
            } else if (fn_vtE0() < 1.0f) {
                // Slides down it
                n.y = 0.0f;
                float s = dt * sqrtf(unk15C.z * unk15C.z + unk15C.x * unk15C.x + unk15C.y * unk15C.y);
                float k = 0.25f * dt;
                unk130.x += n.x * s * k;
                unk130.y += n.y * s * k;
                unk130.z += n.z * s * k;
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
                float s = fn_length(unk1BC);
                float f = unk1C8 * dt;
                if (s > f) {
                    fn_normalize(&unk1BC);
                    unk1BC.x *= s - f;
                    unk1BC.y *= s - f;
                    unk1BC.z *= s - f;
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
            Struct_80007C74 vel(unk150);
            vel += grav * dt;
            unk150.x = vel.x;
            unk150.y = vel.y;
            unk150.z = vel.z;
            Struct_80007C74 pos(unk80.unk30);
            pos += vel * dt;
            unk80.unk30.x = pos.x;
            unk80.unk30.y = pos.y;
            unk80.unk30.z = pos.z;
        }
    }
}

void Struct_800331EC::fn_800371E0(float dt) {
    // NON-MATCHING: float loads and stores; register allocation (integer and float), stack layout (1 fewer instruction than the original)
    if (!unk1E9) {
        return;
    }
    if (unk16C == 0) {
        if (0.0f == unk20C) {
            // Looks at the floor's tint every half second
            Struct_80021F3C* o = Struct_80023F8C::unk4;
            if (o->unk5C != 0) {
                Struct_80009DAC* c = o->unk60[0]->unk30;
                if (c != 0) {
                    Struct_80007C74 down(unk50.x, unk50.y - 4.0f, unk50.z);
                    Struct_8000A870 hit;
                    Struct_8000DBA0 poly;
                    if (c->fn_8000A5BC((const Struct_80007C74*)&unk50, &down, &hit) &&
                        c->fn_8000A5D4(hit.unk1C, &poly)) {
                        unk1EC[0] = poly.unk1C.bytes[0] / 255.0f;
                        unk1EC[1] = poly.unk1C.bytes[1] / 255.0f;
                        unk1EC[2] = poly.unk1C.bytes[2] / 255.0f;
                        unk1EC[3] = poly.unk1C.bytes[3] / 255.0f;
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

void Struct_800331EC::fn_80037388(float dt) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, register moves, loads and stores, float arithmetic, branch layout; register allocation (integer and float), stack layout (37 fewer instructions than the original)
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
        ((c = part->unk14)->unk9C & 1) == 1) {
        // Something pushed it: it's pushed away
        c->unk9C &= ~1;
        RwMatrix* ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
        RwV3d d;
        d.x = ltm->unk30.x - unk50.x;
        d.y = 0.0f;
        d.z = ltm->unk30.z - unk50.z;
        float moved = sqrtf(d.z * d.z + d.x * d.x + d.y * d.y);
        if (moved > 0.01f) {
            ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
            unk1D0.x = unk50.x - ltm->unk30.x;
            unk1D0.y = unk50.y - ltm->unk30.y;
            unk1D0.z = unk50.z - ltm->unk30.z;
            unk1D0.y = 0.0f;
            float inv = 1.0f / unk1A0;
            unk1D0.x *= inv;
            unk1D0.y *= inv;
            unk1D0.z *= inv;
            if (0.0f < unk1DC.x && unk1DC.x < moved / unk1A0) {
                Struct_80007C74 v(unk1D0);
                float speed = sqrtf(v.z * v.z + v.x * v.x + v.y * v.y);
                fn_normalize(&v);
                v.x = v.x * unk1DC.y * speed;
                v.z = v.z * unk1DC.y * speed;
                v.y = unk1DC.z * speed;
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
        m.unk30.x = 0.0f;
        m.unk30.y = 0.0f;
        m.unk30.z = 0.0f;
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
            RwV3d n;
            n.x = unk80.unk30.x - c->unk30.x;
            n.y = unk80.unk30.y - c->unk30.y;
            n.z = unk80.unk30.z - c->unk30.z;
            Struct_80031DC8_Matrix m2 = Struct_80023F8C::unk4->unk6C->unk10;
            m2.unk30.x = 0.0f;
            m2.unk30.y = 0.0f;
            m2.unk30.z = 0.0f;
            fn_moveLocal(&m2, &n);
            fn_80094840(&m2);
            n.y = 0.0f;
            float len = sqrtf(n.z * n.z + (n.x * n.x + n.y * n.y));
            if (len > 0.01f) {
                float inv = 1.0f / len;
                n.y *= inv;
                n.x *= inv;
                n.z *= inv;
                RwMatrix* ltm = &(Struct_80023F8C::unk4->unk6C->unk10);
                if (unk1A4 < n.z * ltm->unk20.z + (n.x * ltm->unk20.x + n.y * ltm->unk20.y)) {
                    unk1A8 = true;
                    unk130.x = 0.0f;
                    unk130.y = 0.0f;
                    unk130.z = 0.0f;
                }
                float s = sqrtf(unk1BC.z * unk1BC.z + unk1BC.x * unk1BC.x + unk1BC.y * unk1BC.y);
                if (s > 0.001f) {
                    // Its impulse bounces off what it hit
                    RwV3d i = unk1BC;
                    fn_normalize(&i);
                    float k = 2.0f * (i.z * n.z + (i.x * n.x + i.y * n.y)) * s;
                    unk1BC.x -= n.x * k;
                    unk1BC.y -= n.y * k;
                    unk1BC.z -= n.z * k;
                    unk1BC.x *= unk1CC;
                    unk1BC.y *= unk1CC;
                    unk1BC.z *= unk1CC;
                }
            }
        }
        unk188.x /= unk1A0;
        unk188.y /= unk1A0;
        unk188.z /= unk1A0;
    }
    unk1A0 = dt;
}

void Struct_800331EC::fn_800380A8(const Struct_80007C74* target) {
    // NON-MATCHING: loads and stores, comparisons, integer arithmetic, branch layout; register allocation (integer and float) (5 fewer instructions than the original)
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80062440* w = o->unk50->unk5C;
    if (w == 0) {
        return;
    }
    Struct_8006E550* room = 0;
    if (o->unk5C > 0) {
        room = o->unk60[0];
    }
    int to = w->fn_800626D4((const Struct_80007C74*)target, 0, -1, true);
    if (to == unk214 && unk220.unk10 != 0 && unk218 >= 0 && unk220.unk10->unk4 != 0) {
        return;
    }
    unk214 = to;
    // Starts from where it is on its path (or the waypoint nearest it)
    int from = -1;
    Struct_80009A94<unsigned long>* path = unk220.unk10;
    if (path != 0 && unk218 >= 0 && path->unk4 != 0) {
        from = path->unk0[unk218];
    }
    if (unk21C && path == 0) {
        fn_waypoints(this)->fn_8006304C(&unk220);
    }
    if (unk220.unk10 != 0) {
        fn_waypoints(this)->fn_8006307C(&unk220);
        unk220.unk10 = 0;
    }
    RwMatrix* m = &(Struct_80023F8C::unk4->unk6C->unk10);
    Struct_80007C74 pos(m->unk30.x, m->unk30.y, m->unk30.z);
    if (from == -1) {
        from = fn_waypoints(this)->fn_800626D4(&pos, room, -1, true);
    }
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

// IMoveBiPedSetTargetWaypoint(name)
int fn_80038418(gmThread* a_thread) {
    // NON-MATCHING: register allocation
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_STRING_PARAM(name, 0);
        Struct_80062440* w = o->unk50->unk5C;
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

// IMoveBiPedSetTargetNear(point, distance = 0): the point the given distance short of point
int fn_80038520(gmThread* a_thread) {
    // NON-MATCHING: stack layout
    GM_CHECK_NUM_PARAMS(2);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, p, 0);
        float dist = a_thread->ParamFloat(1, 0.0f);
        Struct_80007C74 v(o->unk6C->unk10.unk30);
        v -= *p;
        float len = sqrtf(v.fn_lengthSq());
        if (0.0f == len) {
            v.z = v.y = v.x = 0.0f;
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

// IMoveBiPedSetTargetInFront(object, distance = 0): the point the given distance in front of it
int fn_80038804(gmThread* a_thread) {
    // NON-MATCHING: float loads and stores; float register allocation, stack layout (3 more instructions than the original)
    GM_CHECK_NUM_PARAMS(2);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        float dist = a_thread->ParamFloat(1, 0.0f);
        GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, other, 0);
        RwMatrix* m = &other->unk6C->unk10;
        Struct_80007C74 target = Struct_80007C74(m->unk30);
        target += Struct_80007C74(m->unk20) * dist;
        fn_biped(o)->fn_vt8C(&target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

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

// IMoveBiPedStopped(): whether it's stopped
int fn_80038D9C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3) && fn_biped(o)->fn_vt50() == 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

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

// IMoveBiPedApplyPhysicsImpulseObject(name, strength): pushes it away from the named object
int fn_8003912C(gmThread* a_thread) {
    // NON-MATCHING: float loads and stores; register allocation (integer and float), stack layout (3 fewer instructions than the original)
    GM_CHECK_FLOAT_PARAM(strength, 1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80021F3C* from = o->unk50->fn_8005E4E0(name);
    if (o != 0 && from != 0 && fn_80032788(o, 3)) {
        RwV3d* pos = &o->unk6C->unk10.unk30;
        RwV3d* fromPos = &from->unk6C->unk10.unk30;
        Struct_80007C74 d(pos->x - fromPos->x, pos->y - fromPos->y, pos->z - fromPos->z);
        if (sqrtf(d.fn_lengthSq()) > 0.001f) {
            float len = sqrtf(d.fn_lengthSq());
            if (0.0f == len) {
                d.z = d.y = d.x = 0.0f;
            } else {
                d *= 1.0f / len;
            }
            d *= strength;
            fn_biped(o)->fn_vt128(&d);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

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

// IMoveBiPedStopPhysics(): stops it, and returns the velocity it had
int fn_800395C0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        float v[3];
        RwV3d* a = fn_biped(o)->fn_vt100();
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

// IMoveBiPedEnablePathSearching(on)
int fn_80039864(gmThread* a_thread) {
    // NON-MATCHING: branch layout
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 3)) {
        GM_CHECK_INT_PARAM(on, 0);
        if (on == 0) {
            fn_biped(o)->fn_vt6C(0x80);
        } else {
            fn_biped(o)->fn_vt64(0x80);
        }
        fn_stopPathOf(o);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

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

void fn_80039C38(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_803938A0, 19);
}
