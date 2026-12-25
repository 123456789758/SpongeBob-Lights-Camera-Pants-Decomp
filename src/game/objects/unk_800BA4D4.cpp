// The file name is made up (the original's isn't known).
// The particle follower's effect part (it puts the emitters where the object they follow is), the
// functions the scripts use to set and get the wind (SetWind, GetWind), and the wind object: it
// holds a direction and a speed that wander about a little, and its part makes streaks and drops of
// rain, moves them with the wind and draws them as lines and quads facing the camera.
// The names are made up.
// NON-MATCHING: 4 functions
#include "game/objects/unk_800BA4D4.h"
#include "game/rendering/unk_800AD704.h"
#include "game/objects/unk_800B962C.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include "game/players/unk_800BCC78.h"

// unk_80020014.cpp: how many milliseconds the game has run for, and how long this step is
extern unsigned int lbl_804E6784;

extern "C" {
RwMatrix* RwMatrixOrthoNormalize(RwMatrix* out, const RwMatrix* in);
RwMatrix* RwMatrixRotate(RwMatrix* m, const RwV3d* axis, float angle, int combine);
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in, const RwMatrix* m);
}

inline Struct_80007C74::Struct_80007C74() {}

// The least a time between streaks, a streak's life and its number of points can be, the range of
// each part of its colour, and the least a drop's life can be
#pragma explicit_zero_data on
float lbl_804E5710 = 0.0f;
float lbl_804E5714 = 0.0f;
#pragma explicit_zero_data off
unsigned int lbl_804E5718 = 2;
#pragma explicit_zero_data on
unsigned int lbl_804E571C = 0;
#pragma explicit_zero_data off
unsigned int lbl_804E5720 = 255;
#pragma explicit_zero_data on
unsigned int lbl_804E5724 = 0;
#pragma explicit_zero_data off
unsigned int lbl_804E5728 = 255;
#pragma explicit_zero_data on
unsigned int lbl_804E572C = 0;
#pragma explicit_zero_data off
unsigned int lbl_804E5730 = 255;
#pragma explicit_zero_data on
unsigned int lbl_804E5734 = 0;
#pragma explicit_zero_data off
unsigned int lbl_804E5738 = 255;
#pragma explicit_zero_data on
float lbl_804E573C = 0.0f;
#pragma explicit_zero_data off

// The bigger of two, and x kept between lo and hi
static inline float fn_max(const float& a, const float& b) {
    // NON-MATCHING: first draft
    return a > b ? a : b;
}
static inline unsigned int fn_max(const unsigned int& a, const unsigned int& b) {
    // NON-MATCHING: first draft
    return a > b ? a : b;
}
static inline unsigned int fn_clamp(const unsigned int& x, const unsigned int& lo, const unsigned int& hi) {
    // NON-MATCHING: first draft
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// Makes v a unit vector (one with no length is left as zero), and gives how long it was
static inline float fn_normalize(RwV3d* v) {
    // NON-MATCHING: first draft
    float len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        float inv = 1.0f / len;
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
    return len;
}

// The renderer's pass for primitives in the world
static inline Struct_801788E0* fn_worldPass() {
    // NON-MATCHING: first draft
    return static_cast<Struct_801788E0*>(fn_80176014()->unk0.unk0[6]);
}

// 0x800BCC50
// The wind object's type
unsigned int Struct_800BA4D4::fn_vt44() {
    return 0x29;
}

// 0x800BA4D4
// Made as a wind object
Struct_800BA4D4::Struct_800BA4D4(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
}

// 0x800BA51C
Struct_800BA4D4::~Struct_800BA4D4() {
}

// 0x800BA584
// Sets it up from its data: the wind's settings are copied, the wind in the world's space is
// worked out from the first one, and its part is made
bool Struct_800BA4D4::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800BA4D4_Data* d = static_cast<Struct_800BA4D4_Data*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    memcpy(&unk88, &d->unk60, sizeof(unk88));
    unk70 = unk88.unkC;
    RwV3dTransformVector((RwV3d*)&unk7C, (RwV3d*)&unk70, RwFrameGetLTM(unk6C));
    unk88.unk40.alpha = unk88.unk44;
    unk88.unk48.alpha = unk88.unk4C;
    fn_80022A30();
    unk38 = fn_800BAB28(this, 0);
    fn_800BA69C();
    return true;
}

