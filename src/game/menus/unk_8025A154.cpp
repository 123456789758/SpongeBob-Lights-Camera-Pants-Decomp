// The file name is made up (the original's isn't known).
// The tally screen: counts the players' scores up in columns with medals, shows the goal, the
// winner and confetti, then saves and shows the unlock screen or the menu to go on from. The names
// are made up.

#include <math.h>
#include <string.h>

#include "game/menus/unk_8025A154.h"
#include "game/minigames/sandstadium/jigonthebrig/unk_802578C4.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/unk_80260A60.h"
#include "game/ui/widgets/unk_8026DB58.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "game/system/unk_800FD4DC.h"
#include "game/system/unk_800C5BDC.h"
#include "game/ui/unk_800D4A20.h"
#include "game/rendering/unk_801786C8.h"
#include "game/menus/unk_802991A4.h"
#include "game/system/unk_800DAB78.h"
#include "game/system/unk_800CB2A0.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/system/unk_800D1A88.h"
#include "game/unk_ids.h"
#include "engine/input/unk_80029550.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/sound/unk_80047788.h"

// unk_800D4A20.cpp
void fn_800D4C4C(Struct_800D4C4C* movie);
extern Struct_800D5114* lbl_804E69E0;

extern Struct_800D1BE8* lbl_804E69A0;

extern Struct_8006FB30* lbl_804E675C;
extern unsigned char lbl_804E69BC;
extern int lbl_804E69B8;
extern const char* lbl_804E5A88;

// The texture coordinates of the board and of the bars
static const float lbl_8038ED58[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const float lbl_8038ED68[4] = {0.0f, 0.0f, 1.0f, 4.0f};

// The names used on the save and menu screens
static const char sConfetti[] = "rwf_confeti.rwf";
static const char sSaveLayout[] = "ConfirmSaveFSMLayout";
static const char sSaveBackground[] = "ConfirmSaveBackground";
static const char sGreenScreen[] = "tex_fe_greenscreen";
static const char sMenuFont[] = "sbpausemenu.fon";
static const char sLoadAnim[] = "tx8_fe_load_anim";
static const char sSaveIcon[] = "AnimatedSaveIcon";

#pragma explicit_zero_data on
int lbl_804E6010 = 0;
#pragma explicit_zero_data reset
// The games unlocked by each goal, and the text ids that go with them (not used)
const char* lbl_804E6014 = "mg_0003";
const char* lbl_804E6018 = "mg_0097";
const char* lbl_804E601C = "mg_0008";
// The medals' textures, the roles' and their points' text ids
const char* lbl_803A0898[3] = {"tex_hud_tally_bronze", "tex_hud_tally_silver",
                               "tex_hud_tally_gold"};
const char* lbl_803A08A4[8] = {"999-810", "999-811", "999-812", "999-813",
                               "999-814", "999-815", "999-816", "999-817"};
const char* lbl_803A08C4[3] = {"999-850", "999-851", "999-852"};

// The texture coordinates of each medal's head
float lbl_803A08D0[4][4] = {
    {0.0f, 0.0f, 0.25f, 1.0f},
    {0.25f, 0.0f, 0.5f, 1.0f},
    {0.5f, 0.0f, 0.75f, 1.0f},
    {0.75f, 0.0f, 1.0f, 1.0f},
};

// The menu's text ids, in a tournament and out of one
const char* lbl_803A0910[3] = {"999-410", "999-411", "999-412"};
const char* lbl_803A091C[3] = {"999-413", "999-414", "999-412"};

// The range of the menu to go back to
#pragma explicit_zero_data on
int lbl_804E6020 = 0;
#pragma explicit_zero_data reset
int lbl_804E6024 = 10;

// A character's name and its head's texture
struct Struct_804C3200 {
    Struct_804C3200(const char* name, const char* texture) : unk0(name), unk4(texture) {}

    /* 0x00 */ const char* unk0;
    /* 0x04 */ const char* unk4;
};
extern Struct_804C3200 lbl_804C3200[6];

// The texture of a character's head (0 if there's none)
static inline const char* fn_findHead(const char* player) {
    for (int i = 0; i < 6; i++) {
        int diff = stricmp(Struct_8009A2A8(lbl_804C3200[i].unk0).fn_80069074(), player);
        if (diff == 0) {
            return lbl_804C3200[i].unk4;
        }
    }
    return 0;
}

// Gives a widget its colour at once
static inline void fn_setColor(Struct_801E8300* w, int red, int green, int blue, int alpha) {
    Struct_801F_Color color;
    color.unk0 = red;
    color.unk1 = green;
    color.unk2 = blue;
    color.unk3 = alpha;
    w->fn_801E8E20(&color, 0.0f);
}

// Covers a screen with four green screen sprites, named by format and their places (a macro: the
// sprite's name is a local of the function that uses it)
#define ADD_GREEN_SCREEN(screen, format)                              \
    for (unsigned int i = 0; i < 4; i++) {                            \
        Struct_8009A2A8 name;                                         \
        name.fn_8009B4D8(format, i);                                  \
        Struct_801F4F98* sprite = static_cast<Struct_801F4F98*>(      \
            (screen)->fn_801E155C(name.fn_80069074(), 1, -1));        \
        if (sprite != 0) {                                            \
            sprite->fn_801F5CB0(sGreenScreen);                        \
            if (i == 0) {                                             \
                sprite->fn_801E8F3C(0.2f, 0.2f, 0.0f, 3);             \
                sprite->fn_801F5DC8(1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 3); \
            } else if (i == 1) {                                      \
                sprite->fn_801E8F3C(0.8f, 0.2f, 0.0f, 3);             \
                sprite->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3); \
            } else if (i == 2) {                                      \
                sprite->fn_801E8F3C(0.8f, 0.8f, 0.0f, 3);             \
                sprite->fn_801F5DC8(0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 3); \
            } else {                                                  \
                sprite->fn_801E8F3C(0.2f, 0.8f, 0.0f, 3);             \
                sprite->fn_801F5DC8(1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3); \
            }                                                         \
            Struct_801F_Size size;                                    \
            size.unk0 = 0.6f;                                         \
            size.unk4 = 0.6f;                                         \
            sprite->fn_vt24(&size);                                   \
            sprite->unk68 = 4;                                        \
            sprite->unk6E = false;                                    \
            sprite->unk9C = 2;                                        \
        }                                                             \
    }

// Whether a button of the pad was just pressed
static inline bool fn_pressed(Struct_80029550* pad, unsigned char button) {
    unsigned char b;
    if (pad->unkC != 0) {
        b = pad->unkC[button];
    } else {
        b = button;
    }
    int mask = 1 << b;
    return (pad->unk18 & mask) && !(pad->unk14 & mask);
}

// n kept between the least and the most lbl_804E69B8 can be
static inline int fn_limit(int n) {
    if (lbl_804E6020 > n) {
        return lbl_804E6020;
    } else if (lbl_804E6024 < n) {
        return lbl_804E6024;
    } else {
        return n;
    }
}

// Clears a player's score in each game
static inline void fn_clearScores(Struct_800FF250* player) {
    for (int j = 0; j < 0x20; j++) {
        player->unk20[j] = 0.0f;
    }
}

// The settings of the game called name
static inline Struct_80103BA8* fn_tuneOf(Struct_80102F18* profiles, const char* name) {
    return profiles->fn_80103BA8(fn_800C5BF0(name));
}

// 0x8025A154
Struct_8025A154::Struct_8025A154()
    : unk104(0),
      unk108(0),
      unk10C(false),
      unk110(0),
      unk114(0),
      unk118(0),
      unk12C(false),
      unk130(0),
      unk134(0),
      unk138(0),
      unk13C(0),
      unk140(false) {
    unk18 = 0;
    unk28 = 0;
    unk24 = 0.0f;
    unk21 = false;
    unk20 = false;
    unk22 = false;
    unk144 = 0;
    unk148 = 0;
    unk14C = false;
    unk154 = -1;
    unk158 = false;
    unk15C = "";
    unk12C = false;
    unk160 = false;
    unk164 = 0;
    unk168 = false;
    unk169 = false;
    unk16C = 0.0f;
    unk170 = 0.0f;
    unk174 = false;
    unk175 = false;
    unk178 = -1;
    unk17C = false;
    unk180 = -1;
}

// 0x8025A348
Struct_8025A154::~Struct_8025A154() {
}

// Which kind of game the profiles are playing
static inline int fn_getMode(const Struct_80102F18* profiles) { return profiles->unkB10; }

