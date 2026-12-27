// The file name is made up (the original's isn't known).
// The loading screen module, which loads a minigame's resources behind a screen, with tips, a
// rehearsal menu and a continue prompt, and the game's system that runs it next to the HUD. The
// names are made up.

#include "game/menus/unk_801F8B5C.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/ui/unk_801F65A4.h"
#include "game/system/unk_800FD4DC.h"
#include "game/system/unk_800D3630.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/system/unk_800DAB78.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800C5BDC.h"
#include "game/unk_ids.h"
#include "engine/text/unk_80020014.h"
#include "engine/system/unk_8002096C.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/world/unk_8006E550.h"
#include "engine/text/unk_800A14C0.h"
#include "game/rendering/unk_8010BC20.h"
#include "gmCallScript.h"

extern "C" {
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* color, int clearMode);
RwCamera* RwCameraShowRaster(RwCamera* camera, void* device, unsigned int flags);
}

extern RwCamera* lbl_804E6754;             // unk_8002096C.cpp
extern void (*lbl_804E6A70)();             // unk_801F377C.cpp
extern const char* lbl_804E5E68;           // unk_801FD298.cpp
extern const float lbl_804E9F00;           // unk_801FD298.cpp
extern const float lbl_804E9F04;           // unk_801FD298.cpp

bool fn_8005FA44();  // unk_8005D11C.cpp
bool fn_80067D4C();  // unk_80065254.cpp

inline void fn_801FC66C();
void fn_801FC570(void* data);
void fn_801FC594(void* data);

// Sets what a sound calls when it ends
static inline void fn_setCallback(Struct_800477D4* s, void (*func)(Struct_800477D4*, void*, int),
                                  void* data) {
    s->unk54 = func;
    s->unk58 = data;
}

bool lbl_804E6A88;
void* lbl_804E6A8C;
const char* lbl_804E5E50[2] = {"999-216", "999-217"};
int lbl_804E5E58 = -1;

// The names of the loading screen's list of panes and its layout
static const char lbl_8038CCB0[] = "SBLoadingPane";
static const char lbl_8038CCC0[] = "SBLoadingScreenLayout";

// The loading screen's fonts
static const char lbl_8038CCD8[3][0x40] = {"sbloading.fon", "sbloadingheader.fon", "sbpausemenu.fon"};

// The boot loading screen's texture, strings and font
static const char lbl_8038CD98[] = "tex_hud_loadquarter";
static const char lbl_8038CDAC[] = "boot.str";
static const char lbl_8038CDB8[] = "sbloadingheader.fon";

// The rehearsal menu's names, textures and font
static const char lbl_8038CDCC[] = "RehearsalMenu";
static const char lbl_8038CDDC[] = "tex_hud_black";
static const char lbl_8038CDEC[] = "tx1_hud_watersquare";
static const char lbl_8038CE00[] = "sbpausemenu.fon";
static const char lbl_8038CE10[] = "tex_fe_blacksolid";
static const char lbl_804E9EB8[] = "";

// The kind of screen for some minigames
struct Struct_801FB80C_Type {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
};
static const Struct_801FB80C_Type lbl_8038CE24[24] = {
    {"mg_0001", 0}, {"mg_0018", 0}, {"mg_0043", 0}, {"mg_0005", 1}, {"mg_0035", 1},
    {"mg_0026", 1}, {"mg_0027", 2}, {"mg_0032", 2}, {"mg_0028", 2}, {"mg_0013", 3},
    {"mg_0033", 3}, {"mg_0036", 3}, {"mg_0002", 4}, {"mg_0017", 4}, {"mg_0004", 4},
    {"mg_0019", 5}, {"mg_0044", 5}, {"mg_0015", 5}, {"mg_0045", 6}, {"mg_0012", 6},
    {"mg_0042", 6}, {"mg_0011", 7}, {"mg_0006", 7}, {"mg_0010", 7},
};

// The kind of screen for a minigame (-1 if it has none of its own)
inline int fn_loadingScreenType(const char* name) {
    for (unsigned int i = 0; i < 24; i++) {
        if (stricmp(lbl_8038CE24[i].unk0, name) == 0) {
            return lbl_8038CE24[i].unk4;
        }
    }
    return -1;
}

// 0x801F8B5C
Struct_801F8B5C::Struct_801F8B5C()
    : unk84(0), unk98(0.0f, 0.0f, 0.0f, 0.0f), unkA8(0.0f, 0.0f, 0.0f, 1.0f), unkC3(false),
      unk100(false), unk101(false), unk104(0), unk108(0), unk10C(-1),
      unk110(false), unk114(0), unk118(0), unk130(false), unk131(false),
      unk132(false), unk133(false), unk134(false), unk135(false), unk136(false), unk137(false),
      unk168(-1), unk16C(0) {
    unkC0[0] = false;
    unkC0[1] = false;
    unkC0[2] = false;
    unkE4 = -1;
    unkE8 = -1;
    unk8E = false;
    unk8D = false;
    unk8C = false;
    unkBC = 0;
    unkB8.fn_8009A2FC();
    unk88 = 2;
}