// 0x800BA630
// Finds the texture the drops are drawn with
void Struct_800BA4D4::fn_vt0C() {
    static_cast<Struct_800BAB28*>(unk38)->unk4C = 0;
    if (unk88.unk50 != 0 && *unk88.unk50 != 0) {
        Struct_8006784C* r = fn_8006784C(unk88.unk50);
        if (r != 0) {
            static_cast<Struct_800BAB28*>(unk38)->unk4C = static_cast<int*>(r->fn_80067BF0());
        }
    }
    fn_800BA69C();
}

// 0x800BA69C
// Moves the wind about with the time: its direction shifts, and it gusts between its weakest and
// its strongest (each if it's set to)
void Struct_800BA4D4::fn_800BA69C() {
    // NON-MATCHING: first draft
    if (unk88.unk24 || unk88.unk25 || unk88.unkC.x != 0.0f || unk88.unkC.y != 0.0f || unk88.unkC.z != 0.0f) {
        const float phi = 1.618f;
        float time = 0.001f * lbl_804E6784;
        float slow = 0.1f * (float)sin(0.01f * time);
        float min = unk88.unk1C;
        float max = unk88.unk20;
        float phase = 0.1f * (time * slow);
        float angle = 0.3f * phase;
        float a = cos(angle);
        float b = cos(phi * angle);
        float speed;
        if (unk88.unk25) {
            float gust = 2.0f * (phase + slow);
            float c = cos(phi * gust);
            float s = sin(gust);
            speed = 0.25f * (max - min) * ((1.0f + s) + (1.0f + c)) + min;
        } else {
            speed = sqrtf(unk70.fn_lengthSq());
        }
        float dx = slow * (float)sin(phase * a + b);
        float dz = slow * (float)cos(phi * (phase * b) - a);
        Struct_80007C74 dir(unk70.x, 0.0f, unk70.z);
        if (unk88.unk24) {
            dir.x += dx;
            dir.z += dz;
        }
        fn_normalize((RwV3d*)&dir);
        dir *= speed;
        unk70.x = dir.x;
        unk70.z = dir.z;
        RwV3dTransformVector((RwV3d*)&unk7C, (RwV3d*)&unk70, RwFrameGetLTM(unk6C));
    }
}

// 0x800BAB28
// Makes the wind object's part, with no streaks or drops yet
Struct_800BAB28* fn_800BAB28(Struct_800BA4D4* o, int x) {
    Struct_800BAB28* part = new (fn_800959F4(sizeof(Struct_800BAB28), 0)) Struct_800BAB28;
    part->unk3C = o;
    part->unk48 = 0.0f;
    part->unk4C = 0;
    part->unk58 = 0.0f;
    part->unk5C = 0;
    return part;
}

// 0x800BABC0
// Frees the streaks' points, and releases it
void Struct_800BAB28::fn_vt0C() {
    for (Struct_800BAB28_List<Struct_800BB0F0_Streak>::Iterator s(unk40.unk4); s.unk0 != 0; s.fn_prev()) {
        fn_80095A24(s->unk10);
    }
    this->~Struct_800BAB28();
    fn_80095A24(this);
}

// 0x800BAC34
// The lists free the streaks and the drops
Struct_800BAB28::~Struct_800BAB28() {
}

