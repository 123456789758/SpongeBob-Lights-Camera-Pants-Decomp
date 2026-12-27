// The file name is made up (the original's isn't known).
// The widgets' colour change effect. The names are made up.
#include "game/ui/widgets/unk_8026E97C.h"
#include "engine/math/unk_80091848.h"

// Sets c to the colour t of the way from a to b (the widgets' colour type and the engine's stand
// for the same type)
static inline void fn_blend(Struct_801F_Color& c, const Struct_801F_Color& a, const Struct_801F_Color& b, float t)
{
    fn_80091848(reinterpret_cast<Struct_8000E068*>(&c), reinterpret_cast<const Struct_8000E068*>(&a),
                reinterpret_cast<const Struct_8000E068*>(&b), t);
}

// 0x8026E97C
// Starts the change
void Struct_8026E97C::fn_8026E97C(const Struct_801F_Color* color, float time)
{
    unk10 = unkC->fn_color();
    unk14 = *color;
    unk18 = 0.0f;
    unk1C = 1.0f / time;
}

// 0x8026E9B4
// Steps the change on, stopping itself at the end
void Struct_8026E97C::fn_vt14(float dt)
{
    unk18 += dt;
    float t = unk18 * unk1C;
    if (t < 1.0f) {
        Struct_801F_Color color;
        fn_blend(color, unk10, unk14, t);
        unkC->fn_recolor(color);
    } else {
        unkC->fn_recolor(unk14);
        fn_8026E824(this);
    }
}

// 0x8026EA38
// The colour change's destructor
Struct_8026E97C::~Struct_8026E97C()
{
}

// 0x8026EA94
// The colour change's kind
int Struct_8026E97C::fn_vt08()
{
    return 1;
}

// 0x8026EA9C
// And sub-kind
int Struct_8026E97C::fn_vt0C()
{
    return 8;
}