// 0x801F8D74
// Frees the strings and fonts it loaded
Struct_801F8B5C::~Struct_801F8B5C() {
    if (unkF8.fn_length() != 0) {
        fn_8006DF34(unkF8.fn_80069074());
        unkF8.fn_8009A2FC();
    }
    for (unsigned int i = 0; i < 3; i++) {
        if (unkC0[i]) {
            fn_8002084C(lbl_8038CCD8[i]);
        }
    }
    if (gmCallScript::BeginGlobal("OnLoadingScreenDestroy")) {
        gmCallScript::End();
    }
}

// 0x801F9090
bool Struct_801F8B5C::fn_vt0C() {
    return true;
}

// 0x801F9098
// Runs the current phase
bool Struct_801F8B5C::fn_vt10(float dt) {
    Struct_8010BFDC* fade = lbl_804E6A20->unk4;
    if (fade == 0) {
        return false;
    }
    if (fn_isWaiting() && fn_801FA6AC()) {
        return true;
    }
    if (fn_isSkippable()) {
        if (fn_800C8A34(true)) {
            unk110 = true;
        } else if (((Struct_800CB2A0*)lbl_804E67C8)->fn_800CC390(0xC, true)) {
            unk110 = true;
        }
    }
    switch (unk88) {
    case 2:
        fn_801F9B64(dt);
        break;
    case 3:
        if (fn_8010CE40(fade)) {
            unk88 = 4;
        }
        break;
    case 4:
        fn_801F9EC0(dt);
        break;
    case 1:
        fn_801F9A18(dt);
        break;
    case 5:
        fn_801F9FA4(dt);
        break;
    case 6:
        if (fn_8010CE40(fade) && fn_801FA0A8()) {
            unk10->fn_80062118(this);
            fn_vt18();
            delete this;
            return false;
        }
        break;
    }
    if (unk101) {
        fn_801FB4B0();
    }
    if (unk84 == 1 || unk84 == 2) {
        fn_801F92E4(0.01f);
    }
    Struct_801F8A00::fn_vt10(dt);
    return true;
}

// 0x801F92E4
// Lets the script animate the screen (at most every minTime seconds)
bool Struct_801F8B5C::fn_801F92E4(float minTime) {
    float t = unk138.fn_elapsed();
    if (t < minTime) {
        return false;
    }
    unk138.fn_restart();
    if (unk104 != 0 && unk88 >= 4 && unk131) {
        Struct_801E1A2C* screen = fn_801FA140();
        if (unk137) {
            if (gmCallScript::BeginGlobal("OnFrontEndLoadingScreenUpdate")) {
                int result = 0;
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->fn_801E2C3C());
                gmCallScript::AddParamFloat(t);
                if (unk16C < 2) {
                    if (unk168 < 0) {
                        if (unk158.unk4 == 0) {
                            fn_801FBFFC();
                        }
                        unsigned int n = unk158.unk4;
                        if (n != 0) {
                            unsigned int i = rand() % n;
                            unk168 = unk158.unk0[i];
                            unk158.fn_removeAt(i);
                        }
                    }
                    gmCallScript::AddParamInt(unk168);
                } else {
                    gmCallScript::AddParamInt(-1);
                }
                gmCallScript::End();
                if (result != 0) {
                    unk168 = -1;
                    unk16C++;
                }
                return true;
            }
        } else {
            if (gmCallScript::BeginGlobal("OnLoadingScreenUpdate")) {
                gmCallScript::AddParamUser(screen->fn_801E2C3C());
                gmCallScript::AddParamFloat(t);
                gmCallScript::AddParamString(lbl_8038CCB0);
                gmCallScript::End();
                return true;
            }
        }
    }
    return false;
}

// 0x801F9A18
// Phase 1: the rehearsal menu
void Struct_801F8B5C::fn_801F9A18(float dt) {
    if (!unk133) {
        Struct_801F65A4* gui = fn_801FA1B0();
        gui->unkEC = unk114;
        unk11C.unk4->fn_801E8CDC(0.7f, 0.5f);
        unk133 = true;
    } else {
        int old = lbl_804C30D8.unkC;
        lbl_804C30D8.unkC = 0x1000000;
        lbl_804C30D8.unk15 = true;
        if (lbl_804C30D8.fn_down(1)) {
            unk118->fn_80263414(3);
        } else if (lbl_804C30D8.fn_down(0)) {
            unk118->fn_80263414(2);
        } else if (lbl_804C30D8.fn_down(13) || lbl_804C30D8.fn_down(10)) {
            unk118->fn_802634A8();
        }
        lbl_804C30D8.unkC = old;
    }
}

