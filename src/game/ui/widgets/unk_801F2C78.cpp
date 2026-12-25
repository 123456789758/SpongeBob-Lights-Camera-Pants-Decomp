// The file name is made up (the original's isn't known).
// The slider widget: a sprite with an indicator widget that it moves along itself (left, right, up
// or down) to show a value from 0 to 1, changing it over time if asked. The names are made up.
// NON-MATCHING: 2 functions
#include "game/ui/widgets/unk_801F2C78.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/widgets/unk_801F377C.h"
#include <stdlib.h>
#include <string.h>

// The value's limits, as drawn and as set
#pragma push
#pragma explicit_zero_data on
float lbl_804E5E30 = 0.0f;
float lbl_804E5E34 = 1.0f;
float lbl_804E5E38 = 0.0f;
float lbl_804E5E3C = 1.0f;
#pragma pop

// Anchors the indicator to the middle of the side the value starts at
static inline void fn_anchorIndicator(Struct_801F2C78* slider) {
    // NON-MATCHING: first draft
    Struct_801E8300* indicator = slider->unk4->fn_801E1E7C(slider->unkA4);
    if (indicator != 0) {
        if (slider->unkB0 == 0 || slider->unkB0 == 1) {
            fn_setAnchor(indicator, 0.0f, 0.5f);
        } else {
            fn_setAnchor(indicator, 0.5f, 0.0f);
        }
        indicator->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    }
}

// 0x801F2C78
Struct_801F2C78::Struct_801F2C78(const Struct_8009A2A8& name) : Struct_801F4F98(name) {
    // NON-MATCHING: first draft
    unkB4 = 0.0f;
    unkB0 = 0;
    unkC0 = false;
    unkA4 = "";
    unkAC = 0.0f;
    unkA8 = 0.0f;
    unkB8 = 0.0f;
    unkBC = 0.0f;
}

// 0x801F2D04
Struct_801F2C78::~Struct_801F2C78() {
    fn_vt1C();
}

// 0x801F2D84
bool Struct_801F2C78::fn_vt10() {
    return true;
}

// 0x801F2D8C
// Moves the value shown towards the value it's going to
bool Struct_801F2C78::fn_vt14(float dt) {
    if (unkBC != 0.0f) {
        unkB8 += unkBC * dt;
        unkB8 = fn_clamp(unkB8, lbl_804E5E30, lbl_804E5E34);
        Struct_801E8300* indicator = unk4->fn_801E1E7C(unkA4);
        if (indicator != 0) {
            Struct_801F_Size pos;
            fn_801F3324(indicator, &pos);
            indicator->fn_801E8F3C(pos.unk0, pos.unk4, 0.0f, 3);
            if (unkBC < 0.0f) {
                if (unkB8 <= unkB4) {
                    fn_801F3244(unkB4, 0.0f);
                }
            } else {
                if (unkB8 >= unkB4) {
                    fn_801F3244(unkB4, 0.0f);
                }
            }
        }
    }
    return Struct_801F4F98::fn_vt14(dt);
}

// 0x801F2EAC
// Sets which way the value goes
void Struct_801F2C78::fn_801F2EAC(int type) {
    unkB0 = type;
    fn_anchorIndicator(this);
    fn_801F3244(unkB4, 0.0f);
}

// 0x801F2F48
// Makes the widget with the given name the indicator
void Struct_801F2C78::fn_801F2F48(const Struct_8009A2A8& name) {
    if (unkC0 && strcmp(unkA4.fn_80069074(), name.fn_80069074()) != 0) {
        unk4->fn_801E1B80(unkA4);
    }
    unkA4 = name;
    Struct_801E8300* indicator = unk4->fn_801E1E7C(name);
    if (indicator != 0) {
        if (indicator->unk8 != 0) {
            indicator->unk8->fn_vt40(indicator);
        }
        indicator->fn_801EAACC(true, true);
        fn_vt38(indicator);
    }
    fn_anchorIndicator(this);
    fn_801F3244(unkB4, 0.0f);
}

