// The file name is made up (the original's isn't known).
// A rope (unk_80011A9C.h): points joined by links of a set length, stepped by Verlet integration
// and pulled back to length a few times a step. The names are made up.
// NON-MATCHING: 3 of 8 functions still differ (each has a note); 1 more differs only in its
// literal pool's name.
#include "engine/physics/unk_80011A9C.h"

inline Struct_80007C74::Struct_80007C74() {}

static inline void fn_zero(Struct_80007C74* v) {
    v->x = v->y = v->z = 0.0f;
}

Struct_80011A9C::Struct_80011A9C(unsigned int links, const Struct_80007C74* force, int iterations,
                                 float length) {
    unsigned int points = links + 1;
    unk0.fn_resize(points);
    unk10.fn_resize(points);
    unk20.fn_resize(points);
    unk30.fn_resize(links);
    unk40 = *force;
    fn_zero(&unk4C);
    fn_zero(&unk58);
    unk64 = iterations;
    unk68 = true;
    unsigned int i;
    for (i = 0; i < unk0.unk4; i++) {
        fn_zero(&unk0.unk0[i]);
        fn_zero(&unk10.unk0[i]);
        fn_zero(&unk20.unk0[i]);
    }
    for (i = 0; i < unk30.unk4; i++) {
        unk30.unk0[i].unk0 = i;
        unk30.unk0[i].unk4 = i + 1;
        unk30.unk0[i].unk8 = length;
    }
}

Struct_80011A9C::~Struct_80011A9C() {}

void Struct_80011A9C::fn_80011D38(Struct_80007C74* a, Struct_80007C74* b) {
    // NON-MATCHING: the point count and the index get other registers
    unk4C = *a;
    unk58 = *b;
    unsigned int n = unk0.unk4;
    for (unsigned int i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        unk0.unk0[i] = *a * (1.0f - t) + *b * t;
        unk10.unk0[i] = unk0.unk0[i];
    }
}

void Struct_80011A9C::fn_80011E50(float dt) {
    fn_800121B8();
    fn_80011E9C(dt);
    fn_80011F64();
}

void Struct_80011A9C::fn_80011E9C(float dt) {
    // NON-MATCHING: the += reloads the point's x instead of reusing the copy's, and the float
    // registers differ
    float dt2 = dt * dt;
    for (unsigned int i = 0; i < unk0.unk4; i++) {
        Struct_80007C74* p = &unk0.unk0[i];
        Struct_80007C74* old = &unk10.unk0[i];
        Struct_80007C74* f = &unk20.unk0[i];
        Struct_80007C74 cur = *p;
        *p += (cur - *old) + *f * dt2;
        *old = cur;
    }
}

void Struct_80011A9C::fn_80011F64() {
    // NON-MATCHING: the link loop's index, offset and pointers get other registers
    for (int i = 0; i < unk64; i++) {
        for (unsigned int j = 0; j < unk30.unk4; j++) {
            Struct_800121FC* l = &unk30.unk0[j];
            Struct_80007C74* a = &unk0.unk0[l->unk0];
            Struct_80007C74* b = &unk0.unk0[l->unk4];
            Struct_80007C74 d = *b - *a;
            float len = sqrtf(fn_dot(d, d));
            if (len) {
                float k = (len - l->unk8) / len;
                *a += d * 0.5f * k;
                *b -= d * 0.5f * k;
            }
        }
        unk0.unk0[0] = unk4C;
        if (unk68) {
            unk0.unk0[unk0.unk4 - 1] = unk58;
        }
    }
}

void Struct_80011A9C::fn_800121B8() {
    for (unsigned int i = 0; i < unk20.unk4; i++) {
        unk20.unk0[i] = unk40;
    }
}