// 0x8025A3EC
float Struct_8025A154::fn_8025A3EC(Struct_800FF250* player, float* a, float* b, float* c) {
    float total;
    total = *a = *b = *c = 0.0f;
    int index = lbl_804E69C0->fn_profile()->unk2D4;
    if (index >= 0 && index < fn_800C5D10()) {
        Struct_800FD4DC* group = lbl_804E69C0->fn_profile()->unk2C0[index];
        if (lbl_804E69C0->unkB10 == 0) {
            *a = player->fn_800FF250(group->unk4[0]->unk0);
            *b = player->fn_800FF250(group->unk4[1]->unk0);
            *c = player->fn_800FF250(group->unk4[2]->unk0);
            total = *c + (*a + *b);
        } else {
            Struct_80009A94<int> seen;
            for (int i = 0; i < group->unk38; i++) {
                bool found = false;
                Struct_8009A2A8 name(group->unk4[i]->unk0);
                int game = fn_800C5BF0(name.fn_80069074());
                for (unsigned int j = 0; j < seen.unk4; j++) {
                    if (game == seen[j]) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    total += player->fn_800FF250(name.fn_80069074());
                    seen.fn_80009A94(game);
                }
            }
            *a = total;
            seen.fn_clear();
        }
    }
    return total;
}

// The current profile's i'th player (0 if there's no such player)
static inline Struct_800FF250* fn_currentPlayer(int i) {
    Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
    if (profile->fn_isPlayer(i)) {
        return &profile->unk0[i];
    }
    return 0;
}

// The best score among the players, keeping the best one's name; of equal ones, one at random (it's
// only in the game as part of fn_vt10; its name is ours)
float Struct_8025A154::fn_findBest() {
    float max = 0.0f;
    int i;
    for (i = 0; i < 4; i++) {
        Struct_800FF250* player = fn_currentPlayer(i);
        if (player->unkA4 > max) {
            max = player->unkA4;
            unk15C = player->unk0;
        } else if (fabsf(player->unkA4 - max) < 1e-6f &&
                   fn_randRange(0.0f, 1.0f) > 0.5f) {
            unk15C = player->unk0;
        }
    }
    return max;
}

// The goal of the picked group: each mini-game's points times its share for the difficulty...
static inline float fn_goalSum() {
    float sum = 0.0f;
    int index = lbl_804E69C0->fn_profile()->unk2D4;
    int level = lbl_804E69C0->unk8CC.unk80;
    if (index >= 0 && index < fn_800C5D10()) {
        Struct_800FD4DC* group = lbl_804E69C0->fn_profile()->unk2C0.unk0[index];
        for (int i = 0; i < group->unk38; i++) {
            Struct_80103BA8* tune = fn_tuneOf(lbl_804E69C0, group->unk4[i]->unk0);
            sum += tune->unk20 * tune->unk14[level];
        }
    }
    return sum;
}

// ... and the points they're divided by
static inline float fn_goalWeight() {
    float weight = 0.0f;
    int index = lbl_804E69C0->fn_profile()->unk2D4;
    if (index >= 0 && index < fn_800C5D10()) {
        Struct_800FD4DC* group = lbl_804E69C0->fn_profile()->unk2C0.unk0[index];
        for (int i = 0; i < group->unk38; i++) {
            Struct_80103BA8* tune = fn_tuneOf(lbl_804E69C0, group->unk4[i]->unk0);
            weight += tune->unk20;
        }
    }
    return weight;
}