// 0x800BAD24
// Where a streak starts: somewhere around the camera's player, spread across the wind's
// (horizontal) direction by a and along it by c, up to b high
void Struct_800BA4D4::fn_800BAD24(Struct_80007C74* out, float a, float b, float c) {
    Struct_80007C74 dir(unk7C.x, 0.0f, unk7C.z);
    float len = sqrtf(fn_dot(dir, dir));
    if (len == 0.0f) {
        dir.x = dir.y = dir.z = 0.0f;
    } else {
        dir *= 1.0f / len;
    }
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    Struct_80007C74 side = fn_cross(dir, up);
    out->x = 0.5f * (-dir.x * unk88.unk0);
    out->y = unk88.unk4 * fn_randRange(0.0f, b);
    out->z = 0.5f * (-dir.z * unk88.unk8);
    *out += side * (0.5f * unk88.unk0 * fn_randRange(-a, a));
    *out += dir * (0.5f * unk88.unk8 * fn_randRange(-a, c));
    Struct_80023FF8* camera = lbl_804E6A18 != 0 ? lbl_804E6A18->fn_8010C1A0() : 0;
    const RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
    // The height is that of what the camera follows (a bit below the camera if it follows nothing)
    Struct_80007C74 target;
    target.y = ltm->unk30.y - 2.0f;
    camera->fn_80025AB4(&target, 0.0f);
    out->x += ltm->unk30.x;
    out->y += target.y;
    out->z += ltm->unk30.z;
}

// 0x800BB0F0
// Makes new streaks as the timer runs out, and ages and moves the ones there are
void Struct_800BAB28::fn_800BB0F0() {
    if (0.0f != unk3C->unk88.unk28) {
        float dt = lbl_804E678C;
        unk48 -= dt;
        if (unk48 <= 0.0f) {
            unk48 = fn_randRange(unk3C->unk88.unk30 - 0.5f * unk3C->unk88.unk34,
                                 unk3C->unk88.unk30 + 0.5f * unk3C->unk88.unk34);
            unk48 = fn_max(unk48, lbl_804E5710);
            Struct_800BAB28_List<Struct_800BB0F0_Streak>::Node* s = unk40.fn_add();
            s->unk0 = 0.0f;
            s->unk4 = fn_randRange(unk3C->unk88.unk28 - 0.5f * unk3C->unk88.unk2C,
                                   unk3C->unk88.unk28 + 0.5f * unk3C->unk88.unk2C);
            s->unk4 = fn_max(s->unk4, lbl_804E5714);
            s->unk8 = 1.0f / s->unk4;
            Struct_80007C74 start;
            unk3C->fn_800BAD24(&start, 1.0f, 1.0f, 0.3f);
            s->unkC = unk3C->unk88.unk38 + rand() % unk3C->unk88.unk3C;
            s->unkC = fn_max(s->unkC, lbl_804E5718);
            s->unk10 = (Struct_80007C74*)fn_800959F4(s->unkC * sizeof(Struct_80007C74), 0);
            for (unsigned int i = 0; i < s->unkC; i++) {
                s->unk10[i] = start;
            }
            unsigned int r = unk3C->unk88.unk40.red;
            unsigned int g = unk3C->unk88.unk40.green;
            unsigned int b = unk3C->unk88.unk40.blue;
            unsigned int a = unk3C->unk88.unk40.alpha;
            if (unk3C->unk88.unk48.red != 0) {
                r += rand() % (unk3C->unk88.unk48.red >> 1);
            }
            if (unk3C->unk88.unk48.green != 0) {
                g += rand() % (unk3C->unk88.unk48.green >> 1);
            }
            if (unk3C->unk88.unk48.blue != 0) {
                b += rand() % (unk3C->unk88.unk48.blue >> 1);
            }
            if (unk3C->unk88.unk48.alpha != 0) {
                a += rand() % (unk3C->unk88.unk48.alpha >> 1);
            }
            s->unk14.red = fn_clamp(r, lbl_804E571C, lbl_804E5720);
            s->unk14.green = fn_clamp(g, lbl_804E5724, lbl_804E5728);
            s->unk14.blue = fn_clamp(b, lbl_804E572C, lbl_804E5730);
            s->unk14.alpha = fn_clamp(a, lbl_804E5734, lbl_804E5738);
        }
        for (Struct_800BAB28_List<Struct_800BB0F0_Streak>::Iterator s(unk40.unk4); s.unk0 != 0; s.fn_prev()) {
            s->unk0 += dt;
            if (s->unk0 >= s->unk4) {
                fn_80095A24(s->unk10);
                unk40.fn_erase(s);
            } else {
                // Each point goes where the one before it was, and the first moves with the wind
                for (unsigned int i = s->unkC; --i != 0;) {
                    s->unk10[i] = s->unk10[i - 1];
                }
                s->unk10[0].x += unk3C->unk7C.x * dt;
                s->unk10[0].y += unk3C->unk7C.y * dt;
                s->unk10[0].z += unk3C->unk7C.z * dt;
            }
        }
    }
}

