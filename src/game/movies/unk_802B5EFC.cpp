// The file name is made up (the original's isn't known).
// The second of the trailer module's script functions (whether a movie is playing), their
// registration, and the start of the blinking widget effect: setting it up and stepping it on.
// The names are made up.
#include "game/movies/unk_802B5EFC.h"
#include <new>

// 0x802B5EFC
void Struct_802B5EFC::fn_802B5EFC(float period)
{
    unk10 = 0.0f;
    unk14 = period;
    unk18 = true;
}

// 0x802B5F14
void Struct_802B5EFC::fn_vt14(float dt)
{
    unk10 += dt;
    if (unk10 >= unk14) {
        unk10 = 0.0f;
        unk18 = !unk18;
        unkC->fn_vt28(unk18);
    }
}

// 0x802B5F84
void Struct_802B5EFC::fn_802B5F84(bool on)
{
    unkC->fn_vt28(on);
    fn_8026E824(this);
}

// 0x802B5FC8
Struct_802B5EFC::~Struct_802B5EFC()
{
}

// 0x802B6024
int Struct_802B5EFC::fn_vt08()
{
    return 5;
}

// 0x802B602C
int Struct_802B5EFC::fn_vt0C()
{
    return 10;
}

// 0x802B6034
bool Struct_802B5EFC::fn_vt10()
{
    return true;
}