// 0x8025A604
bool Struct_8025A154::fn_vt0C() {
    Struct_801F_Size barSize;
    unk2C.unkA0 = unk28->fn_vt58("TallyScreen", Struct_8009A2A8::fn_empty());
    if (unk2C.unkA0 == 0) {
        return false;
    }
    unk2C.unkA0->unk5C = 1;
    unk2C.unkA0->unk60 = 2;

    unk2C.unkA8 = static_cast<Struct_801F4F98*>(
        unk2C.unkA0->fn_801E155C("FullBackground", 1, -1));
    if (unk2C.unkA8 == 0) {
        return false;
    }
    unk2C.unkA8->fn_801F5CB0("tex_fe_blacksolid");
    unk2C.unkA8->fn_801F5DC8(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    unk2C.unkA8->unk68 = 4;
    unk2C.unkA8->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    Struct_801F_Size fullSize;
    fullSize.unk0 = 1.4f;
    fullSize.unk4 = 1.4f;
    unk2C.unkA8->fn_vt24(&fullSize);
    unk2C.unkA8->fn_801E8CDC(0.7f, 0.0f);
    unk2C.unkA8->unk6E = false;
    unk2C.unkA8->fn_vt10();
    unk2C.unkA8->fn_vt14(0.0f);

    unk2C.unkAC =
        static_cast<Struct_801F4F98*>(unk2C.unkA0->fn_801E155C("Background", 1, -1));
    if (unk2C.unkAC == 0) {
        return false;
    }
    unk2C.unkAC->fn_801F5CB0("tx8_hud_tallyboard");
    unk2C.unkAC->fn_801F5DC8(lbl_8038ED58[0], lbl_8038ED58[1], lbl_8038ED58[2], lbl_8038ED58[3],
                             0.0f, 3);
    unk2C.unkAC->unk68 = 3;
    unk2C.unkAC->fn_801E8F3C(0.5f, -0.05f, 0.0f, 3);
    Struct_801F_Size boardSize;
    boardSize.unk0 = 0.95f;
    boardSize.unk4 = 0.975f;
    unk2C.unkAC->fn_vt24(&boardSize);
    unk2C.unkAC->unk6E = false;
    unk2C.unkAC->fn_vt10();
    unk2C.unkAC->fn_vt14(0.0f);

    unk2C.unkBC = static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C("Title", 0, -1));
    unk2C.unkBC->fn_801F4774("sbtallytitle.fon");
    unk2C.unkBC->fn_vt54("999-400");
    unk2C.unkBC->fn_801EAACC(true, true);
    unk2C.unkBC->fn_setOffset(0.5f, 0.1f);
    unk2C.unkBC->unk68 = 3;
    unk2C.unkBC->unk6E = false;
    unk2C.unkBC->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk2C.unkBC->fn_vt10();
    unk2C.unkBC->fn_vt14(0.0f);
    unk2C.unkAC->fn_vt38(unk2C.unkBC);

    if (lbl_804E69C0->unkB10 == 0) {
        float sum = fn_goalSum();
        float weight = fn_goalWeight();
        float goal = 0.0f;
        if (weight > 1e-6f) {
            goal = sum / weight;
        }

        unk2C.unkB0 =
            static_cast<Struct_801F4F98*>(unk2C.unkA0->fn_801E155C("GoalBar", 1, -1));
        if (unk2C.unkB0 != 0) {
            int medal = lbl_804E69C0->unk8CC.unk80;
            unk2C.unkB0->fn_801F5CB0(lbl_803A0898[medal]);
            unk2C.unkB0->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            unk2C.unkB0->unk68 = 5;
            unk2C.unkB0->fn_801EAACC(true, true);
            float height = 0.9f * (unk2C.unkAC->unk40.unk4 - unk2C.unkBC->unk40.unk4);
            float bottom = height - 0.55f * height;
            unk2C.unkB0->fn_setOffset(0.5f, (1.0f - goal) * (height - bottom) + bottom);
            unk2C.unkB0->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            unk2C.unkB0->unk6E = false;
            unk2C.unkAC->fn_vt38(unk2C.unkB0);
            unk2C.unkB0->fn_vt10();
            unk2C.unkB0->fn_vt14(0.0f);
            unk2C.unkB0->fn_vt28(false);
            barSize = unk2C.unkB0->unk40;
            barSize.unk4 *= 0.25f;
            unk2C.unkB0->fn_vt24(&barSize);

            unk2C.unkB4 =
                static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C("RoleText", 0, -1));
            if (unk2C.unkB4 != 0) {
                unk2C.unkB4->fn_801F4774("sbtallytitle.fon");
                int role = lbl_804E69C0->fn_profile()->unk2D4;
                if (role < 0 || role > 7) {
                    role = 0;
                }
                unk2C.unkB4->fn_vt54(lbl_803A08A4[role]);
                unk2C.unkB4->fn_801EAACC(true, true);
                unk2C.unkB4->fn_setOffset(0.5f, 0.0f);
                unk2C.unkB4->unk68 = 7;
                unk2C.unkB4->unk6E = false;
                unk2C.unkB4->fn_801E8F3C(0.0f, -0.025f, 0.0f, 3);
                unk2C.unkB4->fn_vt10();
                unk2C.unkB4->fn_vt14(0.0f);
                unk2C.unkB4->fn_vt28(false);
                unk2C.unkB0->fn_vt38(unk2C.unkB4);
            }

            unk2C.unkB8 =
                static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C("RolePoints", 0, -1));
            if (unk2C.unkB8 != 0) {
                unk2C.unkB8->fn_801F4774("sbtallytitle.fon");
                unk2C.unkB8->fn_vt54(lbl_803A08C4[medal]);
                unk2C.unkB8->fn_801EAACC(true, true);
                unk2C.unkB8->fn_setOffset(0.5f, 0.0f);
                unk2C.unkB8->unk68 = 1;
                unk2C.unkB8->unk6E = false;
                unk2C.unkB8->fn_801E8F3C(0.0f, -0.025f, 0.0f, 3);
                unk2C.unkB8->fn_vt10();
                unk2C.unkB8->fn_vt14(0.0f);
                unk2C.unkB8->fn_vt28(false);
                unk2C.unkB0->fn_vt38(unk2C.unkB8);
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
        const char* character = player->unk0;
        if (player != 0) {
            Struct_801E8300* column = unk2C.unkA0->fn_801E155C(
                Struct_8009A2A8("parent_") + player->unk0, 4, -1);
            const Struct_801F_Size& board = unk2C.unkAC->unk40;
            const Struct_801F_Size& title = unk2C.unkBC->unk40;
            Struct_801F_Size columnSize;
            float height = 0.9f * (board.unk4 - title.unk4);
            columnSize.unk0 = 0.2175f * board.unk0;
            columnSize.unk4 = height;
            column->fn_vt24(&columnSize);
            column->fn_801EAACC(true, true);
            column->unk68 = 0;
            column->unk6E = false;
            column->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            column->fn_setOffset(0.2175f * i + 0.07f, 0.05f + title.unk4 / board.unk4);
            unk2C.unkAC->fn_vt38(column);

            Struct_801F377C* name = static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C(
                Struct_8009A2A8("name_") + player->unk0, 0, -1));
            Struct_80399968* info = fn_800C5C6C(fn_800C5C88(player->unk0));
            if (info != 0) {
                name->fn_vt54(info->unk40);
            }
            name->fn_801F4774("sbtallyname.fon");
            name->unk68 = 4;
            name->fn_801EAACC(true, true);
            name->unk6E = false;
            name->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            name->fn_setOffset(0.5f, 0.9f);
            column->fn_vt38(name);

            Struct_801F4F98* bar1 = static_cast<Struct_801F4F98*>(unk2C.unkA0->fn_801E155C(
                Struct_8009A2A8("progress_") + player->unk0, 1, -1));
            bar1->fn_801F5CB0("tx8_hud_tallystars");
            bar1->fn_801F5DC8(lbl_8038ED68[0], lbl_8038ED68[1], lbl_8038ED68[2], lbl_8038ED68[3],
                              0.0f, 3);
            Struct_801F_Size size1;
            bar1->unk9C = 0;
            size1.unk0 = 0.1375f;
            size1.unk4 = 0.0f;
            bar1->fn_vt24(&size1);
            bar1->unk68 = 5;
            bar1->fn_801EAACC(true, true);
            bar1->unk6E = false;
            bar1->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            bar1->fn_setOffset(0.5f, 0.84f);
            column->fn_vt38(bar1);

            Struct_801F4F98* bar2 = static_cast<Struct_801F4F98*>(unk2C.unkA0->fn_801E155C(
                Struct_8009A2A8("progress_") + player->unk0, 1, -1));
            bar2->fn_801F5CB0("tx8_hud_tally_game2");
            bar2->fn_801F5DC8(lbl_8038ED68[0], lbl_8038ED68[1], lbl_8038ED68[2], lbl_8038ED68[3],
                              0.0f, 3);
            Struct_801F_Size size2;
            bar2->unk9C = 0;
            size2.unk0 = 0.1375f;
            size2.unk4 = 0.0f;
            bar2->fn_vt24(&size2);
            bar2->unk68 = 5;
            bar2->fn_801EAACC(true, true);
            bar2->unk6E = false;
            bar2->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            bar2->fn_setOffset(0.5f, 0.0f);
            bar1->fn_vt38(bar2);

            Struct_801F4F98* bar3 = static_cast<Struct_801F4F98*>(unk2C.unkA0->fn_801E155C(
                Struct_8009A2A8("progress_") + player->unk0, 1, -1));
            bar3->fn_801F5CB0("tx8_hud_tally_game3");
            bar3->fn_801F5DC8(lbl_8038ED68[0], lbl_8038ED68[1], lbl_8038ED68[2], lbl_8038ED68[3],
                              0.0f, 3);
            Struct_801F_Size size3;
            bar3->unk9C = 0;
            size3.unk0 = 0.1375f;
            size3.unk4 = 0.0f;
            bar3->fn_vt24(&size3);
            bar3->unk68 = 5;
            bar3->fn_801EAACC(true, true);
            bar3->unk6E = false;
            bar3->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            bar3->fn_setOffset(0.5f, 0.0f);
            bar2->fn_vt38(bar3);

            Struct_801F377C* score = static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C(
                Struct_8009A2A8("score_") + player->unk0, 0, -1));
            score->fn_801F4774("sbtallytitle.fon");
            fn_setColor(score, 0xFF, 0xFF, 0, 0);
            score->fn_vt5C("0");
            score->unk68 = 5;
            score->fn_801EAACC(true, true);
            score->unk6E = false;
            score->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            score->fn_setOffset(0.5f, 0.0f);
            bar3->fn_vt38(score);

            Struct_801F4F98* head = static_cast<Struct_801F4F98*>(unk2C.unkA0->fn_801E155C(
                Struct_8009A2A8("head_") + player->unk0, 1, -1));
            head->fn_801F5CB0(fn_findHead(character));
            head->fn_801F5DC8(lbl_803A08D0[1][0], lbl_803A08D0[1][1], lbl_803A08D0[1][2],
                              lbl_803A08D0[1][3], 0.0f, 3);
            head->fn_801F61FC(96.0f, 96.0f);
            head->unk68 = 5;
            head->fn_801EAACC(true, true);
            head->unk6E = false;
            head->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
            head->fn_setOffset(0.5f, 0.3f);
            score->fn_vt38(head);

            unk2C.unk0[i].unk0 = column;
            unk2C.unk0[i].unkC[0] = bar1;
            unk2C.unk0[i].unkC[1] = bar2;
            unk2C.unk0[i].unkC[2] = bar3;
            unk2C.unk0[i].unk18 = name;
            unk2C.unk0[i].unk8 = score;
            unk2C.unk0[i].unk4 = head;
        }
    }

    unk2C.unkC0 =
        static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C("UnlockMessage", 0, -1));
    unk2C.unkC0->fn_801F4774("sbtallyscore.fon");
    unk2C.unkC0->fn_vt54("999-402");
    unk2C.unkC0->fn_801EAACC(true, true);
    unk2C.unkC0->fn_setOffset(0.5f, 0.5f);
    unk2C.unkC0->unk68 = 4;
    unk2C.unkC0->unk6E = false;
    unk2C.unkC0->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk2C.unkC0->fn_vt10();
    unk2C.unkC0->fn_vt14(0.0f);
    unk2C.unkAC->fn_vt38(unk2C.unkC0);

    unk2C.unkC4 =
        static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C("TallyTieMessage", 0, -1));
    unk2C.unkC4->fn_801F4774("sbtallyscore.fon");
    unk2C.unkC4->fn_vt54("999-399");
    unk2C.unkC4->fn_801EAACC(true, true);
    unk2C.unkC4->fn_setOffset(0.5f, 0.6f);
    unk2C.unkC4->unk68 = 4;
    unk2C.unkC4->unk6E = false;
    unk2C.unkC4->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk2C.unkC4->fn_801EA708();
    unk2C.unkC4->fn_vt10();
    unk2C.unkC4->fn_vt14(0.0f);
    unk2C.unkAC->fn_vt38(unk2C.unkC4);

    unk2C.unkA0->fn_vt18();
    unk2C.unkC0->fn_vt28(false);
    unk2C.unkC4->fn_vt28(false);
    fn_8025D30C();
    if (lbl_804E69C0->unkB10 == 1) {
        fn_8025E9E0();
    }
    if (lbl_804E69C0->unkB10 != 0) {
        fn_8025D948();
        fn_8025DF98();
    }
    return true;

}

// Part of the way from one value to another
static inline float fn_mix(float from, float to, float t) {
    return t * (to - from) + from;
}