// Sets a vertex's place, colour and texture coordinates
static inline void fn_setPosition(Struct_800A14C0_Vertex3D* v, float x, float y, float z) {
    // NON-MATCHING: first draft
    v->unk0.x = x;
    v->unk0.y = y;
    v->unk0.z = z;
}
static inline void fn_setColour(Struct_800A14C0_Vertex3D* v, unsigned char r, unsigned char g, unsigned char b,
                                unsigned char a) {
    // NON-MATCHING: first draft
    v->unk18.red = r;
    v->unk18.green = g;
    v->unk18.blue = b;
    v->unk18.alpha = a;
}
static inline void fn_setUV(Struct_800A14C0_Vertex3D* v, float tu, float tv) {
    // NON-MATCHING: first draft
    v->unk1C = tu;
    v->unk20 = tv;
}

// 0x800BB60C
// Draws the streaks as lines from their newest point to their oldest, clear at that end, that fade
// as they get old
void Struct_800BAB28::fn_800BB60C() {
    // NON-MATCHING: first draft
    if (0.0f != unk3C->unk88.unk28) {
        if (unk40.fn_count() != 0) {
            Struct_801788E0* pass = fn_worldPass();
            // No texture, both sides drawn, blended (source alpha, inverse source alpha)
            pass->fn_80178CFC(1, 0);
            pass->fn_80178CFC(0x14, 1);
            pass->fn_80178CFC(0xA, 5);
            pass->fn_80178CFC(0xB, 6);
            pass->fn_80178CFC(0xC, 1);
            for (Struct_800BAB28_List<Struct_800BB0F0_Streak>::Iterator s(unk40.unk0); s.unk0 != 0; s.fn_next()) {
                Struct_800A14C0_Vertex3D* v = pass->fn_80178D84(1, 2, 0x18);
                float fade = cos(1.5707964f * s->unk0 * s->unk8);
                float scale = fade * (float)exp(1.0f - fade);
                const unsigned char alpha = s->unk14.alpha * scale;
                Struct_80007C74 first = s->unk10[0];
                v[0].unk0.x = first.x;
                v[0].unk0.y = first.y;
                v[0].unk0.z = first.z;
                unsigned char r = s->unk14.red;
                unsigned char g = s->unk14.green;
                unsigned char b = s->unk14.blue;
                v[0].unk18.red = r;
                v[0].unk18.green = g;
                v[0].unk18.blue = b;
                v[0].unk18.alpha = alpha;
                Struct_80007C74 last = s->unk10[s->unkC - 1];
                v[1].unk0.x = last.x;
                v[1].unk0.y = last.y;
                v[1].unk0.z = last.z;
                r = s->unk14.red;
                g = s->unk14.green;
                b = s->unk14.blue;
                v[1].unk18.red = r;
                v[1].unk18.green = g;
                v[1].unk18.blue = b;
                v[1].unk18.alpha = 0;
            }
        }
    }
}

// 0x800BB834
// Gets it ready to draw: steps the wind and the streaks and drops, and draws them
bool Struct_800BAB28::fn_vt44() {
    if (unk2C_80) {
        unk3C->fn_800BA69C();
        fn_800BB0F0();
        fn_800BB60C();
        fn_800BB8A0();
        fn_800BBEF0();
    }
    return Struct_80042090::fn_vt44();
}

