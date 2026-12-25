// The file name is made up (the original's isn't known).
// The front end's screen: it makes the effects, the HUD, the level and character selects, the title
// and the trailers, shows the ones each of its states wants, moves on once a level has loaded, plays
// the title music, and clears the pad when it changes state. The names are made up.
// NON-MATCHING: 2 functions
#include "game/menus/unk_80179FA4.h"
#include "game/ui/unk_800D4A20.h"
#include "game/system/unk_800D5EF0.h"
#include "game/ui/unk_801F65A4.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/menus/unk_8026FD28.h"
#include "game/menus/unk_80293A48.h"
#include "game/menus/unk_80298B14.h"
#include "game/menus/unk_802991A4.h"
#include "game/movies/unk_802B5620.h"
#include "game/unk_ids.h"
#include "engine/input/unk_80029550.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/system/unk_80020014.h"

// unk_80020014.cpp
extern bool lbl_804E6750;

// Called when the music's done

// The movie played under the front end
const char* lbl_804E5A90 = "mg_1000.str";

// 0x80179FA4
Struct_80179FA4::Struct_80179FA4(Struct_801F65A4* hud) {
    unk2C = 0;
    unk30 = hud;
    unk34 = 0;
    unk38 = 0;
    unk3C = 0;
    unk40 = 0;
    unk44 = 0;
    unk28 = -1.0f;
}

// 0x8017A014
Struct_80179FA4::~Struct_80179FA4() {
}

// 0x8017A074
// Makes the level's systems and the front end's (the HUD only if it wasn't given one)
void Struct_80179FA4::fn_8002A754() {
    Struct_8017990C::fn_8002A754();
    unk2C = new Struct_800D5114;
    fn_800620CC(unk2C, Struct_8009A2A8("ScreenFx"));
    if (unk30 == 0) {
        unk30 = new Struct_801F65A4;
        fn_800620CC(unk30, Struct_8009A2A8("HUD"));
    }
    unk34 = new Struct_8026FD28;
    unk34->fn_80270580(unk30);
    fn_800620CC(unk34, Struct_8009A2A8("LevelSelectModule"));
    unk38 = new Struct_80293A48;
    fn_80294A74(unk38, unk30);
    fn_800620CC(unk38, Struct_8009A2A8("CharSelectModule"));
    unk3C = new Struct_80298B14;
    fn_800620CC(unk3C, Struct_8009A2A8("TitleModule"));
    unk40 = new Struct_802B5620;
    fn_800620CC(unk40, Struct_8009A2A8("TrailerModule"));
}

// 0x8017A28C
bool Struct_80179FA4::fn_vt0C() {
    fn_8006DDC0(lbl_804E5A90);
    bool hadHud = unk30->unkD8;
    bool ok = Struct_8017990C::fn_vt0C();
    if (hadHud) {
        fn_800620CC(unk30, Struct_8009A2A8("HUD"));
    }
    return ok;
}

// 0x8017A314
bool Struct_80179FA4::fn_vt18() {
    fn_8006DF34(lbl_804E5A90);
    if (unk44 != 0) {
        fn_8017B468(0.0f);
    }
    Struct_8017990C::fn_vt18();
    if (unk38 != 0) {
        delete unk38;
        unk38 = 0;
    }
    if (unk34 != 0) {
        delete unk34;
        unk34 = 0;
    }
    if (unk30 != 0) {
        delete unk30;
        unk30 = 0;
    }
    if (unk3C != 0) {
        delete unk3C;
        unk3C = 0;
    }
    if (unk40 != 0) {
        delete unk40;
        unk40 = 0;
    }
    if (unk2C != 0) {
        delete unk2C;
        unk2C = 0;
    }
    return true;
}