// 0x8025BC54
bool Struct_8025A154::fn_8025BC54(float dt, float max, float a, float b, float c, int player,
                                  bool skip) {
    float two = a + b;
    float total = c + two;
    if (unk2C.unk0[player].unk24 < total && !skip) {
        unk2C.unk0[player].unk24 += dt * (max / 2.0f);
    }
    if (unk2C.unk0[player].unk24 > total || skip) {
        unk2C.unk0[player].unk24 = total;
    }
    Struct_8009A2A8 text;
    text.fn_8009B4D8("%d", (int)unk2C.unk0[player].unk24);
    unk2C.unk0[player].unk8->fn_vt5C(text);
    float height = 0.55f * unk2C.unk0[player].unk0->unk40.unk4;
    for (int i = 0; i < 3; i++) {
        float f = 0.0f;
        if (max > 1e-6f) {
            if (i == 0) {
                if (a > 1e-6f) {
                    if (unk2C.unk0[player].unk24 >= a) {
                        f = a / max;
                    } else {
                        f = unk2C.unk0[player].unk24 / max;
                    }
                }
            } else if (i == 1) {
                if (b > 1e-6f) {
                    if (unk2C.unk0[player].unk24 >= two) {
                        f = b / max;
                    } else if (unk2C.unk0[player].unk24 >= a) {
                        f = (unk2C.unk0[player].unk24 - a) / max;
                    }
                }
            } else if (c > 1e-6f) {
                if (unk2C.unk0[player].unk24 >= total) {
                    f = c / max;
                } else if (unk2C.unk0[player].unk24 >= two) {
                    f = (unk2C.unk0[player].unk24 - a - b) / max;
                }
            }
        }
        float green = fn_mix(lbl_8038ED68[3], lbl_8038ED68[1], f);
        Struct_801F_Size size;
        size.unk0 = 0.25f * height;
        size.unk4 = height * f;
        unk2C.unk0[player].unkC[i]->fn_vt24(&size);
        unk2C.unk0[player].unkC[i]->fn_801F5DC8(lbl_8038ED68[0], green, lbl_8038ED68[2],
                                                lbl_8038ED68[3], 0.0f, 3);
        unk2C.unk0[player].unkC[i]->fn_801E8CDC(f > 0.0f ? 1.0f : 0.0f, 0.0f);
    }
    if (unk2C.unk0[player].unk24 >= total) {
        if (!unk2C.unk0[player].unk1C) {
            unk2C.unk0[player].unk1C = true;
            int medal = unk2C.unk0[player].unk20;
            unk2C.unk0[player].unk4->fn_801F5DC8(lbl_803A08D0[medal][0], lbl_803A08D0[medal][1],
                                      lbl_803A08D0[medal][2], lbl_803A08D0[medal][3], 0.0f, 3);
            unk2C.unk0[player].unk4->fn_801E96B8(1.0f, 1.0f, 0.0f, 3);
            unk2C.unk0[player].unk4->fn_801E9DB4(0.8f, 1.4f, 0.2f, 0.0f);
            unk2C.unk0[player].unk4->fn_801E9F1C(1.0f);
        }
        return false;
    }
    return true;
}

// 0x8025C038
bool Struct_8025A154::fn_vt10(float dt) {
    unk24 -= dt;
    Struct_8002A6E8* level = unk10->fn_8006202C("Level");
    if (!level->unkC) {
        static_cast<Struct_80061BC0*>(level)->unk1C->unk64->fn_80048CC4(dt);
    }
    int i;
    if (unk18 == 0) {
        if (lbl_804E69E0->fn_800D57D8()) {
            return true;
        }
        unk175 = fn_802608C0();
        if (unk14C && lbl_804E69C0->unkB10 == 0) {
            fn_8025EDE0();
        } else if (unk14C && lbl_804E69C0->unkB10 == 1 && !unk175) {
            fn_8025C974(6);
        } else {
            fn_8025C974(1);
            unk24 = 1.0f;
            fn_8025F610();
            fn_80260378();
        }
    } else if (unk18 == 1) {
        float max = 0.0f;
        if (unk24 > max) {
            return true;
        }
        max = fn_findBest();
        for (i = 0; i < 4; i++) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
            if (pad != 0 && !unk21 && fn_pressed(pad, 0xD)) {
                unk21 = true;
                break;
            }
        }
        int done = 0;
        for (int j = 0; j < 4; j++) {
            Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(j);
            if (player != 0 &&
                !fn_8025BC54(dt, max, player->unkA4, 0.0f, 0.0f, j, unk21)) {
                done++;
            }
        }
        if (!unk20 && done == 4) {
            unk20 = true;
            unk21 = false;
            fn_802603F8(true, false);
            fn_802604EC();
        }
        if (unk20 && unk21) {
            fn_8025C974(2);
            unk24 = 0.0f;
            unk21 = false;
            unk20 = false;
        }
    } else if (unk18 == 2) {
        if (lbl_804E69C0->unkB10 == 2) {
            fn_8025EDE0();
            return true;
        }
        if (static_cast<Struct_800CB2A0*>(lbl_804E67C8)->unk21C) {
            fn_8025F064(static_cast<Struct_8017990C*>(unk10)->unk24);
            return true;
        }
        fn_8025C974(3);
        unk24 = 1.0f;
        unk21 = false;
        unk20 = false;
        fn_8025F90C();
        fn_80260378();
    } else if (unk18 == 3) {
        if (unk1C == 0) {
            if (unk24 > 0.0f) {
                return true;
            }
            if (lbl_804E69C0->unkB10 == 0) {
                unk1C = 1;
                unk24 = 1.5f;
            } else {
                unk1C = 2;
            }
        } else if (unk1C == 1 && unk24 < 0.0f) {
            unk1C = 2;
            if (unk2C.unkB4 != 0) {
                unk2C.unkB4->fn_801EA134(false);
            }
            if (unk2C.unkB8 != 0) {
                unk2C.unkB8->fn_801EA134(false);
            }
        }
        float max = fn_goalWeight();
        int old = lbl_804C30D8.unkC;
        lbl_804C30D8.unkC = -1;
        lbl_804C30D8.unk15 = true;
        if (lbl_804C30D8.fn_isDown(16)) {
            unk24 = 0.0f;
            unk21 = false;
            unk20 = false;
            if (unk2C.unkB4 != 0) {
                unk2C.unkB4->fn_801EA134(false);
            }
            if (unk2C.unkB8 != 0) {
                unk2C.unkB8->fn_801EA134(false);
            }
            fn_8025C974(0);
            lbl_804C30D8.unkC = old;
            return true;
        }
        if (lbl_804C30D8.fn_isDown(13)) {
            unk21 = true;
            if (unk2C.unkB4 != 0) {
                unk2C.unkB4->fn_801EA134(false);
            }
            if (unk2C.unkB8 != 0) {
                unk2C.unkB8->fn_801EA134(false);
            }
        }
        lbl_804C30D8.unkC = old;
        int done = 0;
        if (unk1C == 2 || unk21) {
            for (int i = 0; i < 4; i++) {
                Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
                if (player != 0) {
                    float a, b, c;
                    fn_8025A3EC(player, &a, &b, &c);
                    if (!fn_8025BC54(dt, max, a, b, c, i, unk21)) {
                        done++;
                    }
                }
            }
        }
        if (!unk20 && done == 4) {
            unk20 = true;
            unk21 = false;
            unk17C = false;
            if (lbl_804E69C0->unkB10 == 0) {
                Struct_8009A2A8 name;
                if (lbl_804E69C0->fn_80103BF0(&name) &&
                    lbl_804E69C0->fn_profile()->fn_801008CC() &&
                    lbl_804E69C0->fn_profile()->fn_800FFFEC() != -1) {
                    unk17C = true;
                }
            } else if (lbl_804E69C0->unkB10 == 1 && lbl_804E69C0->fn_profile()->fn_801008CC() &&
                       lbl_804E69C0->fn_profile()->fn_800FFFEC() != -1) {
                unk17C = true;
            }
            if (unk17C && unk2C.unkC4 != 0) {
                unk2C.unkC4->fn_setOffset(0.5f, 0.6f);
                unk2C.unkC4->fn_vt28(true);
                unk2C.unkC4->fn_801EA050(0.5f);
            }
            fn_802603F8(true, true);
        }
        if (unk20 && unk21) {
            unk24 = 0.0f;
            unk21 = false;
            unk20 = false;
            fn_8025EDE0();
            return true;
        }
    } else if (unk18 == 4) {
        fn_8025D060(dt);
    } else if (unk18 == 5) {
        fn_8025DE58(dt);
    } else if (unk18 == 6) {
        fn_8025E548(dt);
    } else if (unk18 == 7) {
        fn_8025D818(dt);
    }
    return true;
}

