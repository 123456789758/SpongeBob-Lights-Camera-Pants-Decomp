// The file name is made up (the original's isn't known).
// The widgets' scaling and throbbing effects. The names are made up.
#include "game/ui/widgets/unk_8026F2A0.h"

// 0x8026F2A0
// Scales both over time
void Struct_8026F2A0::fn_8026F2A0(float x, float y, float time, int mode)
{
    unk18 = unk10.unk0;
    unk1C = unk10.unk4;
    unk20 = x;
    unk24 = y;
    unk28 = unk2C = 0.0f;
    unk30 = unk34 = 1.0f / time;
    unk3C = unk38 = mode;
}

// 0x8026F2E0
// Scales the width over time
void Struct_8026F2A0::fn_8026F2E0(float x, float time, int mode)
{
    if (time > 0.000001f) {
        unk18 = unk10.unk0;
        unk20 = x;
        unk28 = 0.0f;
        unk30 = 1.0f / time;
        unk38 = mode;
    } else {
        unk10.unk0 = x;
        unk28 = 1.0f;
        unk30 = 0.0f;
        unkC->fn_scaleTo(unk10);
        if (unk2C >= 1.0f) {
            fn_8026E824(this);
        }
    }
}

// 0x8026F36C
// Scales the height over time
void Struct_8026F2A0::fn_8026F36C(float y, float time, int mode)
{
    if (time > 0.000001f) {
        unk1C = unk10.unk4;
        unk24 = y;
        unk2C = 0.0f;
        unk34 = 1.0f / time;
        unk3C = mode;
    } else {
        unk10.unk4 = y;
        unk2C = 1.0f;
        unk34 = 0.0f;
        unkC->fn_scaleTo(unk10);
        if (unk28 >= 1.0f) {
            fn_8026E824(this);
        }
    }
}

// 0x8026F3F8
// Steps the scaling on, stopping itself once both are done
void Struct_8026F2A0::fn_vt14(float dt)
{
    bool done = true;
    if (unk28 < 1.0f) {
        unk28 += dt * unk30;
        if (unk28 < 1.0f) {
            done = false;
            float k;
            fn_ease(k, unk38, unk28);
            unk10.unk0 = unk18 + k * (unk20 - unk18);
        } else {
            unk10.unk0 = unk20;
        }
    }
    if (unk2C < 1.0f) {
        unk2C += dt * unk34;
        if (unk2C < 1.0f) {
            done = false;
            float k;
            fn_ease(k, unk3C, unk2C);
            unk10.unk4 = unk1C + k * (unk24 - unk1C);
        } else {
            unk10.unk4 = unk24;
        }
    }
    unkC->fn_scaleTo(unk10);
    if (done) {
        fn_8026E824(this);
    }
}

// 0x8026F5F4
// Changes the throb's sizes and period over time
void Struct_8026F5F4::fn_8026F5F4(float min, float max, float period, float time)
{
    if (time > 0.000001f) {
        fn_settle();
        unk34 = 0.0f;
        unk38 = 1.0f / time;
    } else {
        unk34 = 1.0f;
        unk38 = 0.0f;
    }
    unk24 = min;
    unk28 = max;
    unk30 = 1.0f / period;
}

// 0x8026F6AC
// Dies the throb down over time (stopping the effect if the time is 0)
void Struct_8026F5F4::fn_8026F6AC(float time)
{
    if (time > 0.000001f) {
        fn_settle();
        unk28 = 1.0f;
        unk24 = 1.0f;
        unk30 = unk2C;
        unk34 = 0.0f;
        unk38 = 1.0f / time;
    } else {
        fn_8026E824(this);
    }
}

// 0x8026F76C
// Throbs the widget, stopping itself once it has died down
void Struct_8026F5F4::fn_vt14(float dt)
{
    float min = unk24;
    float max = unk28;
    float frequency = unk30;
    if (unk34 < 1.0f) {
        unk34 += dt * unk38;
        if (unk34 < 1.0f) {
            min = unk1C + unk34 * (unk24 - unk1C);
            max = unk20 + unk34 * (unk28 - unk20);
            frequency = fn_lerp(unk2C, unk30, unk34);
        } else if (fn_isRest()) {
            fn_8026E824(this);
            return;
        }
    }
    unk18 += dt * frequency;
    float k;
    fn_ease(k, 0, unk18);
    float scale = min + k * (max - min);
    unkC->fn_scaleTo(unk10.unk0 * scale, unk10.unk4 * scale);
}

// 0x8026F8C8
// Changes the throb's sizes and period over time
void Struct_8026F8C8::fn_8026F8C8(float min, float max, float period, float time)
{
    if (time > 0.000001f) {
        fn_settle();
        unk34 = 0.0f;
        unk38 = 1.0f / time;
    } else {
        unk34 = 1.0f;
        unk38 = 0.0f;
    }
    unk24 = min;
    unk28 = max;
    unk30 = 1.0f / period;
}

// 0x8026F980
// Dies the throb down over time (stopping the effect if the time is 0)
void Struct_8026F8C8::fn_8026F980(float time)
{
    if (time > 0.000001f) {
        fn_settle();
        unk28 = 1.0f;
        unk24 = 1.0f;
        unk30 = unk2C;
        unk34 = 0.0f;
        unk38 = 1.0f / time;
    } else {
        fn_8026E824(this);
    }
}

// 0x8026FA40
// Throbs the widget, stopping itself once it has died down
void Struct_8026F8C8::fn_vt14(float dt)
{
    float min = unk24;
    float max = unk28;
    float frequency = unk30;
    if (unk34 < 1.0f) {
        unk34 += dt * unk38;
        if (unk34 < 1.0f) {
            min = unk1C + unk34 * (unk24 - unk1C);
            max = unk20 + unk34 * (unk28 - unk20);
            frequency = fn_lerp(unk2C, unk30, unk34);
        } else if (fn_isRest()) {
            fn_8026E824(this);
            return;
        }
    }
    unk18 += dt * frequency;
    float k;
    fn_ease(k, 0, unk18);
    Struct_801F_Size scale = unk10;
    scale.unk0 *= fn_lerp(min, max, k);
    scale.unk4 *= fn_lerp(max, min, k);
    unkC->fn_scaleTo(scale);
}
