// The file name is made up (the original's isn't known).
// The mini-game select screen's module: a carousel of mini-game thumbnails with a magnifier over
// the middle one, its description and high score; in a tournament, picking five games onto clapper
// boards, or having the talent scout pick them at random. The names are made up.
// NON-MATCHING: 6 functions
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <extras.h>

#include "game/rendering/unk_8010BC20.h"
#include "game/ui/unk_801F65A4.h"
#include "game/menus/unk_8026FD28.h"
#include "game/menus/unk_80293A48.h"
#include "game/rendering/unk_801786C8.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/widgets/unk_80262414.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "game/ui/unk_80260A60.h"
#include "game/system/unk_800FD4DC.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DAB78.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA9D0.h"
#include "game/ui/widgets/unk_8026F2A0.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_8006FB30.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"

void fn_801FC66C();
extern unsigned char lbl_804E69BC;

// A camera object (only the viewport it draws to is used)
struct Struct_80275844_Camera : public Struct_80021F3C {
    /* 0x70 */ char unk70[0xA0 - 0x70];
    /* 0xA0 */ Struct_8010BFDC* unkA0;
};

// The random pick's last game
int lbl_804E6A98;

const char* lbl_804E6080 = "mg_0003";
const char* lbl_804E6084 = "999-532";
const char* lbl_804E6088 = "mg_0097";
const char* lbl_804E608C = "999-533";
const char* lbl_804E6090 = "mg_0008";
const char* lbl_804E6094 = "mg_0046";
const char* lbl_804E6098 = "999-534";
const char* lbl_804E609C = "1000-318";
const char* lbl_804E60A0 = "GameSelection";
// (nothing uses the names without an address)
static const char* const sGameType = "GameType";
const char* lbl_804E60A4 = "sbParagraph.fon";
const char* lbl_804E60A8 = "sbHeadings.fon";
const char* lbl_804E60AC = "ThumbnailMenu";
const char* lbl_804E60B0 = "TitleSpinner";
const char* lbl_804E60B4 = "GameBlurb";
const char* lbl_804E60B8 = "FocusedBorder";
static const char* const sNumberOfGames = "NumberOfGames";
const char* lbl_804E60BC = "tx8_hud_beltframe";
const char* lbl_804E60C0 = "tx1_hud_buckle";
const char* lbl_804E60C4 = "tx8_hud_locked";
const char* lbl_804E60C8 = "tx8_hud_goldfill_alpha";
const char* lbl_804E60CC = "tex_black_square";
const char* lbl_804E60D0 = "999-530";
const char* lbl_804E60D4 = "999-531";
const char* lbl_804E60D8 = "999-599";
const char* lbl_804E60DC = "mg_0098";
const char* lbl_804E60E0 = "1000-60";
const char* lbl_804E60E4 = "1000-61";
const char* lbl_804E60E8 = "1000-62";
const char* lbl_804E60EC = "lss_changegame";
const char* lbl_804E60F0 = "lss_clapper_close";
const char* lbl_804E60F4 = "tx8_hud_clapper_all";
const char* lbl_804E60F8 = "tex_black_square";
const char* lbl_804E60FC = "TournamentGroup";
static const char* const sSingleGroup = "SingleGroup";
const char* lbl_804E6100 = "1000-63";

// The halves of the clapper boards' texture: shut and open
static const float lbl_804EAA88[2] = {0.0f, 0.25f};
static const float lbl_804EAA90[2] = {0.25f, 0.5f};

// Whether a game is unlocked
static inline bool fn_unlocked(int game)
{
    // NON-MATCHING: first draft
    Struct_80100E9C& unlocks = lbl_804E69C0->unk8CC;
    return unlocks.fn_isGame(game) ? unlocks.unk0[game].unk0 : false;
}

// The screen being shown
static inline Struct_80061FC8* fn_screen()
{
    // NON-MATCHING: first draft
    return reinterpret_cast<Struct_80061FC8*>(fn_800213F0(lbl_804E674C));
}

// The character select's module of a screen (0 if there's none)
static inline Struct_80293A48* fn_charSelect(Struct_80061FC8* screen)
{
    // NON-MATCHING: first draft
    return static_cast<Struct_80293A48*>(screen->fn_8006202C("CharSelectModule"));
}

// The HUD's overlay (its heading and prompts)
static inline Struct_80260A60* fn_overlay()
{
    // NON-MATCHING: first draft
    return fn_801F66E8()->unkE0;
}

// Makes a widget, puts it on the screen and sets it up
template <class T>
static inline T* fn_add(Struct_801E1A2C* screen, const Struct_8009A2A8& name)
{
    // NON-MATCHING: first draft
    T* w = new T(name);
    screen->fn_801E1A2C(w, -1);
    w->fn_vt10();
    return w;
}

// Sets a widget's colour
static inline void fn_setColor(Struct_801E8300* w, unsigned char r, unsigned char g,
                               unsigned char b, unsigned char a)
{
    // NON-MATCHING: first draft
    Struct_801F_Color c;
    c.unk0 = r;
    c.unk1 = g;
    c.unk2 = b;
    c.unk3 = a;
    w->fn_801E8E20(&c, 0.0f);
}

// The place of a game in the list (-1 if it isn't there)
static inline int fn_indexOf(const Struct_80009A94<int>& games, int game)
{
    // NON-MATCHING: first draft
    for (int i = 0; (unsigned int)i < games.unk4; i++) {
        if (games.unk0[i] == game) {
            return i;
        }
    }
    return -1;
}

// 0x8026FD28
// Nothing made or shown yet
Struct_8026FD28::Struct_8026FD28()
{
    unkE8 = "";
    unk12D = 0;
    unk12E = 0;
    unk12F = 0;
    unk125 = false;
    unk126 = false;
    unk127 = false;
    unkE4 = 0;
    unk124 = true;
    unk104 = -1;
    unk114 = 0.0f;
    unk118 = 0.0f;
    unk11C = 0.0f;
    unk120 = 0.0f;
    unk128 = true;
    unkFC.unk0 = 0;
    unk12A = false;
    unk100 = 0;
    unk129 = true;
    unk108 = 0;
    unk10C = 0;
    unk12B = true;
    unk110 = -1;
    unk12C = false;
}

// 0x8026FF58
// Takes the screen down if it's still up
Struct_8026FD28::~Struct_8026FD28()
{
    if (unk127) {
        fn_vt18();
    }
}

// 0x80270080
// Makes the screen and its widgets
bool Struct_8026FD28::fn_vt0C()
{
    unk28.unk0 = unkE4->fn_vt58(Struct_8009A2A8(lbl_804E60A0), Struct_8009A2A8::fn_empty());
    if (unk28.unk0 == 0) {
        return false;
    }
    unk28.unk0->unk5C = 1;
    unk28.unk0->unk60 = 2;
    unk28.unk0->unk48 = 4;
    fn_80270FA0();
    unk28.unk0->unk68 = false;
    unk28.unk0->fn_vt18();
    unk127 = true;
    return true;
}