// 0x8017A470
// Once the level has loaded, starts it (or the pause after it); restarts the music when it's due
bool Struct_80179FA4::fn_vt10(float dt) {
    // NON-MATCHING: first draft
    if (unk20 == 2 && !unk10->unk18 && unk10->unk1C != 0 && unk10->unk1C->unk38.unk4 == 0) {
        bool ready = true;
        Struct_801F8B5C* loading =
            reinterpret_cast<Struct_801F8B5C*>(fn_8006202C("SBLoadingModule"));
        if (loading != 0) {
            if (loading->fn_801FCA10()) {
                loading->fn_801FB468(true);
            } else {
                ready = false;
            }
        }
        if (ready) {
            if (lbl_804E69B8 != 0) {
                fn_8017B3AC(0.0f);
                fn_vt2C(3);
            } else {
                fn_vt2C(8);
            }
        }
    }
    if (unk20 == 5 && unk14 != 0 && unk14->unkC0 == 4) {
        fn_vt2C(3);
    }
    if (unk28 > 0.0f) {
        unk28 -= dt;
        if (unk28 <= 0.0f) {
            fn_8017B3AC(0.0f);
        }
    }
    return Struct_8017990C::fn_vt10(dt);
}

// 0x8017A5F8
// Changes state: hides everything but the loading screen and the HUD, then shows what the new one
// wants (0 nothing, 1 and 2 loading, 3 playing, 5 to 7 the menus over a level, 8 the title, 9 the
// level, 10 the trailers)
bool Struct_80179FA4::fn_vt2C(int state) {
    // NON-MATCHING: first draft
    if (state == unk20) {
        return true;
    }
    if (!fn_80179DCC(state) && state != 8) {
        switch (state) {
        case 5:
            if (unk20 != 3) {
                return false;
            }
            break;
        case 6:
            if (unk20 != 3 && unk20 != 7) {
                return false;
            }
            break;
        case 7:
            if (unk20 != 3 && unk20 != 6) {
                return false;
            }
            break;
        case 9:
            if (unk20 != 3) {
                return false;
            }
            break;
        case 10:
            break;
        default:
            return false;
        }
    }
    fn_80179E80();
    Struct_8002A6E8* loading = fn_8006202C("SBLoadingModule");
    if (loading != 0) {
        fn_setSystemActive(loading, true);
        fn_setSystemShown(loading, true);
    }
    Struct_8002A6E8* hud = fn_8006202C("HUD");
    if (hud != 0) {
        fn_setSystemActive(hud, true);
        fn_setSystemShown(hud, true);
    }
    fn_80179F2C();
    switch (state) {
    case 0:
        break;
    case 1:
        lbl_804E675C->fn_80041FE8(0x2000000);
        break;
    case 2:
        if (unk20 == 0) {
            lbl_804E675C->fn_80041FE8(0x2000000);
        }
        fn_setSystemActive(unk10, true);
        break;
    case 3:
        if (unk20 == 2) {
            lbl_804E675C->fn_80042004(0x2000000);
        }
        lbl_804E6750 = 0;
        fn_setSystemActive(unk10, true);
        fn_setSystemShown(unk10, true);
        fn_setSystemActive(unk2C, true);
        fn_setSystemShown(unk2C, true);
        fn_setSystemActive(unk30, true);
        fn_setSystemShown(unk30, true);
        fn_setSystemActive(unk14, false);
        fn_setSystemShown(unk14, false);
        fn_setSystemActive(unk38, false);
        fn_setSystemShown(unk38, false);
        fn_setSystemActive(unk34, false);
        fn_setSystemShown(unk34, false);
        fn_setSystemActive(unk3C, false);
        fn_setSystemShown(unk3C, false);
        fn_setSystemActive(unk40, false);
        fn_setSystemShown(unk40, false);
        break;
    case 5:
        fn_setSystemActive(unk10, true);
        fn_setSystemShown(unk10, true);
        fn_setSystemActive(unk30, true);
        fn_setSystemShown(unk30, true);
        fn_setSystemActive(unk14, true);
        fn_setSystemShown(unk14, true);
        fn_setSystemActive(unk38, false);
        fn_setSystemShown(unk38, false);
        fn_setSystemActive(unk34, false);
        fn_setSystemShown(unk34, false);
        fn_setSystemActive(unk3C, false);
        fn_setSystemShown(unk3C, false);
        fn_setSystemActive(unk40, false);
        fn_setSystemShown(unk40, false);
        break;
    case 6:
        fn_setSystemActive(unk10, true);
        fn_setSystemShown(unk10, true);
        fn_setSystemActive(unk30, true);
        fn_setSystemShown(unk30, true);
        fn_setSystemActive(unk14, false);
        fn_setSystemShown(unk14, false);
        fn_setSystemActive(unk38, true);
        fn_setSystemShown(unk38, true);
        fn_setSystemActive(unk34, true);
        fn_setSystemShown(unk34, false);
        fn_setSystemActive(unk3C, false);
        fn_setSystemShown(unk3C, false);
        fn_setSystemActive(unk40, false);
        fn_setSystemShown(unk40, false);
        break;
    case 7:
        fn_setSystemActive(unk10, true);
        fn_setSystemShown(unk10, true);
        fn_setSystemActive(unk30, true);
        fn_setSystemShown(unk30, true);
        fn_setSystemActive(unk14, false);
        fn_setSystemShown(unk14, false);
        fn_setSystemActive(unk38, true);
        fn_setSystemShown(unk38, false);
        fn_setSystemActive(unk34, true);
        fn_setSystemShown(unk34, true);
        fn_setSystemActive(unk3C, false);
        fn_setSystemShown(unk3C, false);
        fn_setSystemActive(unk40, false);
        fn_setSystemShown(unk40, false);
        break;
    case 8:
        if (unk20 == 2) {
            lbl_804E675C->fn_80042004(0x2000000);
        }
        fn_setSystemActive(unk10, false);
        fn_setSystemShown(unk10, false);
        fn_setSystemActive(unk30, true);
        fn_setSystemShown(unk30, true);
        fn_setSystemActive(unk14, false);
        fn_setSystemShown(unk14, false);
        fn_setSystemActive(unk38, false);
        fn_setSystemShown(unk38, false);
        fn_setSystemActive(unk34, false);
        fn_setSystemShown(unk34, false);
        fn_setSystemActive(unk40, false);
        fn_setSystemShown(unk40, false);
        fn_setSystemActive(unk3C, true);
        fn_setSystemShown(unk3C, true);
        break;
    case 9:
        if (unk44 != 0) {
            fn_8017B468(0.0f);
        }
        fn_setSystemActive(unk10, true);
        fn_setSystemShown(unk10, true);
        break;
    case 10:
        if (unk20 == 2) {
            lbl_804E675C->fn_80042004(0x2000000);
        }
        fn_setSystemActive(unk10, false);
        fn_setSystemShown(unk10, false);
        fn_setSystemActive(unk30, false);
        fn_setSystemShown(unk30, false);
        fn_setSystemActive(unk14, false);
        fn_setSystemShown(unk14, false);
        fn_setSystemActive(unk38, false);
        fn_setSystemShown(unk38, false);
        fn_setSystemActive(unk34, false);
        fn_setSystemShown(unk34, false);
        fn_setSystemActive(unk3C, false);
        fn_setSystemShown(unk3C, false);
        fn_setSystemActive(unk40, true);
        fn_setSystemShown(unk40, true);
        break;
    default:
        return false;
    }
    unk20 = state;
    return true;
}

// 0x8017B3AC
void Struct_80179FA4::fn_8017B3AC(float fade) {
    unk28 = -1.0f;
    if (unk44 != 0) {
        return;
    }
    Struct_8005DF84* world = lbl_804E67C8;
    if (world != 0) {
        unk44 = world->unk64->fn_80048FD4(Struct_8009A2A8("mus_title.wav"), false, fade);
        if (unk44 != 0) {
            unk44->fn_whenDone(fn_80047788, &unk44);
        }
    }
}

// 0x8017B468
void Struct_80179FA4::fn_8017B468(float fade) {
    unk28 = -1.0f;
    if (unk44 != 0) {
        unk44->fn_whenDone(0, 0);
        unk44->fn_80047AB4(fade, false);
        unk44 = 0;
    }
}

// 0x8017B4C4
int Struct_80179FA4::fn_vt20() {
    return 2;
}
