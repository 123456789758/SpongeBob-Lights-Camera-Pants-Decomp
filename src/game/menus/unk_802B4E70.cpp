// The file name is made up (the original's isn't known).
// The boot module: loads the boot strings and the HUD's font, shows the boot layout and then the
// memory card's, and ends once the memory card's been dealt with. The names are made up.
#include "game/menus/unk_802B4E70.h"
#include "game/menus/unk_802B4950.h"
#include "game/system/unk_800DA9D0.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/unk_801F65A4.h"
#include "game/menus/unk_802991A4.h"
#include "game/system/unk_800D1A88.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include <new>

struct RwRaster;
extern "C" {
RwRaster* RwRasterPushContext(RwRaster* raster);
RwRaster* RwRasterPopContext();
RwRaster* RwRasterClear(int value);
}

extern Struct_800D1BE8* lbl_804E69A0;
// What lbl_804E6764 points at, as this unit calls it: the calls pass no arguments, and nothing ever
// sets it (unk_80020014.h types it as the movie screen, Struct_800B30C4)
class Struct_802B4E70_Movie {
public:
    virtual void fn_vt08();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    virtual void fn_vt14();
};
extern const char* lbl_804E6310;
const char* lbl_804E6310 = "BootModeFSM";  // the renderer's name

// The strings, the HUD's font, and the two layouts
static const char lbl_80391590[] = "boot.str";
static const char lbl_8039159C[] = "sbhud.fon";
static const char lbl_803915A8[] = "BootModuleLayout";
static const char lbl_803915BC[] = "BootModuleLayoutMemCard";

// 0x802B4E70
Struct_802B4E70::Struct_802B4E70()
    : unk18(0), unk1C(0.0f), unk20(false), unk21(true), unk24(0), unkA0(0)
{
}

// 0x802B4F08
Struct_802B4E70::~Struct_802B4E70()
{
}

// 0x802B4F8C
bool Struct_802B4E70::fn_vt0C()
{
    fn_802B5388(unk18, true);
    if (lbl_804E6764 != 0) {
        reinterpret_cast<Struct_802B4E70_Movie*>(lbl_804E6764)->fn_vt14();
    }
    unk28.unk0->fn_8009EFA8("MenuMemCard");
    unk20 = fn_80020510(lbl_8039159C);
    fn_8006DDC0(lbl_80391590);
    return true;
}

// 0x802B5010
bool Struct_802B4E70::fn_vt24()
{
    Struct_801F65A4* hud = fn_802B5330();
    hud->fn_vt58(lbl_803915A8, Struct_8009A2A8::fn_empty());
    hud->fn_vt70(lbl_803915A8);
    Struct_801E1A2C* screen = hud->fn_vt58(lbl_803915BC, Struct_8009A2A8::fn_empty());
    if (fn_802B5360() != 0) {
        fn_802B5360();
        fn_80299888(screen);
    }
    return true;
}

// 0x802B511C
bool Struct_802B4E70::fn_vt18()
{
    Struct_801F65A4* hud = fn_802B5330();
    hud->fn_vt60(lbl_803915A8);
    hud->fn_vt60(lbl_803915BC);
    unk24 = 0;
    if (unk20) {
        fn_8002084C(lbl_8039159C);
        unk20 = false;
    }
    fn_8006DF34(lbl_80391590);
    return true;
}

// 0x802B51F8
bool Struct_802B4E70::fn_vt10(float dt)
{
    if (fn_vt28()) {
        return true;
    }
    if (lbl_804E6764 != 0) {
        reinterpret_cast<Struct_802B4E70_Movie*>(lbl_804E6764)->fn_vt0C();
    }
    switch (unk18) {
    case 0:
        if (fn_802B54E0(dt)) {
            fn_802B5388(unk18 + 1, false);
        }
        break;
    case 1:
        if (fn_802B54E8(dt)) {
            fn_802B5388(unk18 + 1, false);
        }
        break;
    }
    return true;
}

// 0x802B52DC
bool Struct_802B4E70::fn_802B52DC()
{
    Struct_801F65A4* hud = fn_802B5330();
    if (hud != 0 && hud->unk54 != 0) {
        return hud->unk54->fn_801E20B0() > 0;
    }
    return false;
}

// 0x802B5328
bool Struct_802B4E70::fn_vt14(float dt)
{
    return true;
}

// 0x802B5330
Struct_801F65A4* Struct_802B4E70::fn_802B5330() const
{
    return static_cast<Struct_801F65A4*>(
        ((Struct_80061FC8*)unk10)->fn_8006202C("HUD"));
}

// 0x802B5360
Struct_802991A4* Struct_802B4E70::fn_802B5360() const
{
    return static_cast<Struct_802991A4*>(
        ((Struct_80061FC8*)unk10)->fn_8006202C(lbl_804E6310));
}

// 0x802B5388
void Struct_802B4E70::fn_802B5388(int state, bool force)
{
    if (unk18 != state || force) {
        Struct_801F65A4* hud =
            static_cast<Struct_801F65A4*>(((Struct_80061FC8*)unk10)->fn_8006202C("HUD"));
        switch (unk18) {
        case 0:
            if (unk24 != 0) {
                unk24->fn_vt28(false);
            }
            break;
        case 1:
            hud->fn_vt70(lbl_803915A8);
            break;
        }
        switch (state) {
        case 1:
            if (lbl_804E69A0 != 0) {
                lbl_804E69A0->fn_vt14("S_BOOTSCAN");
            }
            hud->fn_vt70(lbl_803915BC);
            break;
        }
        unk18 = state;
        unk1C = 0.0f;
        unk21 = true;
    }
}

// 0x802B54E0
bool Struct_802B4E70::fn_802B54E0(float dt)
{
    return true;
}

// Whether the button went down this frame
static inline bool fn_pressed(const Struct_80029550* pad, unsigned int button)
{
    return (pad->unk18 & button) && !(pad->unk14 & button);
}

// 0x802B54E8
bool Struct_802B4E70::fn_802B54E8(float dt)
{
    bool done = false;
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, 0x20000);
    if (pad != 0) {
        if (fn_pressed(pad, 0x200) || pad->unk33[5] < -45) {
            unk1C = 0.0f;
        } else if (fn_pressed(pad, 0x400) || pad->unk33[5] > 45) {
            unk1C = 0.0f;
        }
    }
    if (((Struct_80061FC8*)unk10)->fn_8006202C(lbl_804E6310) != 0) {
        unkA0 = static_cast<Struct_802991A4*>(((Struct_80061FC8*)unk10)->fn_8006202C(lbl_804E6310))
                    ->unkC0;
    }
    switch (unkA0) {
    case 2:
        unk1C = 0.0f;
        break;
    case 3:
        break;
    case 4:
        done = true;
        break;
    }
    return done;
}
