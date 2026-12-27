// The file name is made up (the original's isn't known).
// The game's screen: the level being played with the HUD, the effects, the pause menu and the tally
// over it, and which of them are shown and stepped in each of the screen's states. The names are
// made up.
#include "game/system/unk_800D3630.h"
#include "game/ui/unk_800D4A20.h"
#include "game/ui/unk_801F65A4.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/menus/unk_801FD298.h"
#include "game/menus/unk_8025A154.h"
#include "game/menus/unk_802991A4.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DAB78.h"
#include "game/system/unk_800FD4DC.h"
#include "game/unk_ids.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/input/unk_80029550.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Defined elsewhere (the minigame picked, and whether the game's paused)
extern int lbl_804E5E58;
extern bool lbl_804E6750;

// Whether a pad's button was pressed this frame
static inline bool fn_pressed(Struct_80029550* pad, unsigned int button) {
    return (pad->unk18 & button) != 0 && (pad->unk14 & button) == 0;
}

// Whether a system is stepped, and whether it's drawn
static inline void fn_setStepped(Struct_8002A6E8* s, bool on) {
    s->unkC = on;
    s->fn_vt1C(on);
}

static inline void fn_setDrawn(Struct_8002A6E8* s, bool on) {
    s->unkD = on;
    s->fn_vt20(on);
}

// 0x800D3630
Struct_800D3630::Struct_800D3630(Struct_801F65A4* hud) {
    unk2C = hud;
    unk30 = 0;
    unk34 = 0;
    unk38 = false;
    unk39 = hud != 0;
}

// 0x800D369C
Struct_800D3630::~Struct_800D3630() {
}

// 0x800D36FC
// Starts the screen: makes the HUD (if it wasn't given one), the effects, the tally and the pause menu
void Struct_800D3630::fn_8002A754() {
    Struct_8017990C::fn_8002A754();
    if (unk2C == 0) {
        unk2C = new Struct_801F65A4;
        fn_800620CC(unk2C, Struct_8009A2A8("HUD"));
    }
    unk28 = new Struct_800D5114;
    fn_800620CC(unk28, Struct_8009A2A8("ScreenFx"));
    if (unk2C != 0) {
        if (lbl_804E5E58 >= 0) {
            if (fn_800C5BDC(lbl_804E5E58)->unkE4 != 0) {
                unk34 = new Struct_8025A154;
                unk34->unk28 = unk2C;
                fn_800620CC(unk34, Struct_8009A2A8("Tally"));
            }
        }
        unk30 = new Struct_801FD934;
        unk30->unk6C = unk2C;
        fn_800620CC(unk30, Struct_8009A2A8("InGamePause"));
    }
}

// 0x800D38A4
// Takes the HUD it was given to the front (and the effects after it)
bool Struct_800D3630::fn_vt0C() {
    bool ok = Struct_8017990C::fn_vt0C();
    if (unk39) {
        fn_800620CC(unk2C, Struct_8009A2A8("HUD"));
        fn_80062118(unk28);
        fn_800620CC(unk28, Struct_8009A2A8("ScreenFx"));
    }
    return ok;
}

// 0x800D3958
// Stops the screen: frees what it made
bool Struct_800D3630::fn_vt18() {
    Struct_8017990C::fn_vt18();
    if (unk34 != 0) {
        delete unk34;
        unk34 = 0;
    }
    if (unk2C != 0) {
        delete unk2C;
        unk2C = 0;
    }
    if (unk28 != 0) {
        delete unk28;
        unk28 = 0;
    }
    if (unk30 != 0) {
        delete unk30;
        unk30 = 0;
    }
    return true;
}

// 0x800D3A38
// Gives the screen another HUD (and makes the tally, effects and pause menu to go over it again)
void Struct_800D3630::fn_vt30(Struct_8002A6E8* hud) {
    if (unk2C != 0) {
        delete unk2C;
        unk2C = 0;
    }
    if (hud != 0) {
        unk2C = static_cast<Struct_801F65A4*>(hud);
        fn_800620CC(unk2C, Struct_8009A2A8("HUD"));
        if (unk34 != 0) {
            delete unk34;
            unk34 = 0;
        }
        unk34 = new Struct_8025A154;
        unk34->unk28 = unk2C;
        fn_800620CC(unk34, Struct_8009A2A8("Tally"));
        unk34->fn_vt0C();
        fn_80062118(unk28);
        fn_800620CC(unk28, Struct_8009A2A8("ScreenFx"));
        if (unk30 != 0) {
            delete unk30;
            unk30 = 0;
        }
        unk30 = new Struct_801FD934;
        unk30->unk6C = unk2C;
        fn_800620CC(unk30, Struct_8009A2A8("InGamePause"));
        unk30->fn_vt0C();
    }
}

// The pad of the i'th player of the profile picked
static inline int fn_playerPad(int i) {
    return lbl_804E69C0->fn_profile()->fn_player(i)->unkA8;
}