// 0x80270148
// Steps the states and reads the pads
bool Struct_8026FD28::fn_vt10(float dt)
{
    if (!unk127) {
        return false;
    }
    if (fn_8027481C(dt)) {
        return true;
    }
    Struct_801E1A2C* shown = unkE4->unk54;
    if (shown == 0 || (shown != 0 && shown->unk18.fn_header()->unk4 != 0 &&
                       stricmp(shown->unk18.unk0, lbl_804E60A0) != 0)) {
        return true;
    }
    if (fn_80276324() && (fn_state() >= 7 || fn_state() < 3)) {
        return true;
    }
    if (unk126 && fn_next() == 1 && unk28.unk0->unk3C == 0) {
        unk104 = lbl_804C30D8.unkC;
        lbl_804C30D8.unkC = 0x80000;
        if (lbl_804C30D8.fn_down(10)) {
            if (lbl_804E69C0->unkB10 == 1 && unk28.unk30.unk4 != 0) {
                fn_800C5D18("ui_accept");
                fn_80270CD4(2);
            }
        } else if (lbl_804C30D8.fn_down(17)) {
            if (lbl_804E69C0->unkB10 != 0) {
                fn_800C5D18("ui_accept");
                fn_80270CD4(4);
            }
        } else if (unk128 && (lbl_804C30D8.fn_down(2) || lbl_804C30D8.fn_down(3))) {
            if (fn_state() == 1) {
                if (lbl_804C30D8.fn_down(2)) {
                    fn_802743A8(dt);
                } else if (lbl_804C30D8.fn_down(3)) {
                    fn_8027448C(dt);
                }
            }
        } else if (unk128 && lbl_804C30D8.fn_down(13)) {
            if (fn_state() == 1) {
                unk28.unk4->fn_802634A8();
            }
        } else if (lbl_804C30D8.fn_down(16)) {
            if (lbl_804E69C0->unkB10 == 2) {
                fn_80270CD4(0);
            } else if (lbl_804E69C0->unkB10 == 1) {
                fn_800C5D18("ui_cancel");
                if (unk28.unk30.unk4 != 0) {
                    fn_802705E4();
                } else {
                    fn_80270CD4(0);
                }
            } else if (lbl_804E69C0->unkB10 == 0) {
                fn_80270CD4(0);
            }
        }
        lbl_804C30D8.unkC = unk104;
        unk104 = -1;
    }
    return true;
}

// 0x802704D4
// Nothing to draw
bool Struct_8026FD28::fn_vt14(float dt)
{
    return true;
}

// 0x802704DC
// Takes the screen down
bool Struct_8026FD28::fn_vt18()
{
    unkEC.fn_clear();
    fn_8027264C();
    unk28.unk0 = 0;
    unkE4 = 0;
    if (unk104 != -1) {
        lbl_804C30D8.unkC = unk104;
        unk104 = -1;
    }
    if (unk12C) {
        fn_80276168(false);
    }
    unk127 = false;
    return true;
}

// 0x80270580
// Takes the HUD it's to draw on, moving its screen there if it has one
void Struct_8026FD28::fn_80270580(Struct_801F65A4* hud)
{
    if (unkE4 != 0) {
        if (hud != reinterpret_cast<Struct_801F65A4*>(unk28.unk0->unk1C)) {
            reinterpret_cast<Struct_801E47AC*>(unk28.unk0->unk1C)->fn_801E5770(unk28.unk0->unk18, hud);
            unkE4 = reinterpret_cast<Struct_801F65A4*>(unk28.unk0->unk1C);
        }
    } else {
        unkE4 = hud;
    }
}

// 0x802705E4
// Takes the last picked game back
void Struct_8026FD28::fn_802705E4()
{
    int i = unk28.unk30.unk4 - 1;
    unk28.unk40[i].unk8 = 0;
    unk28.unk40[i].unk4->fn_vt28(false);
    unk28.unk40[i].unk0->fn_801F5FE0(lbl_804EAA90[0], lbl_804EAA90[1], 0.0f, 3);
    unk28.unk30.unk4--;
    if (unk28.unk30.unk4 < 5 && fn_state() == 1) {
        fn_overlay()->fn_80261D30(11);
        unk128 = true;
    }
    unk28.unkA4->fn_801EA134(true);
    fn_80270C80();
}

// 0x802706B4
// Pauses it or lets it go on
void Struct_8026FD28::fn_vt1C(bool pause)
{
    if (unk28.unk0 != 0 && unk127) {
        unk12E = 2;
        if (pause && !unk125) {
            unk125 = true;
        } else if (unk125) {
            unk125 = false;
        }
        unk12E = 1;
    }
}

// 0x80270714
// Shows the screen, or takes it away
void Struct_8026FD28::fn_vt20(bool show)
{
    unk12E = 2;
    if (show) {
        fn_802727BC();
        fn_80271174();
        if (lbl_804E69C0->unkB10 == 0 && (int)unkEC.unk4 <= 3) {
            unk28.unkB4 = 3 - unkEC.unk4;
        } else {
            unk28.unkB4 = 3;
        }
        unk28.unk1C->fn_802628E4(unk28.unkB4, true);
        unk28.unk30.fn_clear();
        fn_80270CD4(1);
        unkE4->fn_vt70(unk28.unk0->unk18);
        unk28.unk0->unk68 = true;
        if (lbl_804E69C0->unkB10 == 1) {
            fn_80273D30(true);
        } else {
            fn_80273D30(false);
        }
        Struct_801F65A4* hud = fn_801F66E8();
        unk12D = hud->unkE0->unkA4;
        hud->unkE0->fn_80261D30(11);
        Struct_801F377C* heading = hud->unkE0->unk70;
        if (heading != 0) {
            heading->fn_vt54(Struct_8009A2A8(lbl_804E609C));
            hud->unkE0->fn_802623AC(true, 0.0f);
        }
        if (lbl_804E69C0->unkB10 != 0) {
            Struct_80061FC8* screen = fn_screen();
            if (screen != 0) {
                Struct_80293A48* module = fn_charSelect(screen);
                if (module != 0) {
                    unk110 = module->unk204;
                }
            }
        }
        fn_80276168(true);
        unk126 = true;
    } else if (unk126) {
        fn_8027264C();
        unkEC.fn_clear();
        fn_80270CD4(0);
        unk28.unk0->unk68 = false;
        fn_overlay()->fn_80261D30(unk12D);
        unk126 = false;
        fn_80276168(false);
    }
    unk12E = 1;
}

// 0x8027096C
// Leaving a thumbnail: its border goes
static void fn_8027096C(void* arg)
{
    Struct_8027264C* item = static_cast<Struct_8027264C*>(arg);
    item->unk8->fn_vt28(false);
}

// 0x802709A0
// Entering a thumbnail: it shows its border
static void fn_802709A0(void* arg)
{
    Struct_8027264C* item = static_cast<Struct_8027264C*>(arg);
    item->unk0->fn_801E96B8(1.0f, 1.0f, 0.0f, 3);
    item->unk4->fn_801E96B8(1.0f, 1.0f, 0.0f, 3);
    item->unk8->fn_vt28(true);
}

// Picks a game for the tournament: puts it on the next clapper board and shuts it (only inlined)
inline void Struct_8026FD28::fn_pick(Struct_80397438* game)
{
    // NON-MATCHING: first draft
    fn_800C5D18("ui_accept");
    unk28.unk30.fn_80009A94(game->unk0);
    int n = unk28.unk30.unk4 - 1;
    Struct_80397438* data = fn_800C5BDC(fn_800C5BF0(game->unk0));
    unk28.unk40[n].unk8 = data;
    unk28.unk40[n].unk4->fn_801F5CB0(Struct_8009A2A8(data->unkC0));
    unk28.unk40[n].unk4->fn_801E96B8(1.0f, 1.0f, 0.0f, 3);
    unk28.unk40[n].unk4->fn_801E9DB4(0.5f, 1.0f, 0.2f, 0.0f);
    unk28.unk40[n].unk4->fn_801E9F1C(0.5f);
    unk28.unk40[n].unk4->fn_vt28(true);
    unk28.unk40[n].unk0->fn_801F5FE0(lbl_804EAA88[0], lbl_804EAA88[1], 0.0f, 3);
    fn_80272A4C(lbl_804E60F0, 0.0f, false, false);
    if (unk28.unk30.unk4 == 5) {
        unk28.unkA4->fn_801EA050(0.5f);
        if (fn_state() == 1) {
            fn_overlay()->fn_80261D30(5);
            unk128 = false;
        }
    }
    fn_80270C80();
}

// 0x80270A10
// Confirming a thumbnail: picks its game
static void fn_80270A10(void* arg)
{
    Struct_8027264C* item = static_cast<Struct_8027264C*>(arg);
    Struct_80061FC8* screen = fn_screen();
    if (screen == 0) {
        return;
    }
    Struct_8026FD28* module =
        static_cast<Struct_8026FD28*>(screen->fn_8006202C("LevelSelectModule"));
    if (module == 0) {
        return;
    }
    int game = fn_800C5BF0(item->unk10->unk0);
    if (!fn_unlocked(game)) {
        return;
    }
    if (stricmp(item->unk10->unk0, lbl_804E60DC) != 0 ||
        (stricmp(item->unk10->unk0, lbl_804E60DC) == 0 && module->unk12B)) {
        if (lbl_804E69C0->unkB10 == 1) {
            Struct_80397438* data = item->unk10;
            if ((int)module->unk28.unk30.unk4 < 5) {
                module->fn_pick(data);
            }
        } else {
            lbl_804E6A98 = game;
            module->unk12E = 5;
        }
    }
}

