// The file name is made up (the original's isn't known).
// The trailer module: keeps the list of the trailer movies, plays the one the scripts ask for
// (SBPlayFMV), ends it when it's over or a button is pressed, and signals the scripts waiting on it.
// The names are made up.
#include "game/movies/unk_802B5620.h"
#include "game/menus/unk_802B4950.h"
#include "game/menus/unk_80179FA4.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/input/unk_8006FB30.h"

// Whether the pad's button for action went down this frame
static inline bool fn_pressed(const Struct_80029550* pad, int action)
{
    unsigned char button = pad->unkC != 0 ? pad->unkC[action] : (unsigned char)action;
    int mask = 1 << button;
    return (pad->unk18 & mask) && !(pad->unk14 & mask);
}

// Lists the trailers' files (it's inlined into fn_vt0C, so the linker dropped it)
void Struct_802B5620::fn_addTrailers()
{
    unk2C.fn_8004C8C4(0);
    unk2C.fn_add("trailer_cs.fmv");
    unk2C.fn_add("trailer_ttgjc.fmv");
    unk2C.fn_add("trailer_nu.fmv");
    unk2C.fn_add("trailer_ba.fmv");
    unk2C.fn_add("trailer_sbmgh.fmv");
    unk2C.fn_add("gallery_movie.fmv");
    unk2C.fn_add("SBcellphone_ad.fmv");
}

// 0x802B5620
Struct_802B5620::Struct_802B5620()
{
    unk28 = 0;
}

// 0x802B56BC
Struct_802B5620::~Struct_802B5620()
{
}

// 0x802B5744
bool Struct_802B5620::fn_vt0C()
{
    fn_addTrailers();
    return true;
}

// 0x802B59AC
bool Struct_802B5620::fn_vt18()
{
    fn_802B5B44();
    return true;
}

// 0x802B59D0
bool Struct_802B5620::fn_vt10(float dt)
{
    if (unk28 == 1) {
        bool done = false;
        if (!Struct_800B18E0::fn_vt10(dt)) {
            done = true;
        } else if (lbl_804E6760->fn_vt28() == 0) {
            done = true;
        } else {
            for (int i = 0; i < 4; i++) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
                if (pad != 0 && (fn_pressed(pad, 13) || fn_pressed(pad, 15))) {
                    done = true;
                    break;
                }
            }
        }
        if (done) {
            fn_802B5B44();
        }
    }
    if (unk28 == 0) {
        fn_802B5BB0();
    }
    return true;
}

// 0x802B5B44
void Struct_802B5620::fn_802B5B44()
{
    if (unk28 == 1) {
        fn_802B5BEC(true);
        lbl_804E6760->fn_vt10();
        fn_8006CA64("trailercompleted");
        unk28 = 0;
    }
}

// 0x802B5BB0
void Struct_802B5620::fn_802B5BB0()
{
    if (unk10 != 0) {
        static_cast<Struct_80179FA4*>(unk10)->fn_vt2C(3);
    }
}

// 0x802B5BEC
void Struct_802B5620::fn_802B5BEC(bool on)
{
    if (unk10 != 0) {
        if (on) {
            static_cast<Struct_80179FA4*>(unk10)->fn_8017B3AC(0.0f);
        } else {
            static_cast<Struct_80179FA4*>(unk10)->fn_8017B468(0.0f);
        }
    }
}

inline bool Struct_802B5620::fn_play(unsigned int i)
{
    if (i < unk2C.unk4) {
        Struct_8009A2A8 name = unk2C.unk0[i];
        if (fn_800B1A84(name.unk0, false, 0)) {
            fn_802B5BEC(false);
            unk28 = 1;
            return true;
        }
    }
    return false;
}

// 0x802B5C30
int fn_802B5C30(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    Struct_80179FA4* screen = (Struct_80179FA4*)fn_800213F0(lbl_804E674C);
    if (screen != 0) {
        Struct_802B5620* module =
            (Struct_802B5620*)(void*)screen->fn_8006202C("TrailerModule");
        if (module != 0 && screen->fn_vt2C(10)) {
            module->fn_802B5B44();
            if (module->fn_play(index)) {
                a_thread->PushUser(module->fn_8006CA14());
            } else {
                screen->fn_vt2C(3);
            }
        }
    }
    return GM_OK;
}

static inline bool fn_isPlaying()
{
    return lbl_804E6760->fn_vt28() != 0;
}

// 0x802B5E30
int fn_802B5E30(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(fn_isPlaying() != 0);
    return GM_OK;
}

// 0x802B5ECC
void fn_802B5ECC(gmMachine* a_machine)
{
    a_machine->RegisterLibrary(lbl_803A2060, 2);
}

gmFunctionEntry lbl_803A2060[] = {
    {"SBPlayFMV", fn_802B5C30},
    {"SBIsFMVPlaying", fn_802B5E30},
};