// 0x800D3C40
// Steps the screen on: loading (2) goes on to playing (3) when the level is loaded, playing waits
// for a player to press start to pause (6), and the tally (7) shows the HUD while it's on
bool Struct_800D3630::fn_vt10(float dt) {
    if (unk20 == 2) {
        if (!unk10->unk18 && unk10->unk1C != 0 && unk10->unk1C->unk38.unk4 == 0) {
            Struct_801F8B5C* loading = static_cast<Struct_801F8B5C*>(fn_8006202C("SBLoadingModule"));
            if (loading != 0) {
                if (loading->fn_801FCA10()) {
                    loading->fn_801FB468(true);
                    fn_vt2C(3);
                }
            } else {
                fn_vt2C(3);
            }
        }
        if (fn_801FC768() && !unk30->unkC) {
            unk30->fn_801FEC14();
        }
    } else if (unk20 == 3) {
        Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
        if (unk38 && level->unk1C0) {
            fn_setDrawn(unk10, true);
            unk38 = false;
        }
        if (!fn_801FC768()) {
            const char* levelName = level->unk14->unkC;
            bool anyPad = false;
            if (fn_800C8C24(levelName) && !lbl_804E69C0->fn_80103EB0(levelName)) {
                for (int i = 0; i < 4; i++) {
                    int pad = fn_playerPad(i);
                    if (pad >= 0) {
                        anyPad = true;
                        Struct_80029550* p = lbl_804E675C->fn_vt0C(pad, -1);
                        if (p != 0 && fn_pressed(p, 0x40)) {
                            fn_vt2C(6);
                            unk30->unk74 = pad;
                            break;
                        }
                    }
                }
            } else {
                for (int i = 0; i < 4; i++) {
                    if (i < (int)level->unk18C.unk4 && level->fn_800CBE1C(i) >= 0) {
                        anyPad = true;
                        int pad = level->fn_800CBE1C(i);
                        Struct_80029550* p = lbl_804E675C->fn_vt0C(pad, -1);
                        if (p != 0 && fn_pressed(p, 0x40)) {
                            fn_vt2C(6);
                            unk30->unk74 = pad;
                            break;
                        }
                    }
                }
            }
            if (!anyPad) {
                Struct_80029550* p = lbl_804E675C->fn_vt0C(0, -1);
                if (p != 0 && fn_pressed(p, 0x40)) {
                    fn_vt2C(6);
                    unk30->unk74 = 0;
                }
            }
        }
    } else if (unk20 == 7) {
        if (unk34->unk144 == 1 && !unk14->unkD) {
            fn_setDrawn(unk14, true);
            fn_setStepped(unk14, true);
        }
        if (unk34->unk144 == 2 && unk14->unkD) {
            fn_setDrawn(unk14, false);
            fn_setStepped(unk14, false);
        }
    }
    return Struct_8017990C::fn_vt10(dt);
}

// 0x800D4094
// Goes to a state of the screen (false if it can't from the one it's in): which systems are shown
// and stepped changes with it
bool Struct_800D3630::fn_vt2C(int state) {
    if (state == unk20) {
        return true;
    }
    if (!fn_80179DCC(state)) {
        switch (state) {
        case 5:
            if (unk20 != 3) {
                return false;
            }
            break;
        case 6: {
            bool inMinigame = false;
            if (fn_800DAB78() == fn_800C5BF0("mg_1006") || fn_800DAB78() == fn_800C5BF0("mg_1004") ||
                fn_800DAB78() == fn_800C5BF0("mg_1005") || fn_800DAB78() == fn_800C5BF0("mg_1007") ||
                fn_800DAB78() == fn_800C5BF0("mg_1008")) {
                inMinigame = true;
            }
            if (unk20 != 3 || fn_800C8A34(false) || inMinigame) {
                return false;
            }
            break;
        }
        case 7:
            if (unk20 != 3 && unk20 != 6) {
                return false;
            }
            break;
        default:
            return false;
        }
    }
    switch (unk20) {
    case 3:
        break;
    case 6:
        if (lbl_804E67C8 != 0) {
            lbl_804E67C8->unk64->fn_8004A040();
        }
        unk30->fn_801FECBC();
        break;
    case 7:
        unk34->fn_8025FE68();
        break;
    }
    fn_80179E80();
    Struct_8002A6E8* loading = fn_8006202C("SBLoadingModule");
    if (loading != 0) {
        fn_setStepped(loading, true);
        fn_setDrawn(loading, true);
    }
    Struct_8002A6E8* hud = fn_8006202C("HUD");
    if (hud != 0) {
        fn_setStepped(hud, true);
        fn_setDrawn(hud, true);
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
        fn_setStepped(unk10, true);
        if (unk2C != 0) {
            fn_setStepped(unk2C, true);
            fn_setDrawn(unk2C, true);
        }
        break;
    case 3:
        if (unk20 == 2) {
            lbl_804E675C->fn_80042004(0x2000000);
        }
        lbl_804E6750 = false;
        fn_8006202C("SBLoadingModule");
        fn_setStepped(unk10, true);
        unk38 = true;
        fn_setStepped(unk28, true);
        fn_setDrawn(unk28, true);
        if (unk2C != 0) {
            fn_setStepped(unk2C, true);
            fn_setDrawn(unk2C, true);
        }
        break;
    case 5:
        fn_setStepped(unk10, true);
        fn_setDrawn(unk10, true);
        break;
    case 6:
        lbl_804E6750 = true;
        if (lbl_804E67C8 != 0) {
            lbl_804E67C8->unk64->fn_80049D3C(true);
        }
        fn_setDrawn(unk10, true);
        fn_setDrawn(unk30, true);
        fn_setStepped(unk30, true);
        fn_setStepped(unk2C, true);
        fn_setDrawn(unk2C, true);
        unk30->fn_801FEC18();
        break;
    case 7:
        lbl_804E6750 = true;
        fn_setDrawn(unk10, true);
        fn_setDrawn(unk34, true);
        fn_setStepped(unk34, true);
        fn_setStepped(unk2C, true);
        fn_setDrawn(unk2C, true);
        fn_setStepped(unk28, true);
        fn_setDrawn(unk28, true);
        unk34->fn_8025FDD0();
        break;
    default:
        return false;
    }
    unk20 = state;
    return true;
}

// 0x800D46E0
// Steps the pause menu on
void Struct_800D3630::fn_800D46E0() {
    if (unk30 != 0) {
        unk30->fn_801FECF4();
    }
}

// 0x800D470C
int Struct_800D3630::fn_vt20() {
    return 1;
}