// 0x80270C80
// Shows the "start the tournament" prompt if a game has been picked
void Struct_8026FD28::fn_80270C80()
{
    unk28.unkA4->fn_vt28(unk28.unk30.unk4 != 0 && unk12F == 1);
}

// 0x80270CD4
// Goes to another state: 0 leave, 1 browse, 2 start the tournament, 3 random spin, 4 the talent
// scout picks, 5 take the picks back, 6 the scout is done
void Struct_8026FD28::fn_80270CD4(int state)
{
    // NON-MATCHING: first draft
    switch (state) {
    case 1:
        fn_80272A78();
        break;
    case 2:
        fn_80274128();
        break;
    case 4:
        fn_overlay()->fn_80261D30(0);
        fn_80275950();
        fn_80275844();
        if (lbl_804E69C0->unkB10 == 1) {
            unk28.unkA4->fn_vt28(false);
        }
        if (lbl_804E69C0->unkB10 != 0) {
            unk28.unkA0->fn_vt28(false);
        }
        break;
    case 6:
        fn_80275998();
        break;
    case 5: {
        int n = unk28.unk30.unk4;
        for (int i = 0; i < n; i++) {
            fn_802705E4();
        }
        break;
    }
    case 3:
        unk108 = rand() % ((int)unkEC.unk4 / 2 - 1) + 1;
        unk10C = 0;
        unk128 = false;
        break;
    case 0:
    default: {
        Struct_80061FC8* screen = fn_screen();
        if (screen != 0) {
            Struct_80293A48* module = fn_charSelect(screen);
            if (module != 0) {
                if (!module->unk20E) {
                    module->fn_8006CA64("fail");
                    unk12E = 4;
                } else {
                    unk12E = 3;
                }
            }
        }
        break;
    }
    }
    unk12F = state;
    if (unk12F == 1) {
        if (lbl_804E69C0->unkB10 == 1) {
            fn_80270C80();
        }
        if (lbl_804E69C0->unkB10 != 0) {
            unk28.unkA0->fn_vt28(true);
        }
    }
}

// 0x80270FA0
// Loads the textures and fonts
bool Struct_8026FD28::fn_80270FA0()
{
    fn_80068914(true);
    Struct_8009A2A8 buckle(lbl_804E60C0);
    unk28.unk0->fn_801E243C(buckle.unk0, "texture");
    unk28.unk0->fn_801E243C((buckle + Struct_8009A2A8("_bronze")).unk0, "texture");
    unk28.unk0->fn_801E243C((buckle + Struct_8009A2A8("_silver")).unk0, "texture");
    unk28.unk0->fn_801E243C(lbl_804E60BC, "texture");
    fn_80068914(false);
    unk28.unk0->fn_801E243C("SBSpongeBoy.fon", "font");
    unk28.unk0->fn_801E243C(lbl_804E60A4, "font");
    unk28.unk0->fn_801E243C(lbl_804E60A8, "font");
    int n = fn_800C5C64();
    for (int i = 1; i < n; i++) {
        Struct_80397438* data = fn_800C5BDC(i);
        if (data != 0) {
            unk28.unk0->fn_801E243C(data->unkC0, "texture");
        }
        fn_801FC66C();
    }
    return true;
}

