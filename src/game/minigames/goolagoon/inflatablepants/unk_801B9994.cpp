// Inflatable Pants: The amount of air in something that's pumped up: pumped air goes in over time,
// what's shown follows it, it leaks, the input lets it out (turning less hard as it empties) and it
// turns round at a set rate. The file name and the names in it are made up.
#include "game/minigames/goolagoon/inflatablepants/unk_801B9994.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include <string.h>

// The smaller of the two
static inline float fn_min(const float& a, const float& b) {
    return b < a ? b : a;
}

// v, no higher than max
static inline float fn_clampMax(float v, const float& max) {
    if (max < v) {
        v = max;
    }
    return v;
}

// a turned by d and brought back into -pi to pi
static inline float fn_wrapAngle(float a, float d) {
    a += d;
    while (a > 3.14159265f) {
        a -= 6.2831853f;
    }
    while (a < -3.14159265f) {
        a += 6.2831853f;
    }
    return a;
}

// 0x801B9994
Struct_801B9994::Struct_801B9994() {
    memset(&unk24, 0, sizeof(unk24));
    fn_801B9A3C();
    unk20.unk0 = 0;
}

// 0x801B99F4
Struct_801B9994::~Struct_801B9994() {
}

// 0x801B9A3C
// Empties it
void Struct_801B9994::fn_801B9A3C() {
    unk8 = 0.0f;
    unkC = 0.0f;
    unk10 = 0.0f;
    unk14 = 0.0f;
    unk18 = 0.0f;
    unk4 = 0.0f;
    unk1C = false;
}

// 0x801B9A64
// Steps it on by dt
void Struct_801B9994::fn_801B9A64(float dt) {
    if (unk8 < fn_801B9CE0()) {
        unk1C = false;
    }
    if (unk4 > 0.0f) {
        float step = dt * unk24.unk0;
        fn_800FCFA0(&unk8, unk8 + unk4, step);
        fn_800FCFA0(&unk4, 0.0f, step);
        unkC += fn_801B9D5C(step);
        unkC = fn_clampMax(unkC, unk8 + fn_801B9D3C());
        if (unk8 >= fn_801B9CE0()) {
            unk8 = fn_min(0.5f + fn_801B9CE0(), unk8);
            unk1C = true;
        }
        if (unkC > fn_801B9D34()) {
            unkC = fn_801B9D34();
            unk4 = 0.0f;
        }
    } else {
        if (unkC != unk8) {
            fn_800FCFA0(&unkC, unk8, dt * fn_801B9D54());
        }
    }
    if (unk10 > 0.0f && unk8 > 0.0f) {
        unk14 = unk10 * fn_801B9CE8(unk8 / fn_801B9D34());
        float step = dt * (unk14 * unk24.unkC + unk24.unk8);
        fn_800FCFA0(&unk8, 0.0f, step);
        fn_800FCFA0(&unkC, 0.0f, step);
    } else {
        unk14 = 0.0f;
    }
    unk18 = fn_wrapAngle(unk18, dt * (0.017453292f * fn_801B9DA4()));
    float leak = unk24.unk4 * (dt * fn_801B9CF8());
    fn_800FCFA0(&unk8, 0.0f, leak);
    fn_800FCFA0(&unkC, 0.0f, leak);
}

// 0x801B9CE0
float Struct_801B9994::fn_801B9CE0() const {
    return unk24.unk1C;
}

// 0x801B9CE8
float Struct_801B9994::fn_801B9CE8(float fill) const {
    return fill * unk24.unk14 + unk24.unk10;
}

// 0x801B9CF8
float Struct_801B9994::fn_801B9CF8() const {
    float rate = 4.0f + unk8 / fn_801B9D34();
    return rate;
}

// 0x801B9D34
float Struct_801B9994::fn_801B9D34() const {
    return unk24.unk18;
}

// 0x801B9D3C
float Struct_801B9994::fn_801B9D3C() const {
    return unk24.unk20;
}

// The air's last accessors. They are really unk_801B9994.cpp's (the split ends it early); they're
// defined here, after their callers, so that they aren't inlined into them.

// 0x801B9D44
void Struct_801B9994::fn_801B9D44(float f) {
    unk4 += f;
}

// 0x801B9D54
float Struct_801B9994::fn_801B9D54() const {
    return unk24.unk24;
}

// 0x801B9D5C
float Struct_801B9994::fn_801B9D5C(float f) const {
    return f * unk24.unk28;
}

// 0x801B9D68
float Struct_801B9994::fn_801B9D68() const {
    return fn_clamp(unk8 / unk24.unk18, 0.0f, 1.0f);
}

// 0x801B9D94
float Struct_801B9994::fn_801B9D94() const {
    return unkC / unk24.unk18;
}

// 0x801B9DA4
float Struct_801B9994::fn_801B9DA4() const {
    return unk24.unk30;
}

// 0x801B9DAC
void Struct_801B9994::fn_801B9DAC(float f) {
    unk8 = f * unk24.unk1C;
    unkC = unk8;
}

// 0x801B9DC4
float Struct_801B9994::fn_801B9DC4() const {
    return unk14;
}

// 0x801B9DCC
void Struct_801B9994::fn_801B9DCC(float f) {
    unk10 = f;
}