// 0x801F9B64
// Phase 2: waits for the screen's resources, then fades it in
void Struct_801F8B5C::fn_801F9B64(float dt) {
    Struct_8010BFDC* fade = lbl_804E6A20->unk4;
    unk18.fn_80064AA8();
    bool ready = unk60.unk10 || unk60.unkC == 0;
    if (gmCallScript::BeginGlobal("AreLoadingScreenResourcesLoaded")) {
        int result = 0;
        gmCallScript::SetReturnInt(result);
        gmCallScript::End();
        if (result == 0) {
            ready = false;
        }
    }
    bool idle = !fn_80067D4C();
    if (unk84 == 0) {
        if (ready && idle && fn_8010CE40(fade)) {
            fn_801FA6D4(1);
        }
    } else if (unk88 == 2) {
        if (!unk132) {
            Struct_801F65A4* gui = fn_801FA1B0();
            gui->fn_vt98(lbl_8038CCC0, true);
            fn_801FA140()->fn_801E1FD8(0.0f, 0.0f);
            unk132 = true;
        }
        if (ready && idle && fn_8010CE40(fade)) {
            fn_801FC5F8();
            unk88 = 3;
            fn_8010CC1C(fade, 0.225f, &unk98, 0);
            fn_801FA140()->fn_801E1FD8(1.0f, 0.0f);
        }
    }
}

// 0x801F9EC0
// Phase 4: starts the sound, and shows the continue prompt once it can
void Struct_801F8B5C::fn_801F9EC0(float dt) {
    if (unkB8.fn_length() != 0 && fn_isShown()) {
        lbl_804E67C8->unk64->fn_8004A2E4(0.0f);
        unkBC = lbl_804E67C8->unk64->fn_80048FD4(unkB8, false, 0.0f);
        if (unkBC != 0) {
            fn_setCallback(unkBC, fn_80047788, &unkBC);
            unkBC->fn_80047CC4(1.0f);
            unkB8.fn_8009A2FC();
        }
    }
    if (unk84 == 1 && fn_801FC5FC() && unk100) {
        fn_801FA6D4(2);
    }
}

// 0x801F9FA4
// Phase 5: fades out
void Struct_801F8B5C::fn_801F9FA4(float dt) {
    Struct_8010BFDC* fade = lbl_804E6A20->unk4;
    if (fn_8010CE40(fade)) {
        unk88 = 6;
        Struct_801F8B5C_Color color = unkA8;
        color.alpha = 0.0f;
        fn_801FB390();
        fn_8010CC1C(fade, 0.0f, &color, 0);
        Struct_801F65A4* gui = fn_801FA1B0();
        if (gui != 0) {
            gui->unkEC = 0;
            for (unsigned int i = 0; i < unkD4.unk4; i++) {
                gui->fn_vt98(unkD4.unk0[i], true);
            }
        }
        lbl_804E67C8->unk64->fn_8004A2E4(1.0f);
    }
}

// 0x801FA0A8
// Phase 6: tells the scripts it's done
bool Struct_801F8B5C::fn_801FA0A8() {
    fn_8006CA64("finished");
    unk88 = 7;
    if (lbl_804E674C == 1) {
        Struct_800C8D3C* screen = fn_800213F0(lbl_804E674C);
        if (screen != 0 && fn_isShown()) {
            static_cast<Struct_800D3630*>(screen)->fn_800D46E0();
        }
    }
    if (unk8E) {
        return true;
    }
    return false;
}

// 0x801FA140
// The loading screen
Struct_801E1A2C* Struct_801F8B5C::fn_801FA140() {
    Struct_801F65A4* gui = fn_801FA1B0();
    Struct_801E1A2C* screen = gui->fn_vt6C(lbl_8038CCC0);
    return screen;
}

// 0x801FA1B0
Struct_801F65A4* Struct_801F8B5C::fn_801FA1B0() {
    Struct_801F65A4* gui = fn_801F66E8();
    return gui;
}

// 0x801FA1D0
// Lets the script set up the screen's panes
void Struct_801F8B5C::fn_801FA1D0(Struct_801E1A2C* screen) {
    int result = 0;
    unsigned int i = 0;
    do {
        Struct_8009A2A8 name;
        name.fn_8009B4D8("%s%d", lbl_8038CCB0, i);
        Struct_801E8300* pane = screen->fn_801E155C(name.fn_80069074(), 4, -1);
        pane->fn_801E8F3C(0.0f, 0.5f, 0.0f, 3);
        Struct_801F_Size size;
        size.unk0 = 1.0f;
        size.unk4 = 0.5f;
        pane->fn_vt24(&size);
        pane->unk6E = false;
        if (gmCallScript::BeginGlobal("SetupLoadingScreenPane")) {
            gmCallScript::SetReturnInt(result);
            gmCallScript::AddParamUser(screen->fn_801E2C3C());
            gmCallScript::AddParamUser(pane->fn_801EAE0C());
            gmCallScript::AddParamInt(i);
            gmCallScript::AddParamString(unkFC.fn_80069074());
            gmCallScript::AddParamInt(unkE4);
            gmCallScript::End();
        } else {
            result = 0;
        }
        pane->fn_vt28(i == 0);
        for (int j = 0; j < (int)pane->unkC.unk4; j++) {
            pane->fn_801EAB6C(j)->fn_vt28(i == 0);
        }
        i++;
    } while (result != 0 && i < 10);
}