// 0x80271174
// Makes the widgets
bool Struct_8026FD28::fn_80271174()
{
    // NON-MATCHING: first draft
    float width = unkE4->fn_vt80() / 5.0f;
    float height = 128.0f * (width * 0.0078125f);
    float x = 0.6f - (0.2f * (float)floor(3.5) + 0.15f);
    float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};

    unk28.unk4 = fn_add<Struct_80262F40>(unk28.unk0, lbl_804E60AC);
    if (unk28.unk4 == 0) {
        return false;
    }
    unk28.unk1C = fn_add<Struct_80262414>(unk28.unk0, lbl_804E60B0);
    if (unk28.unk1C == 0) {
        return false;
    }
    unk28.unk1C->unk6E = false;
    unk28.unk1C->unk68 = 4;
    unk28.unk1C->fn_801E8F3C(0.5f, 0.48f, 0.0f, 3);
    unk28.unk1C->unk90 = 0.04f;

    unk28.unk94 = fn_add<Struct_801F377C>(unk28.unk0, lbl_804E60B4);
    if (unk28.unk94 == 0) {
        return false;
    }
    fn_setColor(unk28.unk94, 0xFF, 0xF2, 0, 0);
    unk28.unk94->unk6E = false;
    unk28.unk94->unk68 = 3;
    unk28.unk94->fn_801E8F3C(0.5f, 0.53f, 0.0f, 3);
    unk28.unk94->fn_801F4774(lbl_804E60A4);
    unk28.unk94->fn_801F4E00(1);
    unk28.unk94->unk94 = 4;

    unk28.unk98 = fn_add<Struct_801F377C>(unk28.unk0, "HighScore");
    if (unk28.unk98 == 0) {
        return false;
    }
    unk28.unk98->fn_vt54(Struct_8009A2A8(lbl_804E60E4));
    fn_setColor(unk28.unk98, 0xFF, 0x97, 3, 0);
    unk28.unk98->unk6E = false;
    unk28.unk98->unk68 = 1;
    unk28.unk98->fn_801E8F3C(0.0f, 0.39f, 0.0f, 3);
    unk28.unk98->fn_801F4774(lbl_804E60A8);
    unk28.unk98->fn_801F4E00(2);
    unk28.unk98->fn_801E96B8(0.75f, 0.75f, 0.0f, 3);

    unk28.unk9C = fn_add<Struct_801F377C>(unk28.unk0, "HighScoreActual");
    if (unk28.unk9C == 0) {
        return false;
    }
    unk28.unk9C->fn_vt5C("0");
    fn_setColor(unk28.unk9C, 0xFF, 0x97, 3, 0);
    unk28.unk9C->unk6E = false;
    unk28.unk9C->unk68 = 6;
    unk28.unk9C->fn_801E8F3C(0.34f, 0.36f, 0.0f, 3);
    unk28.unk9C->fn_801F4774(lbl_804E60A8);
    unk28.unk9C->fn_801F4E00(2);
    unk28.unk9C->fn_801E96B8(0.75f, 0.75f, 0.0f, 3);

    if (lbl_804E69C0->unkB10 == 1) {
        unk28.unkA4 = fn_add<Struct_801F377C>(unk28.unk0, lbl_804E60B4);
        if (unk28.unkA4 == 0) {
            return false;
        }
        unk28.unkA4->fn_vt54(Struct_8009A2A8(lbl_804E60E0));
        fn_setColor(unk28.unkA4, 0xFF, 0x97, 3, 0);
        unk28.unkA4->unk6E = false;
        unk28.unkA4->unk68 = 5;
        unk28.unkA4->fn_801E8F3C(0.5f, 0.99f, 0.0f, 3);
        unk28.unkA4->fn_801F4774(lbl_804E60A8);
        unk28.unkA4->fn_801F4E00(2);
        unk28.unkA4->fn_801E96B8(0.75f, 0.75f, 0.0f, 3);
        unk28.unkA4->fn_vt28(false);
    }
    if (lbl_804E69C0->unkB10 != 0) {
        unk28.unkA0 = fn_add<Struct_801F377C>(unk28.unk0, lbl_804E60B4);
        if (unk28.unkA0 == 0) {
            return false;
        }
        unk28.unkA0->fn_vt54(Struct_8009A2A8(lbl_804E60E8));
        fn_setColor(unk28.unkA0, 0xFF, 0xFF, 0xFF, 0);
        unk28.unkA0->unk6E = false;
        unk28.unkA0->unk68 = 7;
        unk28.unkA0->fn_801E8F3C(1.0f, 0.39f, 0.0f, 3);
        unk28.unkA0->fn_801F4774(lbl_804E60A8);
        unk28.unkA0->fn_801F4E00(2);
        unk28.unkA0->fn_801E96B8(0.8f, 0.8f, 0.0f, 3);
    }
    if (lbl_804E69C0->unkB10 == 0) {
        unk28.unkA8 = fn_add<Struct_801F377C>(unk28.unk0, lbl_804E60B4);
        if (unk28.unkA8 == 0) {
            return false;
        }
        unk28.unkA8->fn_vt54(Struct_8009A2A8(lbl_804E6100));
        fn_setColor(unk28.unkA8, 0, 0, 0, 0);
        unk28.unkA8->unk6E = false;
        unk28.unkA8->unk68 = 4;
        unk28.unkA8->fn_801E8F3C(0.5f, 0.8f, 0.0f, 3);
        unk28.unkA8->fn_801F4774(lbl_804E60A4);
        unk28.unkA8->fn_801F4E00(1);
        unk28.unkA8->unk94 = 4;
        unk28.unkA8->fn_801E96B8(0.8f, 0.8f, 0.0f, 3);
    }

    int n = unkEC.unk4;
    int index = 0;
    int count = n >= 7 ? n : 7;
    for (int i = 0; i < count; i++, index++) {
        if (index >= n) {
            index %= n;
        }
        Struct_8009A2A8 number;
        number.fn_8009B4D8("%d", i);
        Struct_80397438* data = fn_8027290C(index);
        if (data != 0) {
            int game = fn_800C5BF0(data->unk0);
            if ((float)i < 7.0f) {
                Struct_8027264C* item = new Struct_8027264C;
                item->unk10 = data;
                fn_802735F8(item, i, data->unkC0, x);
                if (fn_unlocked(game)) {
                    item->unk4->fn_vt28(false);
                } else {
                    item->unk4->fn_vt28(true);
                }
                unk28.unk4->fn_8026309C(item->unk0);
                unk28.unk4->fn_802634E8(item->unk0, Struct_8026350C(fn_8027096C, item));
                unk28.unk4->fn_80263550(item->unk0, Struct_8026350C(fn_802709A0, item));
                unk28.unk4->fn_802635B8(item->unk0, Struct_8026350C(fn_80270A10, item));
                if (unk28.unk8.unk4 != 0) {
                    int last = unk28.unk8.unk4 - 1;
                    Struct_801F4F98* prev = unk28.unk8[last]->unk0;
                    unk28.unk4->fn_80263134(prev, 1, item->unk0);
                    unk28.unk4->fn_80263134(item->unk0, 0, prev);
                }
                unk28.unk8.fn_80009A94(item);
                if (i == 2 || i == 3) {
                    if (i == 3) {
                        if (fn_unlocked(game)) {
                            unk28.unk94->fn_vt54(Struct_8009A2A8(unk28.unk8[i]->unk10->unkA0));
                            Struct_80103BA8* score = lbl_804E69C0->fn_80103BA8(game);
                            Struct_8009A2A8 text("0");
                            if (score != 0) {
                                Struct_8009A2A8 value;
                                value.fn_8009B4D8("%d", (int)score->unk4);
                                unk28.unk9C->fn_vt5C(value);
                            }
                        } else {
                            unk28.unk94->fn_vt54(lbl_804E60D4);
                            unk28.unk9C->fn_vt5C("0");
                        }
                    }
                    x += 0.25f;
                } else {
                    x += 0.2f;
                }
            }
            if (i < n) {
                fn_8027459C(i, game, data->unk20);
            }
        }
    }
    if (n > 0 && (int)unk28.unk8.unk4 > 0) {
        int last = unk28.unk8.unk4 - 1;
        unk28.unk4->fn_80263134(unk28.unk8[0]->unk0, 0, unk28.unk8[last]->unk0);
        unk28.unk4->fn_80263134(unk28.unk8[last]->unk0, 1, unk28.unk8[0]->unk0);
        unk28.unk4->fn_802632EC();
        unk28.unk4->fn_80263230(unk28.unk8[3]->unk0->unk20);
        fn_80272B74(3);
    }
    unk28.unk7C.unk14 = 0;

    unk28.unk7C.unk0 = fn_add<Struct_801F4F98>(unk28.unk0, "LeftMagnifyTexture");
    if (unk28.unk7C.unk0 == 0) {
        return false;
    }
    fn_8027294C(unk28.unk7C.unk0, 0.5f, 0.22f, lbl_804E60CC, uv, width, height, 4, false, 2);
    unk28.unk7C.unk0->unk68 = 4;
    unk28.unk7C.unk0->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);

    unk28.unk7C.unk4[0] = fn_add<Struct_801F4F98>(unk28.unk0, "LeftMagnifyTexture");
    if (unk28.unk7C.unk4[0] == 0) {
        return false;
    }
    int middle = unk28.unkB0 + 3;
    if (middle > (int)(unk28.unk8.unk4 - 1)) {
        middle %= (int)unk28.unk8.unk4;
    }
    fn_8027294C(unk28.unk7C.unk4[0], 0.35f, 0.22f, unk28.unk8[middle]->unk0->unk74.unk0, uv, width, height,
                4, false, 2);
    unk28.unk7C.unk4[0]->unk68 = 1;
    unk28.unk7C.unk4[0]->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);

    unk28.unk7C.unk4[1] = fn_add<Struct_801F4F98>(unk28.unk0, "RightMagnifyTexture");
    if (unk28.unk7C.unk4[1] == 0) {
        return false;
    }
    fn_8027294C(unk28.unk7C.unk4[1], 0.65f, 0.22f, lbl_804E60C0, uv, width, height, 4, false, 2);
    unk28.unk7C.unk4[1]->unk68 = 7;
    unk28.unk7C.unk4[1]->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);
    unk28.unk7C.unk4[1]->fn_801E9830(0.0f, 0.0f, 3);

    unk28.unk7C.unkC[0] = fn_add<Struct_801F4F98>(unk28.unk0, "LeftMagnifyTexture");
    if (unk28.unk7C.unkC[0] == 0) {
        return false;
    }
    fn_8027294C(unk28.unk7C.unkC[0], 0.35f, 0.22f, lbl_804E60C4, uv, width, height, 4, false, 2);
    unk28.unk7C.unkC[0]->unk68 = 1;
    unk28.unk7C.unkC[0]->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);
    middle = unk28.unkB0 + 3;
    if (middle > (int)(unk28.unk8.unk4 - 1)) {
        middle %= (int)unk28.unk8.unk4;
    }
    int game = fn_800C5BF0(unk28.unk8[middle]->unk10->unk0);
    unk28.unk7C.unkC[0]->fn_vt28(!fn_unlocked(game));

    unk28.unk7C.unkC[1] = fn_add<Struct_801F4F98>(unk28.unk0, "RightMagnifyTexture");
    if (unk28.unk7C.unkC[1] == 0) {
        return false;
    }
    fn_8027294C(unk28.unk7C.unkC[1], 0.65f, 0.22f, lbl_804E60C4, uv, width, height, 4, false, 2);
    unk28.unk7C.unkC[1]->unk68 = 7;
    unk28.unk7C.unkC[1]->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);
    unk28.unk7C.unkC[1]->fn_801E9830(0.0f, 0.0f, 3);

    unk28.unk18 = fn_add<Struct_801F4F98>(unk28.unk0, lbl_804E60B8);
    if (unk28.unk18 == 0) {
        return false;
    }
    {
        Struct_8009A2A8 buckle(lbl_804E60C0);
        if (lbl_804E69C0->unk8CC.unk80 == 0) {
            buckle += Struct_8009A2A8("_bronze");
        } else if (lbl_804E69C0->unk8CC.unk80 == 1) {
            buckle += Struct_8009A2A8("_silver");
        }
        fn_8027294C(unk28.unk18, 0.5f, 0.22f, buckle.unk0, uv, width, height, 4, false, 2);
        unk28.unk18->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);
    }
    return fn_80273C14() != 0;
}

