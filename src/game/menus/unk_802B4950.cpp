// The file name is made up (the original's isn't known).
// The start of the boot screen (the rest is in unk_802B4E70.cpp): it makes the boot module, the
// renderer and the HUD. The names are made up.
#include "game/menus/unk_802B4950.h"
#include "game/menus/unk_802B4E70.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DAB78.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "game/ui/unk_801F65A4.h"
#include "game/menus/unk_802991A4.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/rendering/unk_80062F18.h"

extern const char* lbl_804E6310;  // the renderer's name (unk_802B4E70.cpp)

extern "C" {
RwRaster* RwRasterClear(int value);
RwRaster* RwRasterPopContext();
RwRaster* RwRasterPushContext(RwRaster* raster);
}

// 0x802B4950
Struct_802B4950::Struct_802B4950() : unk10(0), unk14(false), unk18(0), unk1C(0)
{
}

// 0x802B49B4
Struct_802B4950::~Struct_802B4950()
{
}

// 0x802B4A24
bool Struct_802B4950::fn_vt0C()
{
    bool ok = Struct_80061FC8::fn_vt0C();
    if (unk18 != 0) {
        unk18->fn_vt24();
    }
    return ok;
}

// Sets whether a system's stepped on, and whether it's drawn
static inline void fn_setStepped(Struct_8002A6E8* s, bool b)
{
    s->unkC = b;
    s->fn_vt1C(b);
}
static inline void fn_setDrawn(Struct_8002A6E8* s, bool b)
{
    s->unkD = b;
    s->fn_vt20(b);
}

// 0x802B4A78
void Struct_802B4950::fn_8002A754()
{
    unk18 = static_cast<Struct_802B4E70*>(fn_800959F4(sizeof(Struct_802B4E70), 0));
    new (unk18) Struct_802B4E70;
    fn_800620CC(unk18, "SBBootModule");
    fn_setStepped(unk18, true);
    fn_setDrawn(unk18, true);
    unk1C = static_cast<Struct_802991A4*>(fn_800959F4(sizeof(Struct_802991A4), 0));
    new (unk1C) Struct_802991A4;
    fn_800620CC(unk1C, lbl_804E6310);
    unk10 = static_cast<Struct_801F65A4*>(fn_800959F4(sizeof(Struct_801F65A4), 0));
    new (unk10) Struct_801F65A4;
    fn_800620CC(unk10, "HUD");
    fn_80299770(unk10);
}

// 0x802B4BD0
bool Struct_802B4950::fn_vt10(float dt)
{
    Struct_80061FC8::fn_vt10(dt);
    if (unk18->unk18 == 1) {
        if (unk1C != 0 && !unk1C->Struct_8002A6E8::unkC) {
            fn_setStepped(unk1C, true);
            fn_setDrawn(unk1C, true);
        }
    } else {
        if (unk1C != 0 && unk1C->Struct_8002A6E8::unkC) {
            fn_setStepped(unk1C, false);
            fn_setDrawn(unk1C, false);
        }
        if (unk18->fn_vt28()) {
            fn_800DAB98(2);
        }
    }
    return true;
}

// 0x802B4CE0
bool Struct_802B4950::fn_vt14(float dt)
{
    if (unk18->fn_802B52DC()) {
        RwRasterPushContext(lbl_804E676C->unk4);
        RwRasterClear(0);
        RwRasterPopContext();
        unk14 = true;
    } else if (unk14) {
        unk14 = false;
    }
    return Struct_80061FC8::fn_vt14(dt);
}

// 0x802B4D68
bool Struct_802B4950::fn_vt18()
{
    Struct_80061FC8::fn_vt18();
    if (unk18 != 0) {
        fn_80062118(unk18);
        unk18->~Struct_802B4E70();
        fn_80095A24(unk18);
        unk18 = 0;
    }
    if (unk1C != 0) {
        fn_80062118(unk1C);
        unk1C->~Struct_802991A4();
        fn_80095A24(unk1C);
        unk1C = 0;
    }
    if (unk10 != 0) {
        fn_80062118(unk10);
        unk10->~Struct_801F65A4();
        fn_80095A24(unk10);
        unk10 = 0;
    }
    return true;
}

// 0x802B4E4C
bool Struct_802B4E70::fn_vt28()
{
    return unk18 >= 2;
}

// 0x802B4E68
int Struct_802B4950::fn_vt20()
{
    return 3;
}
