// The file name is made up (the original's isn't known).
// The title screen's system: it starts the title movie and music, and leaves for the menus when a
// button is pressed. After a while it shows a demonstration (one of a list of movies, or a level
// picked at random) until a button is pressed. The names are made up.

#include "game/menus/unk_80298B14.h"
#include "game/menus/unk_80179FA4.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DAB78.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA9D0.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/input/unk_8006FB30.h"
#include <stdlib.h>

// The levels shown as demonstrations
static const char* lbl_803A1828[8] = {
    "mg_0002", "mg_0005", "mg_0010", "mg_0013", "mg_0027", "mg_0028", "mg_0044", "mg_0045",
};

// Whether a button was just pressed
static inline bool fn_padPressed(const Struct_80029550* pad, unsigned int button)
{
    // NON-MATCHING: first draft
    return (pad->unk18 & button) && !(pad->unk14 & button);
}

// Whether any buttons have just changed
static inline bool fn_padChanged(const Struct_80029550* pad)
{
    // NON-MATCHING: first draft
    return pad->unk18 != 0 && pad->unk18 != pad->unk14;
}

// 0x80298B14
Struct_80298B14::Struct_80298B14()
{
    unk1C = 0;
}

// 0x80298B68
Struct_80298B14::~Struct_80298B14()
{
}

// 0x80298BDC
// Starts the title screen
bool Struct_80298B14::fn_vt0C()
{
    unk20.fn_8004C8C4(0);
    fn_vt24(1);
    return true;
}

// 0x80298C2C
bool Struct_80298B14::fn_vt18()
{
    return true;
}

// 0x80298C34
// Runs the title screen's states, then the movie
bool Struct_80298B14::fn_vt10(float dt)
{
    if (unk1C == 1) {
        lbl_804E6760->fn_vt10();
        if (!fn_800B1A84("title.fmv", false, 1)) {
            fn_802990E8(true);
            fn_80299084();
            return true;
        }
        fn_802990E8(true);
        unk18 = 0.0f;
        fn_vt24(2);
    } else if (unk1C == 2) {
        unk18 += dt;
        for (int i = 0; i < 4; i++) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
            if (pad != 0 && fn_padPressed(pad, 0x40)) {
                if (lbl_804E67C8 != 0) {
                    static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CBA54(0.0f, "fe_selection", true, false);
                }
                fn_80299084();
                return true;
            }
        }
        if (unk18 >= 5.0f && lbl_804E6760->fn_vt28() == 0) {
            fn_8029902C();
            fn_802990E8(false);
            fn_vt24(3);
        }
    } else if (unk1C == 3) {
        lbl_804E6760->fn_vt10();
        int r = rand() % (unk20.unk4 + 8);
        if (r < (int)unk20.unk4) {
            fn_80298FC4(r);
            fn_vt24(4);
        } else {
            lbl_804E69B0 = true;
            lbl_804E69B1 = false;
            lbl_804E69B4 = 0.0f;
            fn_800DAB80(fn_800C5BF0(lbl_803A1828[r - unk20.unk4]));
        }
    } else if (unk1C == 4) {
        for (int i = 0; i < 4; i++) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
            if (pad != 0) {
                if (fn_padPressed(pad, 0x40)) {
                    fn_80299084();
                    return true;
                }
                if (fn_padChanged(pad)) {
                    fn_8029902C();
                    fn_vt24(1);
                }
            }
        }
        if (lbl_804E6760->fn_vt28() == 0) {
            fn_vt24(1);
        }
    }
    return Struct_800B18E0::fn_vt10(dt);
}

// 0x80298FA4
bool Struct_80298B14::fn_vt14(float dt)
{
    return Struct_800B18E0::fn_vt14(dt);
}

// 0x80298FC4
// Plays the demonstration movie number i
void Struct_80298B14::fn_80298FC4(unsigned int i)
{
    if (i < unk20.unk4) {
        Struct_8009A2A8 name(unk20.unk0[i]);
        fn_800B1A84(name.fn_80069074(), false, 0);
    }
}

// 0x8029902C
void Struct_80298B14::fn_8029902C()
{
    fn_800B1B1C(true);
    lbl_804E6760->fn_vt10();
}

// 0x80299064
// Changes the state
bool Struct_80298B14::fn_vt24(int state)
{
    if (state == unk1C) {
        return true;
    }
    unk1C = state;
    return true;
}

// 0x80299084
void Struct_80298B14::fn_80299084()
{
    fn_800B1B1C(true);
    lbl_804E6760->fn_vt10();
    if (unk10 != 0) {
        static_cast<Struct_80179FA4*>(unk10)->fn_vt2C(3);
    }
}

// 0x802990E8
void Struct_80298B14::fn_802990E8(bool play)
{
    if (unk10 != 0) {
        if (play) {
            static_cast<Struct_80179FA4*>(unk10)->fn_8017B3AC(0.0f);
        } else {
            static_cast<Struct_80179FA4*>(unk10)->fn_8017B468(0.0f);
        }
    }
}

// 0x8029912C
// Starts over, waiting for a button (or, from the menus, at once)
void Struct_80298B14::fn_vt1C(bool fromMenu)
{
    unk18 = 0.0f;
    if (fromMenu) {
        lbl_804C30D8.unk15 = false;
        fn_vt24(1);
    } else {
        lbl_804C30D8.unk15 = true;
        fn_vt24(0);
    }
}
