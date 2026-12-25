// The file name is made up (the original's isn't known).
// The screen that plays the movies the game starts with: it lists them, plays each in turn (some
// can be skipped), and loads the fonts. The names are made up.
// NON-MATCHING: 2 functions
#include "game/movies/unk_8028AE88.h"
#include "engine/sound/unk_8007490C.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DAB78.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/input/unk_8006FB30.h"
#include <new>

#pragma explicit_zero_data on
bool lbl_804E6180 = false;
#pragma explicit_zero_data reset
bool lbl_804E6181 = true;
bool lbl_804E6182 = true;
bool lbl_804E6183 = true;

// Lists the movies (it's inlined into fn_vt0C, so the linker dropped it)
void Struct_8028AE88::fn_addMovies()
{
    unk18.fn_8004C8C4(0);
    unk28.fn_resize(0);
    unk18.fn_add("license.fmv");
    unk28.fn_80009A94(lbl_804E6180);
    unk18.fn_add("nicksplash.fmv");
    unk28.fn_80009A94(lbl_804E6181);
    unk18.fn_add("thqsplash.fmv");
    unk28.fn_80009A94(lbl_804E6182);
    unk18.fn_add("thqaussplash.fmv");
    unk28.fn_80009A94(lbl_804E6183);
}

// 0x8028AE88
Struct_8028AE88::Struct_8028AE88() : unk10(0), unk14(0)
{
    // NON-MATCHING: first draft
}

// 0x8028AF04
Struct_8028AE88::~Struct_8028AE88()
{
}

// 0x8028AFA4
// Makes the movie player and adds it
void Struct_8028AE88::fn_8002A754()
{
    unk10 = new Struct_800B18E0();
    fn_800620CC(unk10, "FMV");
}

// 0x8028B018
// Starts: lists the movies, plays the first and loads the fonts
bool Struct_8028AE88::fn_vt0C()
{
    if (!Struct_80061FC8::fn_vt0C()) {
        return false;
    }
    if (lbl_804E6758 != 0) {
        lbl_804E6758->fn_vt0C("common.sounds");
    }
    fn_addMovies();
    unk3C = 0;
    unk10->fn_setStepped(true);
    fn_vt24(2);
    fn_8002018C("boot.fon");
    fn_8002018C("sbcountdown.fon");
    fn_8002018C("sbheadings.fon");
    fn_8002018C("sbhud.fon");
    fn_8002018C("sblevelselect.fon");
    fn_8002018C("sbloading.fon");
    fn_8002018C("sbloadingheader.fon");
    fn_8002018C("sbmenu.fon");
    fn_8002018C("sbmenutitle.fon");
    fn_8002018C("sboptions.fon");
    fn_8002018C("sbparagraph.fon");
    fn_8002018C("sbpausemenu.fon");
    fn_8002018C("sbspongeboy.fon");
    fn_8002018C("sbspongeboywhite.fon");
    fn_8002018C("sbtallyname.fon");
    fn_8002018C("sbtallyscore.fon");
    fn_8002018C("sbtallytitle.fon");
    fn_8002018C("sbtextmessage.fon");
    fn_8002018C("sbcharselprompts.fon");
    fn_8002018C("sbprogressmap.fon");
    return true;
}

// Whether the pad's button (through its map) was pressed this frame
static inline bool fn_pressed(Struct_80029550* pad, unsigned char button)
{
    int bit = 1 << (pad->unkC != 0 ? pad->unkC[button] : button);
    return (pad->unk18 & bit) && !(pad->unk14 & bit);
}

// 0x8028B450
// Stops: frees the fonts it loaded and its movie player
bool Struct_8028AE88::fn_vt18()
{
    fn_80020288();
    bool result = Struct_80061FC8::fn_vt18();
    if (unk10 != 0) {
        delete unk10;
        unk10 = 0;
    }
    return result;
}

// 0x8028B4C4
// Starts the next movie once one's done, and lets the players skip or leave them
bool Struct_8028AE88::fn_vt10(float dt)
{
    // NON-MATCHING: first draft
    if (unk14 == 2) {
        if (unk3C >= unk18.unk4) {
            fn_80020288();
            fn_800DAB98(5);
            return true;
        }
        unk38 = unk3C;
        unk10->fn_800B1A84(Struct_8009A2A8(unk18.unk0[unk3C]).unk0, false, 0);
        unk3C++;
        fn_vt24(4);
    } else if (unk14 == 4) {
        if (lbl_804E6760->fn_vt28() == 0) {
            fn_vt24(2);
        } else {
            for (int i = 0; i < 4; i++) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
                if (pad != 0 && unk28.unk0[unk38]) {
                    if (fn_pressed(pad, 0xD)) {
                        unk10->fn_800B1B1C(true);
                        lbl_804E6760->fn_vt10();
                        fn_vt24(2);
                    }
                    if (fn_pressed(pad, 0xF)) {
                        unk10->fn_800B1B1C(true);
                        lbl_804E6760->fn_vt10();
                        fn_80020288();
                        fn_800DAB98(5);
                        return true;
                    }
                }
            }
        }
    }
    return Struct_80061FC8::fn_vt10(dt);
}

// 0x8028B734
bool Struct_8028AE88::fn_vt24(int state)
{
    if (state == unk14) {
        return true;
    }
    switch (state) {
    case 1:
        return fn_vt24(2);
    case 3:
        return fn_vt24(4);
    case 2:
        unk10->fn_setDrawn(false);
        break;
    case 4:
        unk10->fn_setDrawn(true);
        break;
    default:
        return false;
    }
    unk14 = state;
    return true;
}