// 0x800BB8A0
// Makes a new lot of drops round a point as the timer runs out, and ages and moves the ones there are
void Struct_800BAB28::fn_800BB8A0() {
    if (unk4C == 0 || unk3C->unk88.unk64 == 0.0f) {
        return;
    }
    float dt = lbl_804E678C;
    unk58 -= dt;
    if (unk58 <= 0.0f) {
        float period = 5.0f * (1.0f - unk3C->unk88.unk64);
        unk58 = fn_randRange(0.8f * period, 1.2f * period);
        float life = fn_randRange(unk3C->unk88.unk54 - 0.5f * unk3C->unk88.unk58,
                                  unk3C->unk88.unk54 + 0.5f * unk3C->unk88.unk58);
        int count = (int)(10.0f * (unk3C->unk88.unk68 + fn_randRange(0.0f, 0.1f)));
        Struct_80007C74 pos;
        unk3C->fn_800BAD24(&pos, 1.0f, unk3C->unk88.unk6C, 0.3f);
        pos.y -= 0.5f * unk3C->unk88.unk5C;
        float spread = fn_randRange(0.1f * unk3C->unk88.unk5C, 2.0f * unk3C->unk88.unk5C);
        for (int i = 0; i < count; i++) {
            Struct_800BAB28_List<Struct_800BB8A0_Drop>::Node* d = unk50.fn_add();
            d->unk18 = 0.0f;
            d->unk1C = fn_randRange(life - 0.5f, life + 0.5f);
            d->unk1C = fn_max(lbl_804E573C, d->unk1C);
            d->unk20 = 1.0f / d->unk1C;
            d->unk24 = fn_randRange(unk3C->unk88.unk5C - 0.5f * unk3C->unk88.unk60,
                                    unk3C->unk88.unk5C + 0.5f * unk3C->unk88.unk60);
            d->unk0 = pos;
            d->unk0.x += fn_randRange(-spread, spread);
            d->unk0.y += fn_randRange(-spread, spread);
            d->unk0.z += fn_randRange(-spread, spread);
            d->unkC = unk3C->unk7C * fn_randRange(0.9f, 1.1f);
            d->unk28 = fn_randRange(-3.1415927f, 3.1415927f);
            d->unk2C = fn_randRange(-1.5707964f, 1.5707964f);
        }
        unk5C += count;
    }
    for (Struct_800BAB28_List<Struct_800BB8A0_Drop>::Iterator d(unk50.unk4); d.unk0 != 0; d.fn_prev()) {
        d->unk18 += dt;
        if (d->unk18 >= d->unk1C) {
            unk50.fn_erase(d);
            unk5C--;
        } else {
            d->unk0 += d->unkC * dt;
            d->unk28 += d->unk2C;
        }
    }
}

// Fills in a corner of a drop's quad
static inline void fn_setVertex(Struct_800A14C0_Vertex3D* v, const Struct_80007C74& pos, unsigned char r,
                                unsigned char g, unsigned char b, unsigned char a, float tu, float tv) {
    // NON-MATCHING: first draft
    fn_setPosition(v, pos.x, pos.y, pos.z);
    fn_setColour(v, r, g, b, a);
    fn_setUV(v, tu, tv);
}