// 0x801F3080
// The indicator's name (making an indicator if there isn't one)
const Struct_8009A2A8& Struct_801F2C78::fn_801F3080() {
    Struct_801E8300* indicator = unk4->fn_801E1E7C(unkA4);
    if (indicator == 0) {
        indicator = unk4->fn_801E155C(unk20 + "_indicator", 1, -1);
        indicator->unk6E = false;
        indicator->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
        indicator->unk68 = 4;
        unkC0 = true;
        const Struct_8009A2A8& name = indicator->unk20;
        fn_801F2F48(name);
        return unkA4;
    }
    return unkA4;
}

// 0x801F3244
// Changes the value over time
void Struct_801F2C78::fn_801F3244(float value, float time) {
    unkB4 = fn_clamp(value, lbl_804E5E38, lbl_804E5E3C);
    Struct_801E8300* indicator = unk4->fn_801E1E7C(unkA4);
    if (time < 0.000001f) {
        unkB8 = unkB4;
        unkBC = 0.0f;
        if (indicator != 0) {
            Struct_801F_Size pos;
            fn_801F3324(indicator, &pos);
            indicator->fn_801E8F3C(pos.unk0, pos.unk4, 0.0f, 3);
        }
    } else {
        unkBC = (unkB4 - unkB8) / time;
    }
}

// 0x801F3324
// Where the indicator goes for the value shown
void Struct_801F2C78::fn_801F3324(Struct_801E8300* indicator, Struct_801F_Size* pos) {
    float padding = unkA8 + unkAC;
    pos->unk0 = indicator->unk24;
    pos->unk4 = indicator->unk28;
    if (unkB0 == 0) {
        pos->unk0 = unkB8 * (unk40.unk0 - padding) + unkA8;
    } else if (unkB0 == 1) {
        pos->unk0 = (1.0f - unkB8) * (unk40.unk0 - padding) + unkA8;
    } else if (unkB0 == 2) {
        pos->unk4 = unkB8 * (unk40.unk4 - padding) + unkA8;
    } else if (unkB0 == 3) {
        pos->unk4 = (1.0f - unkB8) * (unk40.unk4 - padding) + unkA8;
    }
}

// 0x801F33E4
// Sets it up from its element: the indicator ("slider") and the value
bool Struct_801F2C78::fn_vt0C(Struct_801E890C_Element* e) {
    if (Struct_801F4F98::fn_vt0C(e)) {
        Struct_8009EB0C& attributes = e->unk8;
        Struct_8009A2A8 slider(attributes.fn_8009EB0C("slider"));
        Struct_8009A2A8 vertical(attributes.fn_8009EB0C("vertical"));
        Struct_8009A2A8 value(attributes.fn_8009EB0C("value"));
        if (strcmp(slider.fn_80069074(), "") != 0) {
            fn_801F2F48(slider);
        }
        if (strcmp(value.fn_80069074(), "") != 0) {
            fn_801F3244(atof(value.fn_80069074()), 0.0f);
        }
        return true;
    }
    return false;
}

// 0x801F35EC
// Copies it onto dst, giving dst an indicator of its own
bool Struct_801F2C78::fn_vt20(Struct_801E8300* dst) {
    // NON-MATCHING: first draft
    if (Struct_801F4F98::fn_vt20(dst) && dst != 0 && dst->fn_vt2C() == 2 && dst != 0) {
        Struct_801F2C78* slider = (Struct_801F2C78*)dst;
        slider->unkC0 = false;
        slider->unkB0 = unkB0;
        slider->unkB4 = unkB4;
        slider->unkB8 = unkB8;
        slider->unkBC = unkBC;
        Struct_801E8300* indicator = unk4->fn_801E1E7C(unkA4);
        if (indicator != 0) {
            slider->unkA4 = slider->unk20 + "_indicator";
            Struct_801E1A2C* screen = slider->unk4;
            Struct_801E8300* w = screen->fn_801E155C(slider->unkA4, indicator->fn_vt2C(), -1);
            if (w == 0 || !indicator->fn_vt20(w)) {
                return false;
            }
            fn_vt40(w);
            slider->fn_vt38(w);
            slider->unkC0 = true;
        }
        return true;
    }
    return false;
}

// 0x801F3774
// The slider's type
int Struct_801F2C78::fn_vt2C() {
    return 2;
}