// 0x8025C974
void Struct_8025A154::fn_8025C974(int state) {
    switch (state) {
    case 4: {
        fn_802603F8(false, false);
        Struct_801F65A4* hud = unk28;
        hud->fn_vt70(unk108->unk18);
        hud->unkE0->fn_80261D30(0);
        unk108->fn_801E1FD8(0.0f, 0.0f);
        Struct_802991A4* save = fn_8025EDB8();
        if (save != 0) {
            fn_80299888(unk104);
            save->unkBA = true;
            unk144 = 1;
            fn_8025D5E0(true);
        }
        fn_800C89F4(static_cast<Struct_8017990C*>(unk10)->unk24);
        unk22 = true;
        unk10C = true;
        if (unk2C.unkC0 != 0) {
            unk2C.unkC0->fn_801EA134(false);
        }
        if (unk2C.unkC4 != 0) {
            unk2C.unkC4->fn_801EA134(false);
        }
        fn_8026061C();
        break;
    }
    case 5:
        unk28->unkE0->fn_80261D30(2);
        unk140 = true;
        if (unk2C.unkC0 != 0) {
            unk2C.unkC0->fn_801EA134(false);
        }
        if (unk2C.unkC4 != 0) {
            unk2C.unkC4->fn_801EA134(false);
        }
        break;
    case 7:
        unk28->unkE0->fn_80261D30(10);
        unk12C = true;
        if (unk2C.unkC0 != 0) {
            unk2C.unkC0->fn_801EA134(false);
        }
        if (unk2C.unkC4 != 0) {
            unk2C.unkC4->fn_801EA134(false);
        }
        break;
    case 6:
        unk160 = true;
        break;
    case 8: {
        Struct_8010BFDC* fade = lbl_804E6A20->unk4;
        RwRGBAReal black;
        black.red = 0.0f;
        black.green = 0.0f;
        black.blue = 0.0f;
        black.alpha = 1.0f;
        fn_8010CC1C(fade, 0.0f, &black, 0);
        break;
    }
    }
    switch (unk18) {
    case 4:
        unk28->fn_vt70(unk2C.unkA0->unk18);
        unk108->fn_vt14(false);
        break;
    case 7:
        unk28->fn_vt70(unk2C.unkA0->unk18);
        unk114->fn_vt14(false);
        unk28->unkEC = 0;
        unk110->fn_vt14(false);
        break;
    case 5:
        unk28->fn_vt70(unk2C.unkA0->unk18);
        unk134->fn_vt14(false);
        unk28->unkEC = 0;
        unk130->fn_vt14(false);
        if (unk138 != 0) {
            unk138->fn_vt28(false);
        }
        if (unk13C != 0) {
            unk13C->fn_vt28(false);
        }
        break;
    }
    unk18 = state;
}

// 0x8025CCD0
void Struct_8025A154::fn_8025CCD0() {
    if (lbl_804E69C0->unkB10 == 0) {
        if (lbl_804E69C0->unk38[lbl_804E69C0->unkB10].fn_80100908()) {
            int best = 0;
            int winner = 0;
            for (int i = 0; i < 4; i++) {
                Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
                if (player != 0) {
                    int score = (int)player->fn_800FF2D8();
                    if (score >= best) {
                        best = score;
                        winner = i;
                    }
                }
            }
            Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
            if (level != 0) {
                level->fn_800CCA24("talentscout", "hermit",
                                   lbl_804E69C0->fn_profile()->fn_player(winner)->unk0);
                if (lbl_804E69C0->unk8CC.unk80 == 0) {
                    lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(lbl_804E6014));
                    level->fn_800CCA24("bronze", "hermit",
                                       lbl_804E69C0->fn_profile()->fn_player(winner)->unk0);
                } else if (lbl_804E69C0->unk8CC.unk80 == 1) {
                    lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(lbl_804E6018));
                    level->fn_800CCA24("silver", "hermit",
                                       lbl_804E69C0->fn_profile()->fn_player(winner)->unk0);
                } else {
                    lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(lbl_804E601C));
                    level->fn_800CCA24("gold", "hermit",
                                       lbl_804E69C0->fn_profile()->fn_player(winner)->unk0);
                }
            }
        }
    }
}

// 0x8025D060
// Fades the save's screens over, then waits for the save to finish
void Struct_8025A154::fn_8025D060(float dt) {
    if (unk10C) {
        float alpha = unk108->unk50;
        unk104->fn_801E1FD8(alpha, 0.0f);
        if (alpha < 1.0f) {
            return;
        }
        unk10C = false;
    } else if (unk104->unk50 < 1.0f) {
        return;
    }
    if (unk22) {
        int state = fn_8025EDB8()->unkC0;
        if (state == 4) {
            unk22 = false;
            unk144 = 2;
            fn_8025D5E0(false);
            fn_8025EE04();
        }
        fn_8025D14C(dt);
    }
}

// The memory card
static inline Struct_800D1BE8* fn_getCard() { return lbl_804E69A0; }

// 0x8025D14C
void Struct_8025A154::fn_8025D14C(float dt) {
    Struct_800D1BE8* card = fn_getCard();
    if (card->fn_vt18()) {
        Struct_8026DB58* icon =
            static_cast<Struct_8026DB58*>(unk108->fn_801E1E7C(sSaveIcon));
        if (icon != 0 && icon->unkC8 < 2) {
            icon->fn_8026E588(2);
            icon->fn_vt28(true);
        }
    } else if (card->fn_vt20()) {
        unk16C += dt;
        fn_8025D74C(unk16C);
        unk170 = 0.0f;
    } else if (card->fn_vt1C()) {
        unk170 += dt;
        Struct_801E8300* icon = unk108->fn_801E1E7C(sSaveIcon);
        if (icon != 0) {
            if ((float)fmod(unk170, 0.8f) > 0.4f) {
                icon->fn_vt28(false);
            } else {
                icon->fn_vt28(true);
            }
        }
    }
}

// 0x8025D30C
bool Struct_8025A154::fn_8025D30C() {
    unk108 = unk28->fn_vt58(sSaveBackground, Struct_8009A2A8::fn_empty());
    unk108->unk5C = 1;
    unk108->unk60 = 0;
    ADD_GREEN_SCREEN(unk108, "ConfirmSaveBackground_%d")
    unk104 = unk28->fn_vt58(sSaveLayout, Struct_8009A2A8::fn_empty());
    unk104->unk1C = unk28;
    unk104->unk48 = 4;
    unk104->fn_vt18();
    return true;
}

// 0x8025D5E0
void Struct_8025A154::fn_8025D5E0(bool show) {
    Struct_801E1A2C* screen = unk108;
    if (unk169) {
        Struct_801E8300* icon = screen->fn_801E1E7C(sSaveIcon);
        if (icon != 0) {
            icon->fn_vt28(show);
        }
    } else if (show) {
        unk169 = true;
        Struct_8026DB58* icon =
            static_cast<Struct_8026DB58*>(screen->fn_801E155C(sSaveIcon, 8, -1));
        icon->unkB8 = 64.0f;
        icon->unkCC = 0.5f;
        icon->fn_8026E47C(true);
        icon->fn_8026E588(0);
        icon->fn_801F5CB0(sLoadAnim);
        icon->fn_801E8F3C(1.0f, 1.0f, 0.0f, 3);
        icon->fn_801F61FC(256.0f, 128.0f);
        icon->unk68 = 8;
        icon->unk6E = false;
        icon->unkE4 = 1;
    }
}

// 0x8025D74C
// Sets the save icon's frame for the time saving has taken
void Struct_8025A154::fn_8025D74C(float time) {
    Struct_801E1A2C* page = unk108;
    Struct_8026DB58* icon = static_cast<Struct_8026DB58*>(page->fn_801E1E7C(sSaveIcon));
    if (icon != 0) {
        int frame = (int)(time / 0.35f);
        if (frame >= 6) {
            frame = 2 + (frame - 6) % 4;
        }
        icon->fn_8026E588(frame);
        icon->fn_vt28(true);
    }
}

// 0x8025D818
void Struct_8025A154::fn_8025D818(float dt) {
    if (unk12C) {
        unk12C = false;
        unk28->fn_vt70(unk114->unk18);
        unk28->unkEC = unk110;
    } else {
        int old = lbl_804C30D8.unkC;
        lbl_804C30D8.unk15 = true;
        lbl_804C30D8.unkC = 0x1000000;
        if (lbl_804C30D8.fn_isDown(1)) {
            unk11C.unk0->fn_80263414(3);
        } else if (lbl_804C30D8.fn_isDown(0)) {
            unk11C.unk0->fn_80263414(2);
        } else if (lbl_804C30D8.fn_isDown(13)) {
            unk11C.unk0->fn_802634A8();
        }
        lbl_804C30D8.unkC = old;
    }
}

// 0x8025D948
bool Struct_8025A154::fn_8025D948() {
    unk114 = unk28->fn_vt58("PostGameMenuBackground", Struct_8009A2A8::fn_empty());
    ADD_GREEN_SCREEN(unk114, "PostGameMenuBackground_%d")
    unk110 = unk28->fn_vt58("PostGameMenuLayout", Struct_8009A2A8::fn_empty());
    if (unk110 == 0) {
        return false;
    }
    unk110->unk1C = unk28;
    unk110->unk48 = 4;
    unk11C.unk0 = static_cast<Struct_80262F40*>(unk110->fn_801E155C("PostGameMenuMenu", 7, -1));
    for (int i = 0; i < 3; i++) {
        Struct_8009A2A8 name;
        name.fn_8009B4D8("PGM_%d", i);
        Struct_801F377C* item =
            static_cast<Struct_801F377C*>(unk110->fn_801E155C(name, 0, -1));
        item->fn_801F4774(sMenuFont);
        if (lbl_804E69C0->unkB10 == 1) {
            item->fn_vt54(lbl_803A091C[i]);
        } else {
            item->fn_vt54(lbl_803A0910[i]);
        }
        item->unk68 = 4;
        unk11C.unk0->fn_8026309C(item);
        unk11C.unk0->fn_802634E8(item, Struct_8026350C(fn_8026377C, item));
        unk11C.unk0->fn_80263550(item, Struct_8026350C(fn_80263808, item));
        unk11C.unk4[i] = item;
    }
    fn_802609D4(unk11C.unk0, unk11C.unk4, 3);
    unk110->fn_vt18();
    unk11C.unk0->fn_802632EC();
    unk11C.unk0->fn_8026320C(unk11C.unk4[0]);
    unk11C.unk0->fn_802635B8(unk11C.unk4[0], Struct_8026350C(fn_8025F0A4, this));
    unk11C.unk0->fn_802635B8(unk11C.unk4[1], Struct_8026350C(fn_8025F0C8, this));
    unk11C.unk0->fn_802635B8(unk11C.unk4[2], Struct_8026350C(fn_8025F0EC, this));
    return true;
}