// 0x8027264C
// Deletes the widgets
bool Struct_8026FD28::fn_8027264C()
{
    unk28.unk0->fn_801E1DAC();
    for (unsigned int i = 0; i < unk28.unk8.unk4; i++) {
        unk28.unk8.unk0[i]->unk0 = 0;
        unk28.unk8.unk0[i]->unk4 = 0;
        unk28.unk8.unk0[i]->unkC = 0;
        unk28.unk8.unk0[i]->unk8 = 0;
        unk28.unk8.unk0[i]->unk10 = 0;
        if (unk28.unk8.unk0[i] != 0) {
            delete unk28.unk8.unk0[i];
            unk28.unk8.unk0[i] = 0;
        }
    }
    unk28.unk8.fn_clear();
    unk28.unk20.fn_clear();
    unk28.unk30.fn_clear();
    unk28.unkAC = Struct_8009A2A8::fn_empty();
    unk28.unkB0 = 0;
    unk28.unk4 = 0;
    unk28.unk18 = 0;
    unk28.unk1C = 0;
    unk28.unk94 = 0;
    unk28.unk98 = 0;
    unk28.unk9C = 0;
    unk28.unkA0 = 0;
    unk28.unkA4 = 0;
    unk28.unkA8 = 0;
    unk28.unk0->fn_801E1DAC();
    return true;
}

// 0x802727BC
// Makes the list of the games that can be picked: the picked group's, or all of them
void Struct_8026FD28::fn_802727BC()
{
    if (lbl_804E69C0->unkB10 == 0) {
        Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
        if (profile->unk2D4 > -1) {
            Struct_800FD4DC* group = (unsigned int)profile->unk2D4 < profile->unk2C0.unk4
                                         ? profile->unk2C0[profile->unk2D4]
                                         : 0;
            if (group != 0) {
                for (int i = 0; i < (int)group->unk38; i++) {
                    const char* id =
                        (unsigned int)i < group->unk38 ? group->unk4[i]->unk0 : 0;
                    if (id != 0) {
                        unkEC.fn_80009A94(fn_800C5BF0(id));
                    }
                }
            }
        }
    } else {
        int n = fn_800C5C64();
        for (int i = 1; i < n; i++) {
            unkEC.fn_80009A94(i);
        }
    }
}

// 0x8027290C
// The game at a place in the list (0 if there's none)
Struct_80397438* Struct_8026FD28::fn_8027290C(int i)
{
    if (unkEC.unk4 != 0) {
        return fn_800C5BDC(unkEC.unk0[i]);
    }
    return 0;
}

// 0x8027294C
// Sets a sprite up
void Struct_8026FD28::fn_8027294C(Struct_801F4F98* w, float x, float y, const char* texture,
                                  float* uv, float width, float height, int justify,
                                  bool layout, int addressMode)
{
    w->fn_801F5CB0(Struct_8009A2A8(texture));
    w->fn_801E8F3C(x, y, 0.0f, 3);
    w->fn_801F61FC(width, height);
    w->unk68 = justify;
    w->fn_801F5DC8(uv[0], uv[1], uv[2], uv[3], 0.0f, 3);
    w->unk6E = layout;
    w->unk9C = addressMode;
}

// 0x80272A4C
// Plays a sound event of the level
void Struct_8026FD28::fn_80272A4C(const char* name, float time, bool restore, bool x)
{
    if (lbl_804E67C8 != 0) {
        static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CBA54(time, name, restore, x);
    }
}

// 0x80272A78
// Shows the carousel
void Struct_8026FD28::fn_80272A78()
{
    for (int i = 0; i < 7; i++) {
        bool picked = unk28.unk8[i]->unk8->unk6D;
        int game = fn_800C5BF0(unk28.unk8[i]->unk10->unk0);
        unk28.unk8[i]->unk0->fn_vt28(true);
        unk28.unk8[i]->unk8->fn_vt28(picked);
        unk28.unk8[i]->unk4->fn_vt28(!fn_unlocked(game));
    }
}

// 0x80272B74
// Puts a thumbnail in the middle
void Struct_8026FD28::fn_80272B74(int i)
{
    fn_800C5BF0(unk28.unk8.unk0[i]->unk10->unk0);
    unk28.unk8.unk0[i]->unk0->fn_801E8F3C(0.5f, 0.22f, 0.0f, 3);
    unk28.unk8.unk0[i]->unk0->fn_vt28(true);
    unk28.unk8.unk0[i]->unk8->fn_vt28(false);
    unk28.unk8.unk0[i]->unk0->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);
    unk28.unk8.unk0[i]->unk4->fn_801E96B8(1.5f, 1.5f, 0.0f, 3);
}

// Gives a thumbnail that goes to the other end the list's game next to its new neighbour's (only
// inlined)
inline void Struct_8026FD28::fn_setNext(Struct_8027264C* item, int neighbour)
{
    // NON-MATCHING: first draft
    int next = -1;
    if (unk28.unkB8 == 1) {
        next = fn_indexOf(unkEC, fn_800C5BF0(unk28.unk8.unk0[neighbour]->unk10->unk0)) + 1;
        if (next >= (int)unkEC.unk4) {
            next %= (int)unkEC.unk4;
        }
    } else if (unk28.unkB8 == 0) {
        next = fn_indexOf(unkEC, fn_800C5BF0(unk28.unk8.unk0[neighbour]->unk10->unk0)) - 1;
        if (next < 0) {
            next = unkEC.unk4 - 1;
        }
    }
    if (next > -1) {
        item->unk10 = fn_8027290C(next);
    }
}

