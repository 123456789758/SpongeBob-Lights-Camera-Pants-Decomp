// The file name is made up (the original's isn't known).
// The title movie screen: it plays the title movie over the music, goes on to a random level's demo
// when it ends, and to the front end if a button is pressed. The names are made up.
#include "game/menus/unk_802BA06C.h"
#include "game/movies/unk_800B18E0.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DAB78.h"
#include "game/unk_ids.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/sound/unk_8007490C.h"
#include "game/system/unk_800D5EF0.h"

#pragma explicit_zero_data on
int lbl_804E6320 = 0;
int lbl_804E6324 = 10;
#pragma explicit_zero_data off

// The levels whose demos follow the title movie
const char* lbl_803A2370[] = {
    "mg_0002", "mg_0005", "mg_0010", "mg_0013", "mg_0027", "mg_0028", "mg_0044", "mg_0045",
};

// Whether the pad's button for action went down this frame
static inline bool fn_pressed(const Struct_80029550* pad, int action)
{
    unsigned char button = pad->unkC != 0 ? pad->unkC[action] : (unsigned char)action;
    int mask = 1 << button;
    return (pad->unk18 & mask) && !(pad->unk14 & mask);
}

// Lists the movies (it's inlined into fn_vt0C, so the linker dropped it)
void Struct_802BA06C::fn_addMovies()
{
    unk18.fn_resize(0);
    unk18.fn_add("title.fmv");
}

// 0x802BA06C
Struct_802BA06C::Struct_802BA06C() : unk10(0)
{
    unk14 = 0;
}

// 0x802BA0D8
Struct_802BA06C::~Struct_802BA06C()
{
}

// 0x802BA160
void Struct_802BA06C::fn_8002A754()
{
    unk10 = new Struct_800B18E0;
    fn_800620CC((Struct_8002A6E8*)unk10, "FastTitle");
}

// 0x802BA1D4
bool Struct_802BA06C::fn_vt0C()
{
    if (!Struct_80061FC8::fn_vt0C()) {
        return false;
    }
    if (lbl_804E6758 != 0) {
        lbl_804E6758->fn_vt0C("common.sounds");
    }
    fn_addMovies();
    unk2C = 0;
    unk10->fn_setStepped(true);
    fn_vt24(2);
    unk34 = new Struct_800489D8;
    unk30 = 0;
    return true;
}

// 0x802BA2FC
bool Struct_802BA06C::fn_vt18()
{
    fn_802BA39C();
    bool ok = Struct_80061FC8::fn_vt18();
    if (unk34 != 0) {
        delete unk34;
        unk34 = 0;
    }
    if (unk10 != 0) {
        delete unk10;
        unk10 = 0;
    }
    return ok;
}

inline void Struct_802BA06C::fn_stopSound()
{
    if (unk30 != 0) {
        unk30->fn_whenDone(0, 0);
        unk30->fn_80047AB4(0.0f, false);
        unk30 = 0;
    }
}

// 0x802BA39C
void Struct_802BA06C::fn_802BA39C()
{
    fn_stopSound();
    lbl_804E6760->fn_vt10();
}

inline bool Struct_802BA06C::fn_play(unsigned int i)
{
    bool ok = false;
    if (i < unk18.unk4) {
        unk28 = i;
        Struct_8009A2A8 name = unk18.unk0[i];
        ok = unk10->fn_800B1A84(name.unk0, false, 0);
        if (ok && i == 0) {
            unk30 = unk34->fn_80048FD4("mus_title.wav", false, 0.0f);
            if (unk30 != 0) {
                unk30->fn_whenDone(fn_80047788, &unk30);
            }
        }
    }
    return ok;
}

// The level to go on to: the first's number, or the second's (at most 7)
static inline int fn_nextLevel()
{
    if (lbl_804E6320 > 7) {
        return lbl_804E6320;
    }
    if (lbl_804E6324 < 7) {
        return lbl_804E6324;
    }
    return 7;
}

// 0x802BA408
bool Struct_802BA06C::fn_vt10(float dt)
{
    if (unk14 == 2) {
        if (unk2C >= unk18.unk4) {
            lbl_804E69B0 = true;
            lbl_804E69B1 = false;
            lbl_804E69B4 = 0.0f;
            fn_800DAB80(fn_800C5BF0(lbl_803A2370[rand() % 8]));
            fn_vt24(0);
        } else if (fn_play(unk2C++)) {
            fn_vt24(4);
        } else if (unk2C == unk18.unk4) {
            lbl_804E69B8 = fn_nextLevel();
            fn_800DAB80(0);
            fn_vt24(0);
        }
    } else if (unk14 == 4) {
        if (lbl_804E6760->fn_vt28() == 0) {
            fn_stopSound();
            fn_vt24(2);
        } else {
            for (int i = 0; i < 4; i++) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
                if (pad != 0 && fn_pressed(pad, 15)) {
                    fn_stopSound();
                    lbl_804E6760->fn_vt10();
                    lbl_804E69B8 = fn_nextLevel();
                    fn_800DAB80(0);
                    return true;
                }
            }
        }
    }
    if (unk34 != 0) {
        unk34->fn_80048CC4(dt);
    }
    return Struct_80061FC8::fn_vt10(dt);
}