// 0x8025DE58
void Struct_8025A154::fn_8025DE58(float dt) {
    if (unk140) {
        unk140 = false;
        unk28->fn_vt70(unk134->unk18);
        unk28->unkEC = unk130;
        if (unk138 != 0) {
            unk138->fn_vt28(true);
        }
        if (unk13C != 0) {
            unk13C->fn_vt28(true);
        }
    } else {
        for (int i = 0; i < 4; i++) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
            if (pad != 0 && fn_pressed(pad, 0xD)) {
                unk174 = false;
                fn_8025EE04();
            }
        }
    }
}

// 0x8025DF98
bool Struct_8025A154::fn_8025DF98() {
    unk134 = unk28->fn_vt58("UnlockScreenBackground", Struct_8009A2A8::fn_empty());
    ADD_GREEN_SCREEN(unk134, "UnlockScreenBackground%d")
    unk130 = unk28->fn_vt58("UnlockScreenLayout", Struct_8009A2A8::fn_empty());
    if (unk130 == 0) {
        return false;
    }
    unk130->unk1C = unk28;
    unk130->unk48 = 4;

    unk138 = static_cast<Struct_801F377C*>(unk130->fn_801E155C("UnlockTitle", 0, -1));
    unk138->fn_801F4774("sbParagraph.fon");
    unk138->fn_vt54("999-406");
    unk138->unk68 = 4;
    unk138->unk6E = false;
    unk138->fn_801E8F3C(0.5f, 0.25f, 0.0f, 3);
    fn_setColor(unk138, 0xFF, 0xF2, 0, 0);
    unk138->unk94 = 4;
    unk138->fn_801E96B8(1.2f, 1.2f, 0.0f, 3);
    unk138->fn_vt10();
    unk138->fn_vt14(0.0f);
    unk138->fn_vt28(false);

    unk13C = static_cast<Struct_801F377C*>(unk130->fn_801E155C("UnlockText", 0, -1));
    unk13C->fn_801F4774("sbParagraph.fon");
    unk13C->fn_vt54("999-407");
    unk13C->unk68 = 4;
    unk13C->unk6E = false;
    unk13C->fn_801E8F3C(0.5f, 0.7f, 0.0f, 3);
    fn_setColor(unk13C, 0xFF, 0xF2, 0, 0);
    unk13C->unk94 = 4;
    unk13C->fn_801E96B8(1.2f, 1.2f, 0.0f, 3);
    unk13C->fn_vt10();
    unk13C->fn_vt14(0.0f);
    unk13C->fn_vt28(false);

    unk130->fn_vt18();
    return true;
}

// 0x8025E548
void Struct_8025A154::fn_8025E548(float dt) {
    if (unk160) {
        fn_8025FC20();
        unk160 = false;
        unk28->unkE0->fn_80261D30(3);
        int best = 0;
        Struct_8009A2A8 winner("");
        if (unk14C && !unk175) {
            unk150.fn_8009AE88();
            if (strcmp(unk150.fn_80069074(), "bob") == 0) {
                winner = "SpongeBob";
            } else if (strcmp(unk150.fn_80069074(), "squid") == 0) {
                winner = "Squidward";
            } else if (strcmp(unk150.fn_80069074(), "plank") == 0) {
                winner = "Plankton";
            } else if (strcmp(unk150.fn_80069074(), "pat") == 0) {
                winner = "Patrick";
            } else if (strcmp(unk150.fn_80069074(), "sandy") == 0) {
                winner = "Sandy";
            } else if (strcmp(unk150.fn_80069074(), "krabs") == 0) {
                winner = "Krabs";
            }
        } else {
            for (int i = 0; i < 4; i++) {
                Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
                if (player != 0) {
                    float a, b, c;
                    int score = (int)fn_8025A3EC(player, &a, &b, &c);
                    if (score >= best) {
                        winner = player->unk0;
                        best = score;
                    }
                }
            }
        }
        Struct_80399968* info = fn_800C5C6C(fn_800C5C88(winner.fn_80069074()));
        if (info != 0) {
            unk2C.unkCC->fn_vt54(info->unk40);
        }
        unk2C.unkCC->fn_801EA050(0.5f);
        unk2C.unkD0->fn_801EA050(0.5f);
        unk2C.unkC8->fn_801F5CB0(fn_findHead(winner.fn_80069074()));
        unk2C.unkC8->fn_801F5DC8(lbl_803A08D0[0][0], lbl_803A08D0[0][1], lbl_803A08D0[0][2],
                                 lbl_803A08D0[0][3], 0.0f, 3);
        unk2C.unkC8->fn_vt28(true);
        unk2C.unkC8->fn_801E9B18(1.0f, 1.3f, 0.4f, 0.0f);
        if (unk2C.unkD4 == 0) {
            unk2C.unkD4 = lbl_804E69E0->fn_800D54CC(sConfetti);
        }
        if (unk2C.unkD4 != 0) {
            unk2C.unkD4->fn_800D4BE0();
        }
        unk15C = winner.fn_80069074();
        fn_802604EC();
    } else {
        for (int i = 0; i < 4; i++) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
            if (pad != 0 && fn_pressed(pad, 0xD)) {
                if (unk2C.unkD4 != 0) {
                    fn_800D4C4C(unk2C.unkD4);
                    unk2C.unkD4 = 0;
                }
                fn_8025C974(7);
                return;
            }
        }
    }
}

// 0x8025E9E0
bool Struct_8025A154::fn_8025E9E0() {
    unk2C.unkCC =
        static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C("WinnerName", 0, -1));
    unk2C.unkCC->fn_801F4774("sbtallytitle.fon");
    unk2C.unkCC->fn_801EAACC(true, true);
    unk2C.unkCC->fn_setOffset(0.5f, 0.2f);
    unk2C.unkCC->unk68 = 3;
    unk2C.unkCC->unk6E = false;
    unk2C.unkCC->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk2C.unkCC->fn_vt10();
    unk2C.unkCC->fn_vt14(0.0f);
    unk2C.unkAC->fn_vt38(unk2C.unkCC);
    unk2C.unkCC->fn_vt28(false);

    unk2C.unkD0 =
        static_cast<Struct_801F377C*>(unk2C.unkA0->fn_801E155C("WinsTournText", 0, -1));
    unk2C.unkD0->fn_801F4774("sbtallytitle.fon");
    unk2C.unkD0->fn_vt54("999-405");
    unk2C.unkD0->fn_801EAACC(true, true);
    unk2C.unkD0->fn_setOffset(0.5f, 0.3f);
    unk2C.unkD0->unk68 = 3;
    unk2C.unkD0->unk6E = false;
    unk2C.unkD0->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk2C.unkD0->fn_vt10();
    unk2C.unkD0->fn_vt14(0.0f);
    unk2C.unkAC->fn_vt38(unk2C.unkD0);
    unk2C.unkD0->fn_vt28(false);

    unk2C.unkC8 =
        static_cast<Struct_801F4F98*>(unk2C.unkA0->fn_801E155C("WinnerHead", 1, -1));
    unk2C.unkC8->fn_801F5CB0(lbl_804C3200[0].unk4);
    unk2C.unkC8->fn_801F5DC8(lbl_803A08D0[0][0], lbl_803A08D0[0][1], lbl_803A08D0[0][2],
                             lbl_803A08D0[0][3], 0.0f, 3);
    unk2C.unkC8->fn_801F61FC(96.0f, 96.0f);
    unk2C.unkC8->unk68 = 4;
    unk2C.unkC8->fn_801EAACC(true, true);
    unk2C.unkC8->unk6E = false;
    unk2C.unkC8->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk2C.unkC8->fn_setOffset(0.5f, 0.6f);
    unk2C.unkC8->fn_vt10();
    unk2C.unkC8->fn_vt14(0.0f);
    unk2C.unkAC->fn_vt38(unk2C.unkC8);
    unk2C.unkC8->fn_vt28(false);
    return true;
}