// 0x80272C58
// Lays the carousel out after the menu has moved: the thumbnail that fell off one end gets the next
// game of the list and goes to the other, and the middle one's description is shown
void Struct_8026FD28::fn_80272C58(float dt)
{
    // NON-MATCHING: first draft
    float x = 0.6f - (0.2f * (float)floor(3.5) + 0.15f);
    int n = unk28.unk8.unk4;
    Struct_8009A2A8 state(unk28.unk4->fn_802632B0());
    if (strcmp(state.unk0, unk28.unkAC.unk0) != 0) {
        unk28.unkAC = state;
        if (unk28.unkAC.fn_header()->unk4 != 0) {
            Struct_8027264C* moved = 0;
            if (unk28.unkB8 == 1) {
                int from = unk28.unkB0 - 1;
                if (from < 0) {
                    from += n;
                }
                int to = from + 6;
                if (to >= n) {
                    to %= n;
                }
                moved = unk28.unk8.unk0[from];
                moved->unk0->fn_801E8F3C(unk28.unk8.unk0[to]->unk0->unk24,
                                         unk28.unk8.unk0[to]->unk0->unk28, 0.0f, 3);
                fn_setNext(unk28.unk8.unk0[from], to);
                unk28.unk8.unk0[from]->unk0->fn_801F5CB0(Struct_8009A2A8(unk28.unk8.unk0[from]->unk10->unkC0));
            } else if (unk28.unkB8 == 0) {
                int to = unk28.unkB0 + 1;
                if (to > n - 1) {
                    to %= n;
                }
                moved = unk28.unk8.unk0[unk28.unkB0];
                moved->unk0->fn_801E8F3C(unk28.unk8.unk0[to]->unk0->unk24,
                                         unk28.unk8.unk0[to]->unk0->unk28, 0.0f, 3);
                fn_setNext(unk28.unk8.unk0[unk28.unkB0], to);
                unk28.unk8.unk0[unk28.unkB0]->unk0->fn_801F5CB0(
                    Struct_8009A2A8(unk28.unk8.unk0[unk28.unkB0]->unk10->unkC0));
            }
            int k = unk28.unkB0;
            for (int i = 0; (float)i < 7.0f; i++, k++) {
                if (k >= n) {
                    k %= n;
                }
                if (i == 3) {
                    int game = fn_800C5BF0(unk28.unk8.unk0[k]->unk10->unk0);
                    if (fn_unlocked(game)) {
                        int players = 0;
                        Struct_80061FC8* screen = fn_screen();
                        if (screen != 0) {
                            Struct_80293A48* module = fn_charSelect(screen);
                            if (module != 0) {
                                players = module->unk200;
                            }
                        }
                        unk28.unk94->fn_vt54(unk28.unk8.unk0[k]->unk10->unkA0);
                        if (stricmp(unk28.unk8.unk0[k]->unk10->unk0, lbl_804E60DC) == 0) {
                            unk12B = true;
                            if (players > 3) {
                                unk12B = false;
                                unk28.unk94->fn_vt54(lbl_804E60D8);
                            }
                        }
                        Struct_80103BA8* score = lbl_804E69C0->fn_80103BA8(game);
                        Struct_8009A2A8 text("0");
                        if (score != 0) {
                            Struct_8009A2A8 value;
                            value.fn_8009B4D8("%d", (int)score->unk4);
                            unk28.unk9C->fn_vt5C(value);
                        }
                    } else {
                        const char* id = unk28.unk8.unk0[k]->unk10->unk0;
                        if (!stricmp(id, lbl_804E6080)) {
                            unk28.unk94->fn_vt54(lbl_804E6084);
                        } else if (!stricmp(id, lbl_804E6088)) {
                            unk28.unk94->fn_vt54(lbl_804E608C);
                        } else if (!stricmp(id, lbl_804E6090)) {
                            unk28.unk94->fn_vt54(lbl_804E6098);
                        } else if (!stricmp(id, lbl_804E6094)) {
                            unk28.unk94->fn_vt54(lbl_804E6098);
                        } else {
                            unk28.unk94->fn_vt54(lbl_804E60D4);
                        }
                        unk28.unk9C->fn_vt5C("0");
                    }
                }
                if (unk28.unkB8 == 0) {
                    if (i == 4) {
                        Struct_801F4F98* w = unk28.unk8.unk0[k]->unk0;
                        w->fn_801E8F3C(0.55f, w->unk28, 0.0f, 3);
                    }
                } else if (unk28.unkB8 == 1 && i == 2) {
                    Struct_801F4F98* w = unk28.unk8.unk0[k]->unk0;
                    w->fn_801E8F3C(0.45f, w->unk28, 0.0f, 3);
                }
                if (moved != unk28.unk8.unk0[k]) {
                    float time = 0.3f;
                    if (fn_state() == 3 || fn_state() == 5) {
                        time = 0.05f;
                    }
                    unk28.unk8.unk0[k]->unk0->fn_801E8F3C(x, 0.22f, time, 2);
                    int game = fn_800C5BF0(unk28.unk8.unk0[k]->unk10->unk0);
                    unk28.unk8.unk0[k]->unk0->fn_vt28(true);
                    unk28.unk8.unk0[k]->unk8->fn_vt28(true);
                    unk28.unk8.unk0[k]->unk4->fn_vt28(!fn_unlocked(game));
                }
                if (unk28.unkB8 == 0) {
                    if (i == 3) {
                        x += 0.3f;
                    } else {
                        x += 0.2f;
                    }
                } else if (unk28.unkB8 == 1) {
                    if (i == 2) {
                        x += 0.3f;
                    } else {
                        x += 0.2f;
                    }
                }
            }
        }
    }
}

// 0x802735F8
// Makes a thumbnail's widgets
void Struct_8026FD28::fn_802735F8(Struct_8027264C* item, int index, const char* texture, float x)
{
    // NON-MATCHING: first draft
    float width = unkE4->fn_vt80() / 5.0f;
    float height = 128.0f * (width * 0.0078125f);
    float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    Struct_8009A2A8 number;
    number.fn_8009B4D8("%d", index);

    item->unk0 = fn_add<Struct_801F4F98>(unk28.unk0, Struct_8009A2A8("thumbnailImage_") + number);
    fn_8027294C(item->unk0, x, 0.22f, texture, uv, width, height - 5.0f, 4, false, 2);

    item->unk4 = fn_add<Struct_801F4F98>(unk28.unk0, Struct_8009A2A8("lockedImage_") + number);
    fn_8027294C(item->unk4, 0.0f, 0.0f, lbl_804E60C4, uv, width, height - 5.0f, 4, false, 2);
    item->unk4->fn_801EAACC(true, true);
    fn_setAnchor(item->unk4, 0.5f, 0.5f);

    item->unkC = fn_add<Struct_801F4F98>(unk28.unk0, Struct_8009A2A8("tournamentImage_") + number);
    fn_8027294C(item->unkC, 0.0f, 0.0f, lbl_804E60C8, uv, width, height, 4, false, 2);
    item->unkC->fn_801EAACC(true, true);
    fn_setAnchor(item->unkC, 0.5f, 0.5f);
    item->unkC->fn_vt28(false);

    item->unk8 = fn_add<Struct_801F4F98>(unk28.unk0, Struct_8009A2A8("borderImage_") + number);
    fn_8027294C(item->unk8, 0.0f, 0.0f, lbl_804E60BC, uv, width, height, 4, false, 2);
    item->unk8->fn_801EAACC(true, true);
    fn_setAnchor(item->unk8, 0.5f, 0.5f);

    item->unk0->fn_vt38(item->unk4);
    item->unk0->fn_vt38(item->unkC);
    item->unk0->fn_vt38(item->unk8);
}

// 0x80273C14
// Makes the five clapper boards
bool Struct_8026FD28::fn_80273C14()
{
    float step = 96.0f / unkE4->fn_vt80();
    float left = 0.5f - (0.005f + (2.0f * step + 0.01f));
    for (int i = 0; i < 5; i++) {
        if (!fn_80273DB0(&unk28.unk40[i], i, 0.01f + ((float)i * step + left), 0.8f)) {
            return false;
        }
    }
    return true;
}

// 0x80273D30
// Shows or hides the clapper boards
void Struct_8026FD28::fn_80273D30(bool show)
{
    for (int i = 0; i < 5; i++) {
        unk28.unk40[i].unk0->fn_vt28(show);
        unk28.unk40[i].unk4->fn_vt28(false);
    }
}

// 0x80273DB0
// Makes a clapper board and the picture on it
bool Struct_8026FD28::fn_80273DB0(Struct_802765B4* clapper, int index, float x, float y)
{
    float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    uv[0] = lbl_804EAA90[0];
    uv[2] = lbl_804EAA90[1];
    float imageUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    Struct_8009A2A8 boardName;
    boardName.fn_8009B4D8("ClapperBoard_%d", index);
    Struct_8009A2A8 imageName;
    imageName.fn_8009B4D8("ClapperBoardGameImage_%d", index);

    clapper->unk0 = fn_add<Struct_801F4F98>(unk28.unk0, boardName);
    if (clapper->unk0 == 0) {
        return false;
    }
    fn_8027294C(clapper->unk0, x, y, lbl_804E60F4, uv, 96.0f, 96.0f, 4, false, 2);
    clapper->unk0->fn_vt28(true);

    clapper->unk4 = fn_add<Struct_801F4F98>(unk28.unk0, imageName);
    if (clapper->unk4 == 0) {
        return false;
    }
    y += 18.0f / unkE4->fn_vt84();
    fn_8027294C(clapper->unk4, x, y, lbl_804E60F8, imageUv, 70.0f, 40.0f, 4, false, 2);
    clapper->unk4->fn_vt28(false);
    return true;
}

// 0x80274128
// Starts the tournament with the picked games
void Struct_8026FD28::fn_80274128()
{
    // NON-MATCHING: first draft
    lbl_804E69BC = 0;
    lbl_804E69C0->fn_profile()->fn_8010057C();
    for (int i = 0; i < 4; i++) {
        Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
        for (int j = 0; j < 0x20; j++) {
            player->unk20[j] = 0.0f;
        }
    }
    Struct_800FD4DC* group = lbl_804E69C0->fn_profile()->fn_8010043C(lbl_804E60FC);
    if (group != 0) {
        for (unsigned int i = 0; i < unk28.unk30.unk4; i++) {
            group->fn_800FD790(unk28.unk30.unk0[i]);
        }
        int game = lbl_804E69C0->fn_profile()->fn_80100AC4();
        fn_800C8668();
        fn_800DAB80(game);
    }
}

