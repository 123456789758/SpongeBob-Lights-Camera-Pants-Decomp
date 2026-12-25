// The file name is made up (the original's isn't known).
// The widgets' turning, spinning and wobbling effects. The names are made up.
// NON-MATCHING: 6 functions
#include "game/ui/widgets/unk_8026EC58.h"

// 0x8026EC58
// Starts the turn
void Struct_8026EC58::fn_8026EC58(float angle, float time, int mode)
{
    unk10 = unkC->unk3C;
    unk14 = angle;
    unk18 = 0.0f;
    unk1C = 1.0f / time;
    unk20 = mode;
}

// 0x8026EC84
// Steps the turn on, stopping itself at the end
void Struct_8026EC58::fn_vt14(float dt)
{
    unk18 += dt * unk1C;
    if (unk18 < 1.0f) {
        float k;
        fn_ease(k, unk20, unk18);
        unkC->unk3C = unk10 + k * (unk14 - unk10);
    } else {
        unkC->unk3C = unk14;
        fn_8026E824(this);
    }
}

// 0x8026ED78
// Changes the speed over time
void Struct_8026ED78::fn_8026ED78(float speed, float time)
{
    // NON-MATCHING: first draft
    if (time > 0.000001f) {
        unk14 = fn_speed();
        unk18 = speed;
        unk1C = 0.0f;
        unk20 = 1.0f / time;
    } else {
        unk18 = speed;
        unk1C = 1.0f;
        unk20 = 0.0f;
    }
}

// 0x8026EDE4
// Slows it to a stop over time (stopping the effect if the time is 0)
void Struct_8026ED78::fn_8026EDE4(float time)
{
    // NON-MATCHING: first draft
    if (time > 0.000001f) {
        unk14 = fn_speed();
        unk18 = 0.0f;
        unk1C = 0.0f;
        unk20 = 1.0f / time;
    } else {
        fn_8026E824(this);
    }
}

// 0x8026EE58
// Turns the widget, stopping itself once it has stopped turning
void Struct_8026ED78::fn_vt14(float dt)
{
    // NON-MATCHING: first draft
    unk1C += dt * unk20;
    if (unk1C < 1.0f) {
        unk10 += dt * fn_speed();
    } else if (fabsf(unk18) > 0.000001f) {
        unk10 += dt * unk18;
    } else {
        fn_8026E824(this);
        return;
    }
    if (unk10 < 0.0f) {
        unk10 += 6.2831855f;
    }
    if (unk10 > 6.2831855f) {
        unk10 -= 6.2831855f;
    }
    unkC->unk3C = unk10;
}

// 0x8026EF30
// Changes the wobble's size and period over time
void Struct_8026EF30::fn_8026EF30(float angle, float period, float time)
{
    // NON-MATCHING: first draft
    if (time > 0.000001f) {
        fn_settle();
        unk28 = 0.0f;
        unk2C = 1.0f / time;
    } else {
        unk28 = 1.0f;
        unk2C = 0.0f;
    }
    unk1C = angle;
    unk24 = 1.0f / period;
}

// 0x8026EFC8
// Dies the wobble down over time (stopping the effect if the time is 0)
void Struct_8026EF30::fn_8026EFC8(float time)
{
    // NON-MATCHING: first draft
    if (time > 0.000001f) {
        fn_settle();
        unk1C = 0.0f;
        unk24 = 0.0f;
        unk28 = 0.0f;
        unk2C = 1.0f / time;
    } else {
        fn_8026E824(this);
    }
}

// 0x8026F064
// Wobbles the widget, stopping itself once it has died down
void Struct_8026EF30::fn_vt14(float dt)
{
    // NON-MATCHING: first draft
    float size = unk1C;
    float frequency = unk24;
    if (unk28 < 1.0f) {
        unk28 += dt * unk2C;
        if (unk28 < 1.0f) {
            size = unk18 + unk28 * (unk1C - unk18);
            frequency = unk20 + unk28 * (unk24 - unk20);
        } else if (fabsf(unk1C) < 0.000001f) {
            fn_8026E824(this);
            return;
        }
    }
    unk14 += 6.2831855f * (dt * frequency);
    unkC->unk3C = unk10 + size * sinf(unk14);
}

// 0x8026F140
// The wobble's kind
int Struct_8026EF30::fn_vt08()
{
    return 3;
}

// 0x8026F148
// And sub-kind
int Struct_8026EF30::fn_vt0C()
{
    return 4;
}

// 0x8026F150
// It's held
bool Struct_8026EF30::fn_vt10()
{
    return true;
}

// 0x8026F158
// Puts the widget's angle back
Struct_8026EF30::~Struct_8026EF30()
{
    unkC->unk3C = unk10;
}

// 0x8026F1C0
// The spin's kind
int Struct_8026ED78::fn_vt08()
{
    return 3;
}

// 0x8026F1C8
// And sub-kind
int Struct_8026ED78::fn_vt0C()
{
    return 3;
}

// 0x8026F1D0
// It's held
bool Struct_8026ED78::fn_vt10()
{
    return true;
}

// 0x8026F1D8
// The turn's destructor
Struct_8026EC58::~Struct_8026EC58()
{
}

// 0x8026F234
// The turn's kind
int Struct_8026EC58::fn_vt08()
{
    return 3;
}

// 0x8026F23C
// And sub-kind
int Struct_8026EC58::fn_vt0C()
{
    return 2;
}

// 0x8026F244
// The spin's destructor
Struct_8026ED78::~Struct_8026ED78()
{
}