// 0x8025EDB8
Struct_802991A4* Struct_8025A154::fn_8025EDB8() const {
    return static_cast<Struct_802991A4*>(unk10->fn_8006202C(lbl_804E5A88));
}

// 0x8025EDE0
void Struct_8025A154::fn_8025EDE0() {
    fn_8025C974(4);
}

// 0x8025EE04
void Struct_8025A154::fn_8025EE04() {
    int profile = fn_getMode(lbl_804E69C0);
    if (unk174 && profile != 0) {
        fn_8025C974(5);
        return;
    }
    switch (profile) {
    case 0:
        if (unk14C) {
            lbl_804E69B8 = fn_limit(4);
            fn_8025F064(0);
        } else if (unk168) {
            Struct_8009A2A8 name;
            if (lbl_804E69C0->fn_80103BF0(&name)) {
                int game = lbl_804E69C0->fn_profile()->fn_800FFFEC();
                if (game == -1) {
                    lbl_804E69B8 = fn_limit(4);
                    fn_8025F064(0);
                } else {
                    fn_8025F064(game);
                }
            } else {
                lbl_804E69B8 = fn_limit(1);
                fn_8025F064(0);
            }
        } else {
            fn_8025F024();
        }
        break;
    case 1:
        if (unk14C && !unk175) {
            fn_8025C974(6);
        } else if (unk168) {
            int game = lbl_804E69C0->fn_profile()->fn_800FFFEC();
            if (game == -1) {
                fn_8025C974(6);
            } else {
                fn_8025F064(game);
            }
        } else {
            fn_8025F024();
        }
        break;
    default:
        fn_8025C974(7);
        break;
    }
}

// 0x8025F024
void Struct_8025A154::fn_8025F024() {
    fn_800DAB80(unk164);
    fn_800C8668();
    fn_8025C974(8);
}

// 0x8025F064
void Struct_8025A154::fn_8025F064(int screen) {
    fn_800DAB80(screen);
    fn_800C8668();
    fn_8025C974(8);
}

// 0x8025F0A4
void Struct_8025A154::fn_8025F0A4(void* data) {
    static_cast<Struct_8025A154*>(data)->fn_8025F110(0);
}

// 0x8025F0C8
void Struct_8025A154::fn_8025F0C8(void* data) {
    static_cast<Struct_8025A154*>(data)->fn_8025F110(1);
}

// 0x8025F0EC
void Struct_8025A154::fn_8025F0EC(void* data) {
    static_cast<Struct_8025A154*>(data)->fn_8025F110(2);
}

// Picks a game of the profile's group (no earlier than the first one)
static inline void fn_setGame(Struct_800FFF6C* profile, int game) {
    profile->unk2D0 = lbl_804E6010 > game ? lbl_804E6010 : game;
}

// 0x8025F110
// The menu after the game: plays again, starts over or leaves
void Struct_8025A154::fn_8025F110(int choice) {
    switch (choice) {
    case 0: {
        Struct_8017990C* game = static_cast<Struct_8017990C*>(unk10);
        if (lbl_804E69C0->unkB10 == 2) {
            fn_800DAB80(game->unk24);
            fn_800C8668();
            fn_8025C974(8);
        } else {
            lbl_804E69BC = false;
            for (int i = 0; i < 4; i++) {
                fn_clearScores(lbl_804E69C0->fn_profile()->fn_player(i));
            }
            fn_setGame(lbl_804E69C0->fn_profile(), 0);
            fn_800DAB80(lbl_804E69C0->fn_profile()->fn_80100368(0));
            fn_800C8668();
            fn_8025C974(8);
        }
        break;
    }
    case 1:
        for (int i = 0; i < 4; i++) {
            fn_clearScores(lbl_804E69C0->fn_profile()->fn_player(i));
        }
        lbl_804E69C0->fn_profile()->fn_8010057C();
        lbl_804E69B8 = fn_limit(1);
        fn_800DAB80(0);
        fn_800C8668();
        fn_8025C974(8);
        break;
    case 2:
        if (lbl_804E69C0->unkB10 == 0) {
            lbl_804E69B8 = fn_limit(0);
        } else {
            lbl_804E69B8 = fn_limit(7);
        }
        fn_800DAB80(0);
        fn_800C8668();
        fn_8025C974(8);
        break;
    }
}

// 0x8025F610
void Struct_8025A154::fn_8025F610() {
    unk24 = 0.0f;
    unk21 = false;
    unk20 = false;
    if (unk2C.unkB0 != 0) {
        unk2C.unkB0->fn_vt28(false);
    }
    if (unk2C.unkB4 != 0) {
        unk2C.unkB4->fn_vt28(false);
    }
    if (unk2C.unkB8 != 0) {
        unk2C.unkB8->fn_vt28(false);
    }
    if (unk2C.unkC0 != 0 && unk154 >= 0) {
        unk2C.unkC0->fn_vt28(true);
        unk2C.unkC0->fn_801EA050(0.5f);
        if (unk154 == 0) {
            unk2C.unkC0->fn_vt54("999-403");
        } else if (unk154 == 1) {
            unk2C.unkC0->fn_vt54("999-402");
        }
    }
    if (unk2C.unkC4 != 0) {
        unk2C.unkC4->fn_801EA134(false);
    }
    for (int i = 0; i < 4; i++) {
        const Struct_801F_Size& full = unk2C.unk0[i].unkC[0]->unk40;
        unk2C.unk0[i].unkC[0]->fn_801F5CB0("tx8_hud_tallystars");
        unk2C.unk0[i].unkC[1]->fn_vt28(false);
        unk2C.unk0[i].unkC[2]->fn_vt28(false);
        Struct_801F_Size size;
        size.unk0 = full.unk0;
        size.unk4 = 0.0f;
        unk2C.unk0[i].unkC[0]->fn_vt24(&size);
        unk2C.unk0[i].unk24 = 0.0f;
        unk2C.unk0[i].unkC[0]->fn_801E8CDC(0.0f, 0.0f);
        unk2C.unk0[i].unk8->fn_vt5C("0");
        unk2C.unk0[i].unk4->fn_801F5DC8(lbl_803A08D0[1][0], lbl_803A08D0[1][1],
                                        lbl_803A08D0[1][2], lbl_803A08D0[1][3], 0.0f, 3);
        unk2C.unk0[i].unk4->fn_801E9F1C(0.0f);
        unk2C.unk0[i].unk1C = false;
        unk2C.unk0[i].unk20 = 1;
    }
    fn_8025FF04(true);
    unk2C.unkBC->fn_vt54("999-400");
    fn_801F66E8()->unkE0->fn_80261D30(3);
}

// 0x8025F90C
void Struct_8025A154::fn_8025F90C() {
    unk24 = 0.0f;
    unk21 = false;
    unk20 = false;
    if (unk2C.unkC0 != 0) {
        unk2C.unkC0->fn_801EA134(false);
    }
    if (unk2C.unkC4 != 0) {
        unk2C.unkC4->fn_801EA134(false);
    }
    for (int i = 0; i < 4; i++) {
        Struct_801F_Size size = unk2C.unk0[i].unkC[0]->unk40;
        unk2C.unk0[i].unkC[0]->fn_801F5CB0("tx8_hud_tally_game1");
        unk2C.unk0[i].unkC[1]->fn_vt28(true);
        unk2C.unk0[i].unkC[2]->fn_vt28(true);
        size.unk4 = 0.0f;
        unk2C.unk0[i].unkC[0]->fn_vt24(&size);
        unk2C.unk0[i].unkC[1]->fn_vt24(&size);
        unk2C.unk0[i].unkC[2]->fn_vt24(&size);
        unk2C.unk0[i].unk24 = 0.0f;
        unk2C.unk0[i].unkC[0]->fn_801E8CDC(0.0f, 0.0f);
        unk2C.unk0[i].unkC[1]->fn_801E8CDC(0.0f, 0.0f);
        unk2C.unk0[i].unkC[2]->fn_801E8CDC(0.0f, 0.0f);
        unk2C.unk0[i].unk8->fn_vt5C("0");
        unk2C.unk0[i].unk4->fn_801F5DC8(lbl_803A08D0[1][0], lbl_803A08D0[1][1],
                                        lbl_803A08D0[1][2], lbl_803A08D0[1][3], 0.0f, 3);
        unk2C.unk0[i].unk4->fn_801E9F1C(0.0f);
        unk2C.unk0[i].unk1C = false;
        unk2C.unk0[i].unk20 = 1;
    }
    fn_8025FF04(false);
    if (lbl_804E69C0->unkB10 == 0) {
        if (unk2C.unkB0 != 0) {
            unk2C.unkB0->fn_vt28(true);
        }
        if (unk2C.unkB4 != 0) {
            unk2C.unkB4->fn_vt28(true);
            unk2C.unkB4->fn_801EA050(0.25f);
        }
        if (unk2C.unkB8 != 0) {
            unk2C.unkB8->fn_vt28(true);
            unk2C.unkB8->fn_801EA050(0.25f);
        }
        unk2C.unkBC->fn_vt54("999-401");
    } else {
        unk2C.unkBC->fn_vt54("999-404");
    }
    unk1C = 0;
    fn_801F66E8()->unkE0->fn_80261D30(8);
}