// 0x801FA6AC
bool Struct_801F8B5C::fn_801FA6AC() {
    fn_801FB540(false);
    return false;
}

// The players' profiles
static inline Struct_80102F18* fn_getProfiles() { return lbl_804E69C0; }

// 0x801FA6D4
// Changes the mode, setting the screen up for it
void Struct_801F8B5C::fn_801FA6D4(int mode) {
    if (unk84 == mode) {
        return;
    }
    unk84 = mode;
    Struct_801E1A2C* screen = fn_801FA140();
    if (screen == 0) {
        return;
    }
    switch (unk84) {
    case 1: {
        int level = 0;
        int part = 0;
        sscanf(unkF4.fn_80069074(), "%d-%d", &level, &part);
        int result = 1;
        if (unk137 || unk135 || unk136) {
            if (gmCallScript::BeginGlobal("SetupBasicLoadingScreen")) {
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->fn_801E2C3C());
                gmCallScript::AddParamInt(unkE4);
                gmCallScript::AddParamInt(level);
                gmCallScript::AddParamInt(part);
                gmCallScript::AddParamInt(unk10C);
                gmCallScript::End();
            }
        } else {
            if (gmCallScript::BeginGlobal("SetupLoadingScreen")) {
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->fn_801E2C3C());
                gmCallScript::AddParamInt(unkE4);
                gmCallScript::AddParamInt(level);
                gmCallScript::AddParamInt(part);
                gmCallScript::AddParamString(lbl_8038CCB0);
                gmCallScript::AddParamInt(unk108);
                Struct_8009A2A8 text = fn_8006E210("999-103");
                int score = 0;
                char buf[0x40];
                if (unkE4 < 10) {
                    sprintf(buf, "mg_000%d", unkE4);
                } else if (unkE4 < 100) {
                    sprintf(buf, "mg_00%d", unkE4);
                } else if (unkE4 < 1000) {
                    sprintf(buf, "mg_0%d", unkE4);
                } else {
                    sprintf(buf, "mg_%d", unkE4);
                }
                Struct_80103BA8* save = fn_getProfiles()->fn_80103BA8(fn_800C5BF0(buf));
                if (save != 0) {
                    score = (int)save->unk4;
                }
                Struct_8009A2A8 full;
                full.fn_8009B4D8("%s %d", text.fn_80069074(), score);
                gmCallScript::AddParamString(full.fn_80069074());
                gmCallScript::AddParamInt(unk10C);
                gmCallScript::End();
                fn_801FA1D0(screen);
            }
        }
        screen->fn_vt18();
        break;
    }
    case 2:
        if (!unk135 && !unk137 && !unk136) {
            int result = 1;
            if (gmCallScript::BeginGlobal("SetupLoadingScreenContinue")) {
                gmCallScript::SetReturnInt(result);
                gmCallScript::AddParamUser(screen->fn_801E2C3C());
                gmCallScript::AddParamInt(unkE4);
                gmCallScript::End();
            }
            screen->fn_vt18();
        }
        break;
    }
}

// 0x801FB314
bool Struct_801F8B5C::fn_vt14(float dt) {
    return true;
}

// 0x801FB31C
// Stops the sound and lets go of everything
bool Struct_801F8B5C::fn_vt18() {
    fn_801FC110(false);
    if (unkBC != 0) {
        fn_setCallback(unkBC, 0, 0);
        unkBC->fn_80047AB4(0.0f, false);
        unkBC = 0;
    }
    fn_801FB390();
    Struct_801F8A00::fn_vt18();
    return true;
}

// 0x801FB390
// Deletes the loading screen
void Struct_801F8B5C::fn_801FB390() {
    fn_801FC110(false);
    if (unk131) {
        Struct_801F65A4* gui = fn_801F66E8();
        if (gui != 0) {
            gui->fn_vt60(lbl_8038CCC0);
            unk131 = false;
        }
    }
}

// 0x801FB41C
// Whether it has faded out
bool Struct_801F8B5C::fn_801FB41C() {
    if (unk88 == 6) {
        Struct_8010BFDC* fade = lbl_804E6A20->unk4;
        if (fade != 0) {
            return fn_8010CE40(fade);
        }
        return true;
    }
    return false;
}