// 0x802743A8
// Turns the carousel back
void Struct_8026FD28::fn_802743A8(float dt)
{
    fn_80272A4C(lbl_804E60EC, 0.0f, false, false);
    unk12E = 6;
    unk28.unkB8 = 0;
    unk28.unk4->fn_80263414(unk28.unkB8);
    unk28.unk1C->fn_80262CD0();
    unk28.unkB0--;
    if (unk28.unkB0 < 0) {
        unk28.unkB0 += 7;
    }
    int from = unk28.unkB4;
    unk28.unkB4--;
    if (unk28.unkB4 < 0) {
        unk28.unkB4 += unkEC.unk4;
    }
    fn_802759E0(from, unk28.unkB4, unk28.unkB8);
    fn_80272C58(dt);
}

// 0x8027448C
// Turns the carousel on
void Struct_8026FD28::fn_8027448C(float dt)
{
    fn_80272A4C(lbl_804E60EC, 0.0f, false, false);
    unk12E = 6;
    unk28.unkB8 = 1;
    unk28.unk4->fn_80263414(unk28.unkB8);
    unk28.unk1C->fn_80262C30();
    unk28.unkB0++;
    if (unk28.unkB0 > 6) {
        unk28.unkB0 %= 7;
    }
    int from = unk28.unkB4;
    unk28.unkB4++;
    if (unk28.unkB4 > (int)(unkEC.unk4 - 1)) {
        unk28.unkB4 %= (int)unkEC.unk4;
    }
    fn_802759E0(from, unk28.unkB4, unk28.unkB8);
    fn_80272C58(dt);
}

// 0x8027459C
// Makes a game's title and adds it to the title spinner
void Struct_8026FD28::fn_8027459C(int index, int game, const char* text)
{
    Struct_8009A2A8 number;
    number.fn_8009B4D8("%d", index);
    Struct_801F377C* w = fn_add<Struct_801F377C>(
        unk28.unk0, (Struct_8009A2A8("itemTitle_") + number).unk0);
    w->fn_801F4774(Struct_8009A2A8(lbl_804E60A8));
    w->fn_801F4E00(2);
    w->unk6E = false;
    if (fn_unlocked(game)) {
        w->fn_vt54(Struct_8009A2A8(text));
    } else {
        w->fn_vt54(Struct_8009A2A8(lbl_804E60D0));
    }
    w->unk68 = 4;
    w->fn_801E8F3C(0.5f, 0.48f, 0.0f, 3);
    fn_setColor(w, 0xFF, 0xFF, 0xFF, 0);
    unk28.unk1C->fn_80262988(w);
    unk28.unk1C->fn_vt38(w);
    unk28.unk20.fn_80009A94(w);
}

// 0x8027481C
// Runs the states that take time: leaving, the game's confirmation, the random pick
bool Struct_8026FD28::fn_8027481C(float dt)
{
    if (fn_state() == 0 && fn_next() == 3) {
        static_cast<Struct_8017990C*>(unk10)->fn_vt2C(6);
        unk12E = 7;
        return true;
    }
    if (fn_state() == 0 && fn_next() == 4) {
        static_cast<Struct_8017990C*>(unk10)->fn_vt2C(3);
        unk12E = 7;
        return true;
    }
    if ((fn_state() == 1 || fn_state() == 3) && fn_next() == 5) {
        if (unk114 == 0.0f) {
            int i = unk28.unkB0 + 3;
            if (i > (int)(unk28.unk8.unk4 - 1)) {
                i %= (int)unk28.unk8.unk4;
            }
            unk28.unk8.unk0[i]->unk0->fn_801E9B18(1.0f, 1.1f, 0.3f, 0.5f);
            unk28.unk18->fn_801E9B18(1.0f, 1.1f, 0.3f, 0.5f);
            Struct_80397438* data = fn_800C5BDC(lbl_804E6A98);
            if (data != 0 && strlen(data->unkF0) != 0) {
                fn_80272A4C(data->unkF0, 0.0f, false, false);
            }
        }
        if (unk114 > 3.0f) {
            unk114 = 0.0f;
            if (lbl_804E675C->unk8[lbl_804E675C->unk4 - 1] == 0x80000) {
                lbl_804E675C->fn_80042004(0x80000);
            }
            unk12E = 7;
            fn_800C8668();
            fn_800DAB80(lbl_804E6A98);
        } else {
            unk114 += dt;
        }
        return true;
    }
    if (fn_state() == 1 && fn_next() == 6) {
        if (unk118 >= 0.3f) {
            unk118 = 0.0f;
            unk12E = 1;
        } else {
            unk118 += dt;
        }
        return true;
    }
    if (fn_state() == 4) {
        if (unk11C >= 0.8f) {
            unk11C = 0.0f;
            unk120 = fn_randRange(1.25f * 0.33f, 1.25f);
            fn_80270CD4(5);
            unk12E = 6;
            fn_8027448C(dt);
            unk129 = rand() % 2 == 0;
            unk10C++;
        } else {
            unk11C += dt;
        }
        return true;
    }
    if (fn_state() == 6) {
        if (unk11C >= 1.0f) {
            unk11C = 0.0f;
            unk10C = 0;
            unk108 = 0;
            unk12E = 1;
            fn_80270CD4(1);
            fn_802758E8();
            if (lbl_804E69C0->unkB10 == 1) {
                fn_overlay()->fn_80261D30(5);
            } else {
                fn_overlay()->fn_80261D30(11);
            }
        } else {
            unk11C += dt;
        }
        return true;
    }
    if (fn_state() == 5 && fn_next() == 6) {
        if (unk11C >= unk120) {
            unk118 = 0.0f;
            unk11C = 0.0f;
            fn_80270CD4(3);
            fn_8027448C(dt);
            unk129 = false;
            unk10C++;
        } else {
            if (unk118 >= 0.05f) {
                unk118 = 0.0f;
                if (unk129) {
                    fn_802743A8(dt);
                } else {
                    fn_8027448C(dt);
                }
            } else {
                unk118 += dt;
            }
            unk11C += dt;
        }
        return true;
    }
    if (fn_state() == 3 && fn_next() == 6) {
        if (unk118 >= 0.05f) {
            unk118 = 0.0f;
            int i = unk28.unkB0 + 3;
            if (i > (int)(unk28.unk8.unk4 - 1)) {
                i %= (int)unk28.unk8.unk4;
            }
            fn_80272B74(i);
            if (unk10C == unk108) {
                Struct_80397438* data = fn_8027290C(unk28.unkB4);
                if (data != 0) {
                    bool ok = true;
                    if (stricmp(data->unk0, lbl_804E60DC) == 0) {
                        Struct_80061FC8* screen = fn_screen();
                        if (screen != 0) {
                            Struct_80293A48* module = fn_charSelect(screen);
                            if (module != 0 && module->unk200 > 3) {
                                ok = false;
                            }
                        }
                    }
                    if (ok && fn_unlocked(fn_800C5BF0(data->unk0))) {
                        if (lbl_804E69C0->unkB10 == 1) {
                            fn_pick(data);
                            if (unk28.unk30.unk4 == 5) {
                                fn_80270CD4(6);
                            } else {
                                unk108 = rand() % ((int)unkEC.unk4 / 2 - 1) + 1;
                                unk10C = 0;
                                if (rand() % (int)unkEC.unk4 % 2 == 0) {
                                    fn_8027448C(dt);
                                    unk129 = false;
                                } else {
                                    fn_802743A8(dt);
                                    unk129 = true;
                                }
                                unk10C++;
                            }
                        } else {
                            unk128 = true;
                            fn_80270CD4(6);
                        }
                    } else if (unk129) {
                        fn_802743A8(dt);
                    } else {
                        fn_8027448C(dt);
                    }
                } else {
                    unk12E = 1;
                }
            } else {
                if (unk129) {
                    fn_802743A8(dt);
                } else {
                    fn_8027448C(dt);
                }
                unk10C++;
            }
        } else {
            unk118 += dt;
        }
        return true;
    }
    return false;
}

// 0x80275844
// Moves the level's view to the talent scout
bool Struct_8026FD28::fn_80275844()
{
    if (!unk12A) {
        Struct_80275844_Camera* camera = static_cast<Struct_80275844_Camera*>(fn_getObject(unkFC));
        if (camera != 0 && camera->unkA0 != 0) {
            unk100 = camera->unkA0->fn_8010C1A0();
            camera->unkA0->fn_8010C9A0(0.6f);
            unk12A = true;
        }
    }
    return true;
}

