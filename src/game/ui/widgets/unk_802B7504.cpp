// The file name is made up (the original's isn't known).
// The sprite widget's texture coordinate effect: moves the coordinates to new ones over time,
// with an easing per axis. The names are made up.
#include "game/ui/widgets/unk_802B7504.h"
#include "game/ui/widgets/unk_8026E824.h"
#include <math.h>
#include <new>

// 0x802B7504
void Struct_802B7504::fn_802B7504(float u0, float v0, float u1, float v1, float time, int mode)
{
    unk20[0].unk0 = unk10[0].unk0;
    unk20[0].unk4 = unk10[0].unk4;
    unk20[1].unk0 = unk10[1].unk0;
    unk20[1].unk4 = unk10[1].unk4;
    unk30[0].unk0 = u0;
    unk30[0].unk4 = v0;
    unk30[1].unk0 = u1;
    unk30[1].unk4 = v1;
    unk40 = unk44 = 0.0f;
    unk48 = unk4C = 1.0f / time;
    unk50 = unk54 = mode;
}

// 0x802B755C
void Struct_802B7504::fn_802B755C(float u0, float u1, float time, int mode)
{
    if (time > 0.000001f) {
        unk20[0].unk0 = unk10[0].unk0;
        unk20[1].unk0 = unk10[1].unk0;
        unk30[0].unk0 = u0;
        unk30[1].unk0 = u1;
        unk40 = 0.0f;
        unk48 = 1.0f / time;
        unk50 = mode;
    } else {
        unk10[0].unk0 = u0;
        unk10[1].unk0 = u1;
        unk40 = 1.0f;
        unk48 = 0.0f;
        Struct_801F4F98* widget = static_cast<Struct_801F4F98*>(unkC);
        widget->unk80[0].unk0 = unk10[0].unk0;
        widget->unk80[0].unk4 = unk10[0].unk4;
        widget->unk80[1].unk0 = unk10[1].unk0;
        widget->unk80[1].unk4 = unk10[1].unk4;
        if (unk44 >= 1.0f) {
            fn_8026E824(this);
        }
    }
}

// 0x802B7608
void Struct_802B7504::fn_vt14(float dt)
{
    if (!unkC->fn_isSprite()) {
        fn_8026E824(this);
        return;
    }
    bool done = true;
    if (unk40 < 1.0f) {
        unk40 += dt * unk48;
        if (unk40 < 1.0f) {
            done = false;
            float t;
            fn_ease(t, unk50, unk40);
            unk10[0].unk0 = t * (unk30[0].unk0 - unk20[0].unk0) + unk20[0].unk0;
            unk10[1].unk0 = t * (unk30[1].unk0 - unk20[1].unk0) + unk20[1].unk0;
        } else {
            unk10[0].unk0 = unk30[0].unk0;
            unk10[1].unk0 = unk30[1].unk0;
        }
    }
    if (unk44 < 1.0f) {
        unk44 += dt * unk4C;
        if (unk44 < 1.0f) {
            done = false;
            float t;
            fn_ease(t, unk54, unk44);
            unk10[0].unk4 = t * (unk30[0].unk4 - unk20[0].unk4) + unk20[0].unk4;
            unk10[1].unk4 = t * (unk30[1].unk4 - unk20[1].unk4) + unk20[1].unk4;
        } else {
            unk10[0].unk4 = unk30[0].unk4;
            unk10[1].unk4 = unk30[1].unk4;
        }
    }
    Struct_801F4F98* widget = static_cast<Struct_801F4F98*>(unkC);
    widget->unk80[0].unk0 = unk10[0].unk0;
    widget->unk80[0].unk4 = unk10[0].unk4;
    widget->unk80[1].unk0 = unk10[1].unk0;
    widget->unk80[1].unk4 = unk10[1].unk4;
    if (done) {
        fn_8026E824(this);
    }
}

// 0x802B7874
Struct_802B7504::~Struct_802B7504()
{
}

// 0x802B78D0
int Struct_802B7504::fn_vt08()
{
    return 6;
}

// 0x802B78D8
int Struct_802B7504::fn_vt0C()
{
    return 11;
}

// 0x802B78E0
bool Struct_802B7504::fn_vt10()
{
    return true;
}
