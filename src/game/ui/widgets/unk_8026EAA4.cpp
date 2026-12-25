// The file name is made up (the original's isn't known).
// The widgets' movement effect. The names are made up.
#include "game/ui/widgets/unk_8026EAA4.h"

// 0x8026EAA4
// Starts the move
void Struct_8026EAA4::fn_8026EAA4(float x, float y, float time, int mode)
{
    const Struct_801E8300* widget = unkC;
    unk10.unk0 = widget->unk24;
    unk10.unk4 = widget->unk28;
    unk18.unk0 = x;
    unk18.unk4 = y;
    unk20 = 0.0f;
    unk24 = 1.0f / time;
    unk28 = mode;
}

// 0x8026EADC
// Steps the move on, stopping itself at the end
void Struct_8026EAA4::fn_vt14(float dt)
{
    unk20 += dt * unk24;
    if (unk20 < 1.0f) {
        float k;
        fn_ease(k, unk28, unk20);
        unkC->fn_moveTo(unk10.unk0 + k * (unk18.unk0 - unk10.unk0),
                        unk10.unk4 + k * (unk18.unk4 - unk10.unk4));
    } else {
        unkC->fn_moveTo(unk18);
        fn_8026E824(this);
    }
}

// 0x8026EBEC
// The movement's destructor
Struct_8026EAA4::~Struct_8026EAA4()
{
}

// 0x8026EC48
// The movement's kind
int Struct_8026EAA4::fn_vt08()
{
    return 4;
}

// 0x8026EC50
// And sub-kind
int Struct_8026EAA4::fn_vt0C()
{
    return 1;
}