// 0x801FB468
void Struct_801F8B5C::fn_801FB468(bool flag) {
    fn_801FA6D4(3);
    unk101 = true;
    unk8E = flag;
}

// 0x801FB4B0
// Starts fading out once it may
void Struct_801F8B5C::fn_801FB4B0() {
    if (unk101 && unk100) {
        unk101 = false;
        unk88 = 5;
        Struct_8010BFDC* fade = lbl_804E6A20->unk4;
        if (fade != 0) {
            fn_8010CC1C(fade, 0.45f, &unkA8, 0);
        }
        Struct_800CB2A0* world = (Struct_800CB2A0*)lbl_804E67C8;
        world->fn_800CC308(true);
        world->unk21C = unk130;
    }
}

// 0x801FB540
// Shows or hides the full screen background
void Struct_801F8B5C::fn_801FB540(bool show) {
    Struct_801F65A4* gui = fn_801F66E8();
    char layoutName[] = "BackgroundLayout";
    char paneName[] = "FullBackground";
    Struct_801E1A2C* screen = gui->fn_vt6C(layoutName);
    if (screen == 0) {
        if (!show) {
            return;
        }
        screen = gui->fn_vt58(layoutName, Struct_8009A2A8::fn_empty());
        Struct_801F4F98* w = static_cast<Struct_801F4F98*>(screen->fn_801E155C(paneName, 1, -1));
        w->fn_801F5CB0(lbl_804E5E68);
        w->fn_801F5DC8(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
        w->unk68 = 4;
        w->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
        Struct_801F_Size size;
        size.unk0 = 1.2f;
        size.unk4 = 1.2f;
        w->fn_vt24(&size);
        w->fn_801E8CDC(0.0f, 0.0f);
        w->unk6E = false;
        w->fn_vt10();
        w->fn_vt28(false);
    }
    Struct_801E8300* w = screen->fn_801E1E7C(paneName);
    if (show != w->unk6D) {
        if (show) {
            w->fn_801E8CDC(0.0f, 0.0f);
            w->fn_801E8CDC(lbl_804E9F00, lbl_804E9F04);
            if (gui->unkEC == 0) {
                gui->unkEC = screen;
            }
        } else if (screen == gui->unkEC) {
            gui->unkEC = 0;
        }
        w->fn_vt28(show);
    }
}

// 0x801FB80C
// Starts loading a minigame's screen
bool Struct_801F8B5C::fn_801FB80C(const char* path, int screenId) {
    if (!Struct_801F8A00::fn_vt0C()) {
        return false;
    }
    unkE8 = screenId;
    unkF8 = Struct_8009A2A8(path) + ".str";
    if (!fn_8006DDC0(unkF8.fn_80069074())) {
        unkF8.fn_8009A2FC();
    }
    for (unsigned int i = 0; i < 3; i++) {
        if (fn_80020510(lbl_8038CCD8[i])) {
            unkC0[i] = true;
        } else {
            unkC3 = true;
        }
    }
    Struct_801F65A4* gui = fn_801FA1B0();
    gui->fn_vt58(lbl_8038CCC0, Struct_8009A2A8::fn_empty());
    unk131 = true;
    Struct_8009A2A8 name(path);
    if (!strcmp(name.fn_80069074(), "mg_1004") || !strcmp(name.fn_80069074(), "mg_1005") ||
        !strcmp(name.fn_80069074(), "mg_1006") || !strcmp(name.fn_80069074(), "mg_1007")) {
        unk135 = true;
    } else if (!strcmp(name.fn_80069074(), "mg_1008")) {
        unk136 = true;
    }
    unk137 = screenId == 0;
    unk8E = false;
    if (!fn_8005FA44()) {
        unkC3 = true;
    }
    if (name.fn_8009B408("intro") == 0 || name.fn_8009B408("outro") == 0 ||
        name.fn_8009B408("credits") == 0) {
        unk8D = false;
        if (name.fn_8009B408("credits") == 0) {
            unk8C = true;
        } else {
            unk8C = false;
        }
        unkB8.fn_8009A2FC();
    } else {
        unk8D = true;
        unk8C = true;
    }
    if (path != 0) {
        const char* p = strchr(path, '_');
        if (p != 0) {
            unkE4 = atoi(p + 1);
            unkEC.fn_8009B4D8("%d", unkE4);
            unkF0.fn_8009B4D8("%04d", unkE4);
        }
        Struct_80397438* info = fn_800C5BDC(fn_800C5BF0(path));
        unkF4 = info->unk20;
        unk108 = info->unkEC;
        unkFC.fn_8009B4D8("tx8_load_%04d_", unkE4);
    }
    if (unk136) {
        unk10C = 12;
    } else if (unk135) {
        unk10C = 10;
    } else if (unk137) {
        unk10C = 11;
    } else if (fn_800C8C24(path)) {
        unk10C = 9;
    } else if (fn_800C8BA4(path)) {
        unk10C = 8;
    } else {
        unk10C = fn_loadingScreenType(path);
    }
    fn_80068914(true);
    if (gmCallScript::BeginGlobal("CollectLoadingScreenResources")) {
        gmCallScript::SetReturnInt(unk104);
        if (unk135 || unk137 || unk136) {
            gmCallScript::AddParamInt(0);
        } else {
            gmCallScript::AddParamInt(10);
        }
        gmCallScript::AddParamString(unkFC.fn_80069074());
        gmCallScript::AddParamInt(unk10C);
        gmCallScript::End();
    }
    fn_80068914(false);
    unk54.unk0 = "";
    unk54.unk8 = unkC4.unk0;
    unk54.unk4 = unkC4.unk4;
    unk18.fn_80064964(&unk54);
    unk60.fn_80064490(&unk18);
    unk60.fn_80064504();
    fn_801FC150();
    if (lbl_804E6A20->unk4 != 0) {
        Struct_801F8B5C_Color color = unk98;
        color.alpha = 1.0f;
        fn_8010CC1C(lbl_804E6A20->unk4, 0.0f, &color, 0);
    }
    unk88 = 2;
    fn_801FC110(true);
    if (unk137) {
        fn_801FBFFC();
    }
    return true;
}

// 0x801FBFFC
// Collects the tips there are
void Struct_801F8B5C::fn_801FBFFC() {
    unk158.fn_resize(0);
    for (int i = 900; i < 1000; i++) {
        Struct_8009A2A8 name;
        name.fn_8009B4D8("999-%03d", i);
        const unsigned short* text = 0;
        if (fn_8006E018(name.fn_80069074(), &text, 0)) {
            unk158.fn_80009A94(i);
        } else {
            break;
        }
    }
}

// 0x801FC110
// Sets whether the screen is animated while files load
void Struct_801F8B5C::fn_801FC110(bool set) {
    void (*callback)();
    if (set) {
        callback = fn_801FC66C;
    } else {
        callback = 0;
    }
    lbl_804E6A70 = callback;
}

// 0x801FC12C
int Struct_801F8B5C::fn_801FC12C() {
    return fn_801FD158(unkE8);
}

// 0x801FC150
// Makes the rehearsal menu
void Struct_801F8B5C::fn_801FC150() {
    Struct_801F65A4* gui = fn_801FA1B0();
    unk114 = gui->fn_vt58(lbl_8038CDCC, Struct_8009A2A8::fn_empty());
    unk114->unk5C = 1;
    unk114->unk60 = 2;
    unk114->unk1C = gui;
    unk114->unk48 = 4;
    unk11C.unk4 = static_cast<Struct_801F4F98*>(unk114->fn_801E155C("FullBackground", 1, -1));
    unk11C.unk4->fn_801F5CB0(lbl_8038CE10);
    unk11C.unk4->fn_801F5DC8(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    unk11C.unk4->unk68 = 4;
    unk11C.unk4->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    Struct_801F_Size size;
    size.unk0 = 1.4f;
    size.unk4 = 1.4f;
    unk11C.unk4->fn_vt24(&size);
    unk11C.unk4->fn_801E8CDC(0.0f, 0.0f);
    unk11C.unk4->unk6E = false;
    unk11C.unk4->fn_vt10();
    unk11C.unk4->fn_vt14(0.0f);
    unk11C.unk0 = unk114->fn_801E155C(lbl_804E9EB8, 1, -1);
    static_cast<Struct_801F4F98*>(unk11C.unk0)->fn_801F5CB0(lbl_8038CDEC);
    unk11C.unk0->unk68 = 4;
    unk11C.unk0->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    unk11C.unk0->unk6E = false;
    Struct_801F_Size panelSize;
    panelSize.unk0 = 0.75f;
    panelSize.unk4 = 0.5f;
    unk11C.unk0->fn_vt24(&panelSize);
    unk118 = static_cast<Struct_80262F40*>(unk114->fn_801E155C(lbl_804E9EB8, 7, -1));
    for (int i = 0; i < 2; i++) {
        Struct_8009A2A8 name;
        name.fn_8009B4D8("RM_%d", i);
        Struct_801F377C* item =
            static_cast<Struct_801F377C*>(unk114->fn_801E155C(name, 0, -1));
        item->fn_801F4774(lbl_8038CE00);
        item->fn_vt54(lbl_804E5E50[i]);
        item->unk68 = 4;
        unk118->fn_8026309C(item);
        unk118->fn_802634E8(item, Struct_8026350C(fn_8026377C, item));
        unk118->fn_80263550(item, Struct_8026350C(fn_80263808, item));
        unk11C.unkC[i] = item;
    }
    fn_801FD20C(unk118, unk11C.unkC, 2);
    unk114->fn_vt18();
    unk118->fn_802632EC();
    unk118->fn_8026320C(unk11C.unkC[0]);
    unk118->fn_802635B8(unk11C.unkC[1], Struct_8026350C(fn_801FC570, this));
    unk118->fn_802635B8(unk11C.unkC[0], Struct_8026350C(fn_801FC594, this));
}

// 0x801FC570
// Rehearsal menu: the second item
void fn_801FC570(void* data) {
    ((Struct_801F8B5C*)data)->fn_801FC5B8(1);
}

// 0x801FC594
// Rehearsal menu: the first item
void fn_801FC594(void* data) {
    ((Struct_801F8B5C*)data)->fn_801FC5B8(0);
}

// 0x801FC5B8
void Struct_801F8B5C::fn_801FC5B8(int choice) {
    switch (choice) {
    case 1:
        unk130 = true;
        break;
    case 0:
        unk130 = false;
        break;
    }
    unk88 = 4;
    unk134 = true;
}

// 0x801FC5F8
void Struct_801F8B5C::fn_801FC5F8() {
}

// 0x801FC5FC
// Whether the current room has loaded
bool Struct_801F8B5C::fn_801FC5FC() {
    int i = lbl_804E67C8->fn_8005E000();
    if (i < 0) {
        return true;
    }
    Struct_8006E550* room = lbl_804E67C8->unk20[i];
    if (room != 0 && room->fn_vt3C()) {
        return true;
    }
    return false;
}

// The fade over the whole screen
static inline Struct_8010BFDC* fn_getFade() { return lbl_804E6A20->unk4; }

// 0x801FC66C
// Draws a frame of the loading screen while files load
inline void fn_801FC66C() {
    static bool busy = false;
    if (!busy) {
        busy = true;
        Struct_800C8D3C* s = fn_800213F0(lbl_804E674C);
        if (s != 0) {
            Struct_801F8B5C* m = static_cast<Struct_801F8B5C*>(
                s->fn_8006202C("SBLoadingModule"));
            if (m != 0 && m->unk131 && m->fn_801F92E4(0.05f)) {
                Struct_8010BFDC* fade = fn_getFade();
                Struct_801F65A4* gui = fn_801F66E8();
                if (fade->fn_8010BFDC(lbl_804E6754)) {
                    gui->fn_vt14(0.01f);
                    fade->fn_8010C0BC();
                    RwCameraShowRaster(lbl_804E6754, 0, 0);
                }
            }
        }
        busy = false;
    }
}

// 0x801FC768
// Whether the loading screen is up and not finished
bool fn_801FC768() {
    Struct_800C8D3C* s = fn_800213F0(lbl_804E674C);
    if (s != 0) {
        Struct_801F8B5C* m = static_cast<Struct_801F8B5C*>(
            s->fn_8006202C("SBLoadingModule"));
        if (m != 0 && !m->fn_801FB41C()) {
            return true;
        }
    }
    return false;
}

// 0x801FC7F0
// Shows the boot loading screen for some frames
bool fn_801FC7F0(unsigned int frames) {
    if (lbl_804E6754 == 0) {
        return false;
    }
    RwCamera* camera = lbl_804E6754;
    if (!fn_80020510(lbl_8038CDB8)) {
        return false;
    }
    if (!fn_8006DDC0(lbl_8038CDAC)) {
        fn_8002084C(lbl_8038CDB8);
        return false;
    }
    fn_800A1AB0(lbl_8038CDB8);
    RwRGBA color = {0, 0, 0, 0};
    color.alpha = 0xFF;
    float x = camera->frameBuffer->width;
    x = x - (1.0f - 0.844f) / 2.0f * x;
    float y = camera->frameBuffer->height;
    y = y - (1.0f - 0.808f) / 2.0f * y - 5.0f;
    Struct_8009A2A8 text = fn_8006E210("997-100");
    fn_800A1B60(1.2f);
    fn_800A5398(1);
    for (unsigned int i = 0; i < frames; i++) {
        RwCameraClear(camera, &color, 1);
        fn_800A1608(camera);
        fn_800A1DD4(text.fn_80069074(), 2, x, y);
        fn_800A1610(true);
        RwCameraShowRaster(camera, 0, 0);
    }
    fn_800A1B60(1.0f);
    fn_800A5398(0);
    fn_8006DF34(lbl_8038CDAC);
    fn_8002084C(lbl_8038CDB8);
    return true;
}

// 0x801FC9DC
void fn_801FC9DC() {
    if (lbl_804E6A8C != 0) {
        free(lbl_804E6A8C);
        lbl_804E6A8C = 0;
    }
}

// 0x801FCA10
// Whether the loading may go on (else the rehearsal menu is shown)
bool Struct_801F8B5C::fn_801FCA10() {
    if (fn_801FCAE8(true)) {
        if (unk134) {
            return true;
        }
        bool pause = true;
        if (lbl_804E6A88 || fn_800C8A34(true) || unk135 || unk136 || unk137 ||
            lbl_804E69C0->unkB10 == 2) {
            pause = false;
        }
        unk130 = false;
        if (pause) {
            unk88 = 1;
            return false;
        }
        return true;
    }
    return false;
}

// 0x801FCAE8
// Whether it has loaded
bool Struct_801F8B5C::fn_801FCAE8(bool check) {
    if (unk88 >= 4) {
        if (fn_80067D4C()) {
            return false;
        }
        if (!fn_801FC5FC()) {
            return false;
        }
        if (!check) {
            return true;
        }
        if (unk135 || unk137 || unk136) {
            return true;
        }
        return unkC3 || unk110;
    }
    return false;
}

// 0x801FCC04
Struct_800C8CCC::Struct_800C8CCC() {
    unk10 = 0;
    unk14 = -1;
    unk18 = 0;
}

// 0x801FCC68
// Starts the loading screen
bool Struct_800C8CCC::fn_vt0C() {
    unk18 = new Struct_801F8B5C;
    fn_800620CC(unk18, "SBLoadingModule");
    fn_setSystemActive(unk18, true);
    fn_setSystemShown(unk18, true);
    return Struct_80061FC8::fn_vt0C();
}

// 0x801FCD24
// Starts the HUD
void Struct_800C8CCC::fn_8002A754() {
    unk10 = new Struct_801F65A4;
    fn_800620CC(unk10, "HUD");
}

// Dummy, not in the game: the linker stripped whatever used these strings. What it did is unknown.
static void dummy(const char** out) {
    char first[] = "BLS_Layout";
    out[0] = first;
    out[1] = "PreLoadingText";
    out[2] = "999-100";
    out[3] = "sbloadingheader.fon";
}

// 0x801FCD98
// Steps it, showing the loading screen until the screen it goes to is ready
bool Struct_800C8CCC::fn_vt10(float dt) {
    if (unk18 != 0 && unk18->unk88 >= 4) {
        int id = unk14;
        fn_801FC66C();
        lbl_804E5E58 = unk14;
        if (fn_800C76C8(fn_801FD134())) {
            fn_801FC66C();
            if (!fn_800C7D70(id)) {
                fn_800DAB80(0);
            }
            lbl_804E5E58 = -1;
            return true;
        }
        lbl_804E5E58 = -1;
    }
    Struct_80061FC8::fn_vt10(dt);
    return true;
}

// 0x801FD004
bool Struct_800C8CCC::fn_vt14(float dt) {
    return Struct_80061FC8::fn_vt14(dt);
}

// 0x801FD024
// Stops it and deletes its modules
bool Struct_800C8CCC::fn_vt18() {
    Struct_80061FC8::fn_vt18();
    if (unk10 != 0) {
        fn_80062118(unk10);
        if (unk10 != 0) {
            delete unk10;
            unk10 = 0;
        }
        unk10 = 0;
    }
    if (unk18 != 0) {
        fn_80062118(unk18);
        if (unk18 != 0) {
            delete unk18;
            unk18 = 0;
        }
        unk18 = 0;
    }
    return true;
}

// 0x801FD0E4
// Shows the loading screen for a screen
bool Struct_800C8CCC::fn_801FD0E4(int screen) {
    unk14 = screen;
    return unk18->fn_801FB80C(fn_800C5BDC(screen)->unk0, screen);
}

// 0x801FD134
int Struct_800C8CCC::fn_801FD134() const {
    return fn_801FD158(unk14);
}

// 0x801FD158
int fn_801FD158(int id) {
    int depth = 1;
    if (id == 0) {
        depth = 2;
    }
    return depth;
}

// 0x801FD16C
// Hands the loading screen over
Struct_801F8B5C* Struct_800C8CCC::fn_801FD16C() {
    if (unk18 != 0) {
        fn_80062118(unk18);
        Struct_801F8B5C* module = unk18;
        unk18 = 0;
        return module;
    }
    return 0;
}

// 0x801FD1B8
// Hands the HUD over
Struct_801F65A4* Struct_800C8CCC::fn_801FD1B8() {
    if (unk10 != 0) {
        fn_80062118(unk10);
        Struct_801F65A4* hud = unk10;
        unk10 = 0;
        return hud;
    }
    return 0;
}

// 0x801FD204
int Struct_800C8CCC::fn_vt20() {
    return 6;
}

// 0x801FD20C
void fn_801FD20C(Struct_80262F40* menu, Struct_801E8300** items, unsigned int count) {
    for (unsigned int i = 1; i <= count; i++) {
        Struct_801E8300* a = items[i - 1];
        Struct_801E8300* b = i >= count ? items[0] : items[i];
        menu->fn_80263134(a, 3, b);
        menu->fn_80263134(b, 2, a);
    }
}