// 0x802758E8
// And back
bool Struct_8026FD28::fn_802758E8()
{
    if (unk12A) {
        Struct_8010BFDC* view = lbl_804E6A20->unk18;
        if (unk100 != 0 && view != 0) {
            view->fn_8010C3A8(unk100, false, 0.6f);
            unk12A = false;
        }
    }
    return true;
}

// 0x80275950
// Starts the talent scout's orb
void Struct_8026FD28::fn_80275950()
{
    Struct_80021F3C* scout = lbl_804E67C8->fn_8005E4E0("OBJ_Talent_Scout");
    if (scout != 0) {
        fn_800DA790(scout, "PlayStartOrbAnims");
    }
}

// 0x80275998
// And ends it
void Struct_8026FD28::fn_80275998()
{
    Struct_80021F3C* scout = lbl_804E67C8->fn_8005E4E0("OBJ_Talent_Scout");
    if (scout != 0) {
        fn_800DA790(scout, "PlayEndOrbAnims");
    }
}

// 0x802759E0
// Slides the magnified pictures: the one shown leaves and the other one comes in
bool Struct_8026FD28::fn_802759E0(int from, int to, int direction)
{
    Struct_80397438* oldGame = fn_8027290C(from);
    Struct_80397438* newGame = fn_8027290C(to);
    if (oldGame != 0 && newGame != 0) {
        float time = 0.3f;
        if (fn_state() == 3 || fn_state() == 5) {
            time = 0.05f;
        }
        Struct_8026FD28_Magnifier& magnifier = unk28.unk7C;
        unsigned char other = magnifier.unk14 == 0;
        if (unk28.unkB8 == 1) {
            magnifier.unk4[magnifier.unk14]->unk68 = 1;
            magnifier.unk4[magnifier.unk14]->fn_801E8F3C(0.35f, 0.22f, 0.0f, 3);
            magnifier.unk4[magnifier.unk14]->fn_801F5FE0(0.0f, 1.0f, 0.0f, 3);
            magnifier.unk4[magnifier.unk14]->fn_801F5CB0(Struct_8009A2A8(oldGame->unkC0));
            magnifier.unk4[magnifier.unk14]->fn_801E9830(0.0f, time, 2);
            magnifier.unk4[magnifier.unk14]->fn_801F5FE0(1.0f, 1.0f, time, 2);
            magnifier.unkC[magnifier.unk14]->unk68 = 1;
            magnifier.unkC[magnifier.unk14]->fn_801E8F3C(0.35f, 0.22f, 0.0f, 3);
            magnifier.unkC[magnifier.unk14]->fn_801F5FE0(0.0f, 1.0f, 0.0f, 3);
            magnifier.unkC[magnifier.unk14]->fn_vt28(!fn_unlocked(fn_800C5BF0(oldGame->unk0)));
            magnifier.unkC[magnifier.unk14]->fn_801E9830(0.0f, time, 2);
            magnifier.unkC[magnifier.unk14]->fn_801F5FE0(1.0f, 1.0f, time, 2);
            magnifier.unk4[other]->unk68 = 7;
            magnifier.unk4[other]->fn_801E8F3C(0.65f, 0.22f, 0.0f, 3);
            magnifier.unk4[other]->fn_801F5FE0(0.0f, 0.0f, 0.0f, 3);
            magnifier.unk4[other]->fn_801F5CB0(Struct_8009A2A8(newGame->unkC0));
            magnifier.unk4[other]->fn_801E9830(1.5f, time, 2);
            magnifier.unk4[other]->fn_801F5FE0(0.0f, 1.0f, time, 2);
            magnifier.unkC[other]->unk68 = 7;
            magnifier.unkC[other]->fn_801E8F3C(0.65f, 0.22f, 0.0f, 3);
            magnifier.unkC[other]->fn_801F5FE0(0.0f, 0.0f, 0.0f, 3);
            magnifier.unkC[other]->fn_vt28(!fn_unlocked(fn_800C5BF0(newGame->unk0)));
            magnifier.unkC[other]->fn_801E9830(1.5f, time, 2);
            magnifier.unkC[other]->fn_801F5FE0(0.0f, 1.0f, time, 2);
            magnifier.unk14 = other;
        } else if (unk28.unkB8 == 0) {
            magnifier.unk4[other]->unk68 = 1;
            magnifier.unk4[other]->fn_801E8F3C(0.35f, 0.22f, 0.0f, 3);
            magnifier.unk4[other]->fn_801F5FE0(1.0f, 1.0f, 0.0f, 3);
            magnifier.unk4[other]->fn_801F5CB0(Struct_8009A2A8(newGame->unkC0));
            magnifier.unk4[other]->fn_801E9830(1.5f, time, 2);
            magnifier.unk4[other]->fn_801F5FE0(0.0f, 1.0f, time, 2);
            magnifier.unkC[other]->unk68 = 1;
            magnifier.unkC[other]->fn_801E8F3C(0.35f, 0.22f, 0.0f, 3);
            magnifier.unkC[other]->fn_801F5FE0(1.0f, 1.0f, 0.0f, 3);
            magnifier.unkC[other]->fn_vt28(!fn_unlocked(fn_800C5BF0(newGame->unk0)));
            magnifier.unkC[other]->fn_801E9830(1.5f, time, 2);
            magnifier.unkC[other]->fn_801F5FE0(0.0f, 1.0f, time, 2);
            magnifier.unk4[magnifier.unk14]->unk68 = 7;
            magnifier.unk4[magnifier.unk14]->fn_801E8F3C(0.65f, 0.22f, 0.0f, 3);
            magnifier.unk4[magnifier.unk14]->fn_801F5FE0(0.0f, 1.0f, 0.0f, 3);
            magnifier.unk4[magnifier.unk14]->fn_801F5CB0(Struct_8009A2A8(oldGame->unkC0));
            magnifier.unk4[magnifier.unk14]->fn_801E9830(0.0f, time, 2);
            magnifier.unk4[magnifier.unk14]->fn_801F5FE0(0.0f, 0.0f, time, 2);
            magnifier.unkC[magnifier.unk14]->unk68 = 7;
            magnifier.unkC[magnifier.unk14]->fn_801E8F3C(0.65f, 0.22f, 0.0f, 3);
            magnifier.unkC[magnifier.unk14]->fn_801F5FE0(0.0f, 1.0f, 0.0f, 3);
            magnifier.unkC[magnifier.unk14]->fn_vt28(!fn_unlocked(fn_800C5BF0(oldGame->unk0)));
            magnifier.unkC[magnifier.unk14]->fn_801E9830(0.0f, time, 2);
            magnifier.unkC[magnifier.unk14]->fn_801F5FE0(0.0f, 0.0f, time, 2);
            magnifier.unk14 = other;
        }
        return true;
    }
    return false;
}

// 0x80276168
// Locks the other players' pads out of the menu, or lets them back in
void Struct_8026FD28::fn_80276168(bool lock)
{
    // NON-MATCHING: first draft
    if (lock) {
        if (lbl_804E675C->unk8[lbl_804E675C->unk4 - 1] != 0x80000) {
            lbl_804E675C->fn_80041FE8(0x80000);
        }
        if (lbl_804E69C0->unkB10 != 0) {
            for (int i = 0; i < 4; i++) {
                if (i != unk110) {
                    lbl_804C30D8.fn_setPad(i, false);
                }
            }
        }
        unk12C = true;
    } else {
        if (lbl_804E675C->unk8[lbl_804E675C->unk4 - 1] == 0x80000) {
            lbl_804E675C->fn_80042004(0x80000);
        }
        if (lbl_804E69C0->unkB10 != 0) {
            for (int i = 0; i < 4; i++) {
                lbl_804C30D8.fn_setPad(i, true);
            }
        }
        unk12C = false;
    }
}

// 0x80276324
// Whether input is held off (it never is)
bool Struct_8026FD28::fn_80276324()
{
    return false;
}
