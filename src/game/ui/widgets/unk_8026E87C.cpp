// The file name is made up (the original's isn't known).
// The widgets' fade: an effect that takes a widget to an alpha over time. The names are made up.
#include "game/ui/widgets/unk_8026E87C.h"

// 0x8026E87C
// Starts the fade
void Struct_8026E87C::fn_8026E87C(float alpha, float time)
{
    unk10 = unkC->unk54;
    unk14 = alpha;
    unk18 = 0.0f;
    unk1C = 1.0f / time;
}

// 0x8026E8A4
// Steps the fade on, stopping itself at the end
void Struct_8026E87C::fn_vt14(float dt)
{
    unk18 += dt;
    float t = unk18 * unk1C;
    if (t < 1.0f) {
        unkC->unk54 = unk10 + t * (unk14 - unk10);
    } else {
        unkC->unk54 = unk14;
        fn_8026E824(this);
    }
}

// 0x8026E910
// The fade's destructor
Struct_8026E87C::~Struct_8026E87C()
{
}

// 0x8026E96C
// The fade's kind
int Struct_8026E87C::fn_vt08()
{
    return 0;
}

// 0x8026E974
// And sub-kind
int Struct_8026E87C::fn_vt0C()
{
    return 9;
}