// 0x8025FC20
void Struct_8025A154::fn_8025FC20() {
    unk24 = 0.0f;
    unk21 = false;
    unk20 = false;
    if (unk2C.unkC0 != 0) {
        unk2C.unkC0->fn_801EA134(false);
    }
    if (unk2C.unkC4 != 0) {
        unk2C.unkC4->fn_801EA134(false);
    }
    for (int i = 0; i < 4; i++) {
        unk2C.unk0[i].unkC[0]->fn_vt28(false);
        unk2C.unk0[i].unkC[1]->fn_vt28(false);
        unk2C.unk0[i].unkC[2]->fn_vt28(false);
        unk2C.unk0[i].unk8->fn_vt28(false);
        unk2C.unk0[i].unk4->fn_vt28(false);
        unk2C.unk0[i].unk18->fn_vt28(false);
    }
    unk2C.unkBC->fn_vt28(false);
    fn_801F66E8()->unkE0->fn_80261D30(3);
}

// 0x8025FD64
bool Struct_8025A154::fn_vt18() {
    if (unk148 != 0) {
        fn_802603F8(false, false);
    }
    if (unk2C.unkD4 != 0) {
        fn_800D4C4C(unk2C.unkD4);
        unk2C.unkD4 = 0;
    }
    lbl_804C30D8.unk16 = false;
    return true;
}

// 0x8025FDD0
void Struct_8025A154::fn_8025FDD0() {
    Struct_801E1A2C* shown = unk28->unk54;
    if (shown != 0) {
        unk2C.unkA4 = shown->unk18;
    } else {
        unk2C.unkA4 = "";
    }
    if (unk2C.unkA0 != 0) {
        unk28->fn_vt70(unk2C.unkA0->unk18);
    }
    fn_8025F610();
    lbl_804C30D8.unk16 = true;
}

// 0x8025FE68
void Struct_8025A154::fn_8025FE68() {
    lbl_804C30D8.unk16 = false;
    if (unk2C.unkA4.fn_size() == 0) {
        if (unk2C.unkA0 != 0) {
            unk2C.unkA0->fn_801E1FD8(0.0f, 0.25f);
        }
    } else {
        unk28->fn_vt70(unk2C.unkA4);
    }
    fn_801F66E8()->unkE0->fn_80261D30(0);
}

// 0x8025FEEC
void Struct_8025A154::fn_8025FEEC(int kind) {
    if (kind != 0 && kind != 1) {
        return;
    }
    unk154 = kind;
}

// 0x8025FF04
void Struct_8025A154::fn_8025FF04(bool current) {
    Struct_80009A94<int> players;
    Struct_80009A94<int> scores;
    for (int i = 0; i < 4; i++) {
        int score = 0;
        Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
        if (player != 0) {
            if (current) {
                score = (int)player->unkA4;
            } else {
                float a, b, c;
                score = (int)fn_8025A3EC(player, &a, &b, &c);
            }
        }
        if (i == 0) {
            scores.fn_80009A94(score);
            players.fn_80009A94(i);
        } else {
            bool inserted = false;
            for (int j = 0; j < i; j++) {
                if (score > scores[j]) {
                    scores.fn_insert(j, score);
                    players.fn_insert(j, i);
                    inserted = true;
                    break;
                }
            }
            if (!inserted) {
                scores.fn_80009A94(score);
                players.fn_80009A94(i);
            }
        }
    }
    int medal = 0;
    for (int i = 0; i < 4; i++) {
        unk2C.unk0[players[i]].unk20 = medal;
        if (i < 3) {
            if (scores[i] > scores[i + 1]) {
                medal++;
            }
        } else if (medal != 0) {
            unk2C.unk0[players[i]].unk20 = 3;
            for (int j = i - 1; scores[j] == scores[i]; j--) {
                unk2C.unk0[players[j]].unk20 = 3;
            }
        }
    }
    players.fn_clear();
    scores.fn_clear();
}

// 0x80260378
void Struct_8025A154::fn_80260378() {
    if (unk148 == 0) {
        Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
        if (level != 0) {
            level->fn_800CBBDC(0.0f);
            unk148 = level->fn_800CBA54(0.0f, "tally_roll", false, false);
            unk180 = -1;
        }
    }
}

// 0x802603F8
void Struct_8025A154::fn_802603F8(bool sting, bool end) {
    if (unk148 != 0) {
        if (lbl_804E67C8 != 0) {
            static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CBBDC(0.0f);
        }
        unk148 = 0;
        unk180 = -1;
    }
    if (sting) {
        Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
        if (level != 0) {
            if (end) {
                if (unk17C) {
                    level->fn_800CBA54(0.0f, "tally_tie", false, false);
                } else {
                    level->fn_800CBA54(0.0f, "tally_sting2", false, false);
                }
            } else {
                level->fn_800CBA54(0.0f, "tally_sting1", false, false);
            }
        }
    }
}

// 0x802604EC
void Struct_8025A154::fn_802604EC() {
    if (unk158) {
        Struct_800489D8* sounds = lbl_804E67C8->unk64;
        if (sounds != 0) {
            Struct_8004C728 names;
            for (int i = 13; i < 16; i++) {
                Struct_8009A2A8 name;
                name.fn_8009B4D8("VO_%s_Gen_0%d", unk15C.fn_80069074(), i);
                names.fn_add(name);
            }
            Struct_80026CAC nowhere;
            sounds->fn_80049830(names, 1, 2.0f, &nowhere);
        }
    }
}

// The group's i'th game (0 if there's none)
static inline Struct_800FD4DC_Game* fn_gameAt(const Struct_800FD4DC* group, unsigned int i) {
    return i < group->unk38 ? group->unk4.unk0[i] : 0;
}

// 0x8026061C
void Struct_8025A154::fn_8026061C() {
    const Struct_80102F18* profiles = lbl_804E69C0;
    int mode = profiles->unkB10;
    if (mode == 0) {
        if (!unk14C) {
            if (lbl_804E69C0->unk38[mode].fn_801008CC() || lbl_804E69C0->unkB14) {
                unk168 = true;
                lbl_804E69C0->unkB14 = true;
                Struct_8009A2A8 name;
                if (lbl_804E69C0->fn_80103BF0(&name)) {
                    Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
                    if (profile->unk2D4 < profile->unk2D8 - 1) {
                        Struct_800FD4DC* group = profile->fn_groupAt(profile->unk2D4 + 1);
                        if (group != 0) {
                            int count = group->unk38;
                            for (int i = 0; i < count; i++) {
                                Struct_800FD4DC_Game* game =
                                    fn_gameAt(group, i);
                                if (game != 0) {
                                    lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(game->unk0));
                                }
                            }
                        }
                    }
                    if (lbl_804E69C0->fn_profile()->fn_800FFFEC() == -1) {
                        lbl_804E69C0->unkB14 = false;
                        Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
                        if (level != 0) {
                            level->fn_800CC930(name.fn_80069074());
                            level->fn_800CCA24("talentscout", "winner", name.fn_80069074());
                            fn_8025CCD0();
                        }
                    }
                }
            } else {
                unk164 = lbl_804E69C0->fn_profile()->fn_80100AC4();
            }
        } else {
            lbl_804E69C0->unkB14 = false;
            fn_8025CCD0();
        }
    } else if (mode == 1 && (!unk14C || (unk14C && unk175))) {
        if (lbl_804E69C0->fn_profile()->fn_801008CC()) {
            unk168 = true;
            lbl_804E69BC = true;
        } else {
            unk164 = lbl_804E69C0->fn_profile()->fn_80100AC4();
        }
    }
    fn_800C8668();
}

// 0x802608C0
// Whether the mini-game is one of the group being played
bool Struct_8025A154::fn_802608C0() {
    bool found = false;
    if (unk10 != 0) {
        Struct_80397438* game = fn_800C5BDC(static_cast<Struct_8017990C*>(unk10)->unk24);
        if (game != 0) {
            found = lbl_804E69C0->fn_80103EB0(game->unk0);
        }
    }
    return found;
}

Struct_804C3200 lbl_804C3200[6] = {
    Struct_804C3200("Krabs", "tx8_fe_tallykrabs"),
    Struct_804C3200("Patrick", "tx8_fe_tallypatrick"),
    Struct_804C3200("Plankton", "tx8_fe_tallyplankton"),
    Struct_804C3200("Sandy", "tx8_fe_tallysandy"),
    Struct_804C3200("SpongeBob", "tx8_fe_tallyspongebob"),
    Struct_804C3200("Squidward", "tx8_fe_tallysquidward"),
};