// 0x800BBEF0
// Draws the drops as quads that face the camera, turned by their angles, that fade in and out over
// their lives
void Struct_800BAB28::fn_800BBEF0() {
    // NON-MATCHING: first draft
    if (unk5C == 0 || unk4C == 0 || unk3C->unk88.unk64 == 0.0f) {
        return;
    }
    Struct_80023FF8* camera = lbl_804E6A18 != 0 ? lbl_804E6A18->fn_8010C1A0() : 0;
    const RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
    RwV3d axis = {0.0f, 0.0f, 1.0f};
    Struct_801788E0* pass = fn_worldPass();
    pass->fn_80178CFC(0xA, unk3C->unk88.unk78);
    pass->fn_80178CFC(0xB, unk3C->unk88.unk7C);
    pass->fn_80178CFC(0xC, 1);
    pass->fn_80178CFC(0x14, 1);
    pass->fn_80178CFC(1, *unk4C);
    unsigned short index = 0;
    unsigned short* indices;
    Struct_800A14C0_Vertex3D* v = pass->fn_80178E44(3, unk5C * 4, unk5C * 6, 0x19, &indices);
    unsigned char r = unk3C->unk88.unk70.red;
    unsigned char g = unk3C->unk88.unk70.green;
    unsigned char b = unk3C->unk88.unk70.blue;
    unsigned char alpha = unk3C->unk88.unk74;
    for (Struct_800BAB28_List<Struct_800BB8A0_Drop>::Iterator d(unk50.unk0); d.unk0 != 0; d.fn_next()) {
        float fade = sin(3.1415927f * (d->unk18 * d->unk20));
        float scale = fade * (float)exp(1.0f - fade);
        unsigned char a = alpha * scale;
        RwMatrix m;
        fn_800AD910(&m, (RwV3d*)&d->unk0, &ltm->unk30, &ltm->unk10);
        RwMatrixRotate(&m, &axis, d->unk28, 1);
        const Struct_80007C74& right = *(Struct_80007C74*)&m.unk0;
        const Struct_80007C74& up = *(Struct_80007C74*)&m.unk10;
        Struct_80007C74 corner0 = d->unk0 - right * d->unk24 + up * d->unk24;
        Struct_80007C74 corner1 = d->unk0 - right * d->unk24 - up * d->unk24;
        Struct_80007C74 corner2 = d->unk0 + right * d->unk24 + up * d->unk24;
        Struct_80007C74 corner3 = d->unk0 + right * d->unk24 - up * d->unk24;
        fn_setVertex(&v[0], corner0, r, g, b, a, 0.0f, 0.0f);
        fn_setVertex(&v[1], corner1, r, g, b, a, 0.0f, 1.0f);
        fn_setVertex(&v[2], corner2, r, g, b, a, 1.0f, 0.0f);
        fn_setVertex(&v[3], corner3, r, g, b, a, 1.0f, 1.0f);
        v += 4;
        indices[0] = index;
        indices[1] = index + 1;
        indices[2] = index + 2;
        indices[3] = index + 1;
        indices[4] = index + 3;
        indices[5] = index + 2;
        indices += 6;
        index += 4;
    }
}

// 0x800BC330
// SetWind(dir, speed, min, max): sets the wind's direction and speed, and how strong it is at its
// weakest and strongest
int fn_800BC330(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_800BA4D4* o = (Struct_800BA4D4*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        GM_CHECK_NUM_PARAMS(4);
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
        GM_CHECK_FLOAT_PARAM(speed, 1);
        GM_CHECK_FLOAT_PARAM(min, 2);
        GM_CHECK_FLOAT_PARAM(max, 3);
        Struct_800BA4D4_Settings settings = o->unk88;
        Struct_80007C74 dir = *v;
        fn_normalize((RwV3d*)&dir);
        Struct_80007C74 wind = dir * speed;
        o->unk7C = wind;
        RwMatrix inv;
        RwMatrixInvert((Struct_80007BC8*)&inv, (const Struct_80007BC8*)RwFrameGetLTM(o->unk6C));
        RwV3dTransformVector((RwV3d*)&o->unk70, (RwV3d*)&wind, &inv);
        fn_normalize((RwV3d*)&dir);
        settings.unkC = dir;
        settings.unk1C = min;
        settings.unk20 = max;
        o->unk88 = settings;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800BC9D0
// GetWind(): a table of the wind's direction and its speed
int fn_800BC9D0(gmThread* a_thread) {
    Struct_800BA4D4* o = (Struct_800BA4D4*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_80007C74 dir = o->unk7C;
        float speed = fn_normalize((RwV3d*)&dir);
        gmTableObject* table = a_thread->PushNewTable();
        table->Set(a_thread->GetMachine(), "dir", gmVariable(gmVector3_Create(a_thread->GetMachine(), &dir.x)));
        table->Set(a_thread->GetMachine(), "vel", gmVariable(speed));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800BCC20
// Registers the functions for the wind object
void fn_800BCC20(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803971F0, 2);
}

// The wind object's functions
gmFunctionEntry lbl_803971F0[] = {
    {"SetWind", fn_800BC330},
    {"GetWind", fn_800BC9D0},
};
