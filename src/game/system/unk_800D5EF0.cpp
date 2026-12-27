// The file name is made up (the original's isn't known).
// The scripts' functions for the game's own state (the SB functions): the pads (which are
// connected, which buttons are down, the rumble), the sound settings, the profiles and the groups
// of games, what has been unlocked and the medals won, which screen is up, the front end's entry
// point, the codes that can be entered and the interface sounds. The names are made up.
#include "game/system/unk_800D5EF0.h"
#include "game/system/unk_800C5388.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DAB78.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800D1A88.h"
#include "game/system/unk_800D3630.h"
#include "game/ui/unk_800D4A20.h"
#include "game/menus/unk_8025A154.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/menus/unk_8026FD28.h"
#include "game/menus/unk_80293A48.h"
#include "game/menus/unk_80298B14.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800FD4DC.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/files/unk_80097604.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <string.h>
#include "engine/objects/parts/unk_800446B4.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "gmCallScript.h"

// Defined elsewhere

// Which screen is up (the slot of it), and the menu the game's commands go to
extern Struct_800D1BE8* lbl_804E69A0;

// The pad mask the scripts read the pads with
int lbl_804E69E8;

// The lowest game index the scripts can set
#pragma explicit_zero_data on
int lbl_804E57F0 = 0;
#pragma explicit_zero_data off

// The ids of the mini-games the codes unlock
static const char* lbl_804E57F4 = "mg_0003";
static const char* lbl_804E57F8 = "mg_0097";
static const char* lbl_804E57FC = "mg_0008";
static const char* lbl_804E5800 = "mg_0046";

// The front end's entry point's lowest and highest, and the lowest and highest medal a game can be
// played for
#pragma explicit_zero_data on
int lbl_804E5804 = 0;
int lbl_804E5808 = 10;
int lbl_804E580C = 0;
int lbl_804E5810 = 3;
#pragma explicit_zero_data off

// x kept between lo and hi
static inline int fn_limit(const int& x, const int& lo, const int& hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// The screen being shown (the game's if it's the first, a menu's otherwise)
static inline Struct_800D3630* fn_screen() {
    return reinterpret_cast<Struct_800D3630*>(fn_800213F0(lbl_804E674C));
}

// The level being played
static inline Struct_800CB2A0* fn_level() {
    return static_cast<Struct_800CB2A0*>(lbl_804E67C8);
}

// The pad the scripts name by its number (0 if it isn't connected)
static inline Struct_80029550* fn_pad(int i, unsigned int mask) {
    return lbl_804E675C->fn_vt0C(i, mask);
}

extern void (*lbl_804E6808)(gmMachine*);

// The libraries of scripts' functions other units register (unk_800B608C.cpp, unk_800B852C,
// unk_800C2C64, unk_800B962C, unk_800BA4D4, unk_801E5EB4, unk_802B5620)
void fn_800B7194(gmMachine* a_machine);

void fn_800B9310(gmMachine* a_machine);

void fn_800C4834(gmMachine* a_machine);

void fn_800BA2F0(gmMachine* a_machine);

void fn_800BCC20(gmMachine* a_machine);

void fn_801E8214(gmMachine* a_machine);

void fn_802B5ECC(gmMachine* a_machine);

// 0x800D5EF0
// Sets the pad mask the scripts' functions read with
bool fn_800D5EF0() {
    lbl_804E69E8 = 4;
    return true;
}

// 0x800D5F00
// Counts the pads that are connected
int fn_800D5F00(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int connected = 0;
    for (int i = 0; i < 4; i++) {
        if (fn_pad(i, -1) != 0) {
            connected++;
        }
    }
    a_thread->PushInt(connected);
    return GM_OK;
}

// 0x800D5FBC
// Whether the pad with the given number is connected
int fn_800D5FBC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    if (i < 0 || i > 3) {
        return GM_EXCEPTION;
    }
    if (fn_pad(i, -1) != 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// The button of a pad the scripts name by its four letters (-1 if there's no such button)
static int fn_buttonByName(const char* name) {
    switch (*reinterpret_cast<const int*>(name)) {
    case 'D_UP':
        return 0;
    case 'D_DN':
        return 1;
    case 'D_LT':
        return 2;
    case 'D_RT':
        return 3;
    case 'B_FA':
        return 4;
    case 'B_FB':
        return 5;
    case 'B_FC':
        return 6;
    case 'B_FD':
        return 7;
    case 'B_ST':
        return 10;
    }
    return -1;
}

// 0x800D60C4
// Whether a button of a pad is down (the button is named, the pad is the second parameter)
int fn_800D60C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int padIndex = a_thread->ParamInt(1, 0);
    int button = fn_buttonByName(name);
    if (button < 0) {
        return GM_EXCEPTION;
    }
    Struct_80029550* pad = fn_pad(padIndex, lbl_804E69E8);
    unsigned int down;
    if (pad != 0) {
        unsigned int b = pad->unkC != 0 ? pad->unkC[button & 0xFF] : (button & 0xFF);
        down = pad->unk18 & (1 << b);
    } else {
        down = 0;
    }
    a_thread->PushInt(down);
    return GM_OK;
}

// Whether select is pressed on the menus' navigation (it's only read while the menus are up)
static inline bool fn_selectPressed() {
    return lbl_804C30D8.fn_isDown(13);
}

// 0x800D62CC
// Whether the select button is pressed on the menus' navigation
int fn_800D62CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_selectPressed()) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D637C
// Whether the pad's stick is pushed in a direction (first parameter 1 for right, 0 for left)
int fn_800D637C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(direction, 0);
    GM_CHECK_INT_PARAM(padIndex, 1);
    Struct_80029550* pad = fn_pad(padIndex, lbl_804E69E8);
    if (pad != 0) {
        float move = (float)pad->fn_80029FFC(0) / 127.0f;
        if (direction == 1 && move > 0.0f) {
            a_thread->PushInt(1);
        } else if (direction == 0 && move < 0.0f) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    }
    return GM_OK;
}

// 0x800D6518
// Starts a rumble on a pad's motor: a curve by name, or the strength to start at and end at
int fn_800D6518(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(motor, 0);
    if (a_thread->ParamType(1) == GM_STRING) {
        GM_CHECK_STRING_PARAM(name, 1);
        int padIndex = a_thread->ParamInt(2, 0);
        Struct_80029550* pad = fn_pad(padIndex, -1);
        if (pad != 0) {
            Struct_8002A578* curve = static_cast<Struct_8002A578*>(fn_80097834(name));
            if (curve != 0) {
                pad->fn_80029F74(curve, motor);
            } else {
                return GM_EXCEPTION;
            }
        }
    } else {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_FLOAT_PARAM(from, 1);
        GM_CHECK_FLOAT_PARAM(to, 2);
        int padIndex = a_thread->ParamInt(3, 0);
        Struct_80029550* pad = fn_pad(padIndex, lbl_804E69E8);
        if (pad != 0) {
            pad->fn_80029F74(0, motor);
            pad->unk40[motor & 0xFF] = from;
            pad->unk48[motor & 0xFF] = to;
        }
    }
    return GM_OK;
}

// 0x800D6750
// Starts a pad playing back a recording by name
int fn_800D6750(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int padIndex = a_thread->ParamInt(1, 0);
    Struct_80029550* pad = fn_pad(padIndex, -1);
    if (pad != 0 && pad->fn_80029BEC(name)) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D684C
// Runs a command on a pad's playback (and says whether it worked)
int fn_800D684C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(command, 0);
    int padIndex = a_thread->ParamInt(1, 0);
    Struct_80029550* pad = fn_pad(padIndex, -1);
    if (pad != 0) {
        if (pad->fn_80029E10(command)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    }
    return GM_OK;
}

// 0x800D697C
// The music volume
int fn_800D697C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushFloat(lbl_804E69C0->unk24.unk0);
    return GM_OK;
}

// 0x800D69D0
// Sets the music volume
int fn_800D69D0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(volume, 0);
    lbl_804E69C0->unk24.unk0 = volume;
    return GM_OK;
}

// 0x800D6A5C
// The sound effects' volume
int fn_800D6A5C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushFloat(lbl_804E69C0->unk24.unk4);
    return GM_OK;
}

// 0x800D6AB0
// Sets the sound effects' volume
int fn_800D6AB0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(volume, 0);
    lbl_804E69C0->unk24.unk4 = volume;
    return GM_OK;
}

// 0x800D6B3C
// Whether the sound is in stereo
int fn_800D6B3C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->unk24.unk8);
    return GM_OK;
}

// 0x800D6B90
// Sets whether the sound is in stereo
int fn_800D6B90(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(stereo, 0);
    lbl_804E69C0->unk24.unk8 = stereo >= 1;
    return GM_OK;
}

// 0x800D6BF0
// Whether a pad's rumble is turned on
int fn_800D6BF0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    a_thread->PushInt(lbl_804E69C0->unk24.unk9[i]);
    return GM_OK;
}

// 0x800D6C6C
// Turns a pad's rumble on or off
int fn_800D6C6C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(i, 0);
    GM_CHECK_INT_PARAM(on, 1);
    lbl_804E69C0->unk24.unk9[i] = on >= 1;
    return GM_OK;
}

// 0x800D6CE8
// Sets which profile is being played
int fn_800D6CE8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(type, 0);
    lbl_804E69C0->unkB10 = type;
    return GM_OK;
}

// 0x800D6D34
// Which profile is being played
int fn_800D6D34(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->unkB10);
    return GM_OK;
}

// 0x800D6D88
// Picks the next game of the profile, and gives its number
int fn_800D6D88(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->fn_profile()->fn_80100AC4());
    return GM_OK;
}

// Sets the last game played in a profile (never before the first)
static inline void fn_setLastGame(Struct_800FFF6C* profile, int game) {
    profile->unk2D0 = lbl_804E57F0 > game ? lbl_804E57F0 : game;
}

// 0x800D6E10
// Sets the last game played (never before the first)
int fn_800D6E10(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(game, 0);
    fn_setLastGame(lbl_804E69C0->fn_profile(), game);
    return GM_OK;
}

// 0x800D6E7C
// The last game played
int fn_800D6E7C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->fn_profile()->unk2D0);
    return GM_OK;
}

// 0x800D6EE0
// The number of the i'th game of the picked group
int fn_800D6EE0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    a_thread->PushInt(lbl_804E69C0->fn_profile()->fn_80100368(i));
    return GM_OK;
}

// 0x800D6F90
// Sets the last group played (the first if there's no such group)
int fn_800D6F90(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(group, 0);
    Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
    bool valid = false;
    if (group >= 0 && group < (int)profile->unk2C0.unk4) {
        valid = true;
    }
    profile->unk2D4 = valid ? group : 0;
    return GM_OK;
}

// 0x800D701C
// The last group played
int fn_800D701C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->fn_profile()->unk2D4);
    return GM_OK;
}

// 0x800D7080
// How many groups of games the profile has
int fn_800D7080(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->fn_profile()->unk2D8);
    return GM_OK;
}

// The story mode's profile is the first: makes it the current one, and gives back the one that was
static inline int fn_useStoryProfile() {
    int saved = lbl_804E69C0->unkB10;
    if (saved != 0) {
        lbl_804E69C0->unkB10 = 0;
    }
    return saved;
}
static inline void fn_restoreProfile(int saved) {
    if (saved != 0) {
        lbl_804E69C0->unkB10 = saved;
    }
}

// 0x800D70E4
// How many groups of games the story mode's profile (the first) has
int fn_800D70E4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int saved = fn_useStoryProfile();
    a_thread->PushInt(lbl_804E69C0->fn_profile()->unk2D8);
    fn_restoreProfile(saved);
    return GM_OK;
}

// 0x800D7170
// How many games there are in all the groups
int fn_800D7170(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->fn_profile()->fn_801007DC());
    return GM_OK;
}

// 0x800D71F8
// Adds a group of games to the profile by name, and gives the scripts' object for it
int fn_800D71F8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_800FD4DC* group = lbl_804E69C0->fn_profile()->fn_8010043C(name);
    if (group == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushUser(group->fn_800FD8A8());
    return GM_OK;
}

// 0x800D72D8
// Adds the group of games of the i'th cut scene character to the story mode's profile (the first)
int fn_800D72D8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    if (i < 0 || i > fn_800C5D10()) {
        return GM_EXCEPTION;
    }
    bool ok = true;
    Struct_80399C68* character = fn_800C5CFC(i);
    int saved = fn_useStoryProfile();
    if (character != 0) {
        Struct_800FD4DC* group = lbl_804E69C0->fn_profile()->fn_8010043C(character->unk0);
        if (group == 0) {
            ok = false;
        } else {
            a_thread->PushUser(group->fn_800FD8A8());
        }
    }
    fn_restoreProfile(saved);
    if (!ok) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// Whether a game has been unlocked, and whether it has its bronze, silver and gold medals
static inline bool fn_isUnlocked(Struct_80100E9C* unlocks, int game) {
    return unlocks->fn_isGame(game) ? unlocks->unk0[game].unk0 : false;
}
static inline bool fn_isBronze(Struct_80100E9C* unlocks, int game) {
    return unlocks->fn_isGame(game) ? unlocks->unk0[game].unk1 : false;
}
static inline bool fn_isSilver(Struct_80100E9C* unlocks, int game) {
    return unlocks->fn_isGame(game) ? unlocks->unk0[game].unk2 : false;
}
static inline bool fn_isGold(Struct_80100E9C* unlocks, int game) {
    return unlocks->fn_isGame(game) ? unlocks->unk0[game].unk3 : false;
}

// Awards a medal for a game (false if it already has it)
static inline bool fn_awardBronze(Struct_80100E9C* unlocks, int game) {
    if (unlocks->fn_isGame(game)) {
        if (unlocks->unk0[game].unk1) {
            return false;
        }
        unlocks->unk84 = true;
        unlocks->unk0[game].unk1 = true;
        unlocks->unk85[1]++;
        return true;
    }
    return false;
}
static inline bool fn_awardSilver(Struct_80100E9C* unlocks, int game) {
    if (unlocks->fn_isGame(game)) {
        if (unlocks->unk0[game].unk2) {
            return false;
        }
        unlocks->unk84 = true;
        unlocks->unk0[game].unk2 = true;
        unlocks->unk85[2]++;
        return true;
    }
    return false;
}
static inline bool fn_awardGold(Struct_80100E9C* unlocks, int game) {
    if (unlocks->fn_isGame(game)) {
        if (unlocks->unk0[game].unk3) {
            return false;
        }
        unlocks->unk84 = true;
        unlocks->unk0[game].unk3 = true;
        unlocks->unk85[3]++;
        return true;
    }
    return false;
}

// 0x800D7430
// Whether the game being shown is unlocked
int fn_800D7430(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (fn_isUnlocked(&lbl_804E69C0->unk8CC, fn_screen()->unk24)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D7524
// Unlocks the game being shown
int fn_800D7524(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        Struct_80100E9C& unlocks = lbl_804E69C0->unk8CC;
        unlocks.fn_set0(screen->unk24);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D75C4
// How many games are unlocked
int fn_800D75C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->unk8CC.unk85[0]);
    return GM_OK;
}

// How many groups of games the profile has
static inline int fn_groupCount() {
    return lbl_804E69C0->fn_profile()->unk2D8;
}

// 0x800D7618
// Unlocks every game of the i'th group of the profile
int fn_800D7618(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
    int count = fn_groupCount();
    if (i > 0 && i < count) {
        Struct_800FD4DC* group = (unsigned int)i < profile->unk2C0.unk4 ? profile->unk2C0[i] : 0;
        if (group != 0) {
            //! @bug: runs to the number of groups, not to the number of games in the group
            for (int j = 0; j < count; j++) {
                Struct_800FD4DC_Game* game = (unsigned int)j < group->unk38 ? group->unk4[j] : 0;
                if (game != 0) {
                    lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(game->unk0));
                }
            }
        }
    }
    return GM_OK;
}

// 0x800D7778
// Whether the game being shown has its bronze medal
int fn_800D7778(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        if (fn_isBronze(&lbl_804E69C0->unk8CC, screen->unk24)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// The screen being shown, if there is one
static inline bool fn_getScreen(Struct_800D3630*& screen) {
    screen = fn_screen();
    return screen != 0;
}

// What has been unlocked (of the data)
static inline Struct_80100E9C* fn_unlocks() {
    return &lbl_804E69C0->unk8CC;
}

// 0x800D7880
// Awards the bronze medal for the game being shown (when it's the first time), and shows it on the
// tally
int fn_800D7880(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(score, 0);
    Struct_800D3630* screen;
    // The original tests screen for 0 twice here
    if (fn_getScreen(screen) && screen != 0) {
        if (!fn_level()->unk21C) {
            if (fn_awardBronze(fn_unlocks(), screen->unk24) && screen != 0 && screen->unk34 != 0) {
                screen->unk34->fn_8025FEEC(score);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D799C
// How many bronze medals there are
int fn_800D799C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->unk8CC.unk85[1]);
    return GM_OK;
}

// 0x800D79F0
// Whether the game being shown has its silver medal
int fn_800D79F0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        if (fn_isSilver(&lbl_804E69C0->unk8CC, screen->unk24)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7AF8
// Awards the silver medal for the game being shown
int fn_800D7AF8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(score, 0);
    Struct_800D3630* screen;
    // The original tests screen for 0 twice here
    if (fn_getScreen(screen) && screen != 0) {
        if (!fn_level()->unk21C) {
            if (fn_awardSilver(fn_unlocks(), screen->unk24) && screen != 0 && screen->unk34 != 0) {
                screen->unk34->fn_8025FEEC(score);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7C14
// How many silver medals there are
int fn_800D7C14(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->unk8CC.unk85[2]);
    return GM_OK;
}

// 0x800D7C68
// Whether the game being shown has its gold medal
int fn_800D7C68(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        if (fn_isGold(&lbl_804E69C0->unk8CC, screen->unk24)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7D70
// Awards the gold medal for the game being shown
int fn_800D7D70(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(score, 0);
    Struct_800D3630* screen;
    // The original tests screen for 0 twice here
    if (fn_getScreen(screen) && screen != 0) {
        if (!fn_level()->unk21C) {
            if (fn_awardGold(fn_unlocks(), screen->unk24) && screen != 0 && screen->unk34 != 0) {
                screen->unk34->fn_8025FEEC(score);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7E8C
// How many gold medals there are
int fn_800D7E8C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69C0->unk8CC.unk85[3]);
    return GM_OK;
}

// 0x800D7EE0
// Whether the level (named by its scene code) has its gold medal
int fn_800D7EE0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_STRING_PARAM(name, 0);
    int won = 0;
    if (fn_isGold(&lbl_804E69C0->unk8CC, fn_800C5BF0(name))) {
        won = 1;
    }
    a_thread->PushInt(won);
    return GM_OK;
}

// 0x800D7FD4
// Whether the level (named by its scene code) is unlocked
int fn_800D7FD4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_STRING_PARAM(name, 0);
    int unlocked = 0;
    if (fn_isUnlocked(&lbl_804E69C0->unk8CC, fn_800C5BF0(name))) {
        unlocked = 1;
    }
    a_thread->PushInt(unlocked);
    return GM_OK;
}

// 0x800D80C4
// Unlocks the level (named by its scene code)
int fn_800D80C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(name));
    return GM_OK;
}

// 0x800D8178
// Unlocks the movie maker
int fn_800D8178(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    lbl_804E69C0->unk8CC.fn_80101D50();
    return GM_OK;
}

// 0x800D81B8
// Sets which medal the game is being played for (0 bronze, 1 silver, 2 gold)
int fn_800D81B8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(type, 0);
    lbl_804E69C0->unk8CC.unk80 = fn_limit(lbl_804E5810, lbl_804E580C, type);
    return GM_OK;
}

// 0x800D822C
// Whether it's being played for the bronze medal
int fn_800D822C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int medal = 0;
    if (lbl_804E69C0->unk8CC.unk80 == 0) {
        medal = 1;
    }
    a_thread->PushInt(medal);
    return GM_OK;
}

// 0x800D8290
// Whether it's being played for the silver medal
int fn_800D8290(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int medal = 0;
    if (lbl_804E69C0->unk8CC.unk80 == 1) {
        medal = 1;
    }
    a_thread->PushInt(medal);
    return GM_OK;
}

// 0x800D82F4
// Whether it's being played for the gold medal
int fn_800D82F4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int medal = 0;
    if (lbl_804E69C0->unk8CC.unk80 == 2) {
        medal = 1;
    }
    a_thread->PushInt(medal);
    return GM_OK;
}

// 0x800D8358
// Whether the movie maker's movie has been unlocked
int fn_800D8358(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int unlocked = 0;
    if (fn_isGold(&lbl_804E69C0->unk8CC, fn_800C5BF0("mg_0046"))) {
        unlocked = 1;
    }
    a_thread->PushInt(unlocked);
    return GM_OK;
}

// 0x800D842C
// Applies the pad settings of the data
int fn_800D842C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    lbl_804E69C0->unk24.fn_800FE928();
    return GM_OK;
}

// 0x800D846C
// Applies the sound settings of the data
int fn_800D846C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    lbl_804E69C0->unk24.fn_800FE95C();
    return GM_OK;
}

// 0x800D84AC
// Applies a pad's rumble setting
int fn_800D84AC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    lbl_804E69C0->unk24.fn_800FE9EC(i);
    return GM_OK;
}

// 0x800D8514
// Saves the data, loads it back, and saves it as it is
int fn_800D8514(gmThread* a_thread) {
    fn_800C8548();
    return GM_OK;
}

// 0x800D8538
int fn_800D8538(gmThread* a_thread) {
    fn_800C85C8();
    return GM_OK;
}

// 0x800D855C
int fn_800D855C(gmThread* a_thread) {
    fn_800C8668();
    return GM_OK;
}

// 0x800D8580
// Puts the game's screen in a state (0 and 1 and 3 and 4 load levels or go back, 2 the tally)
int fn_800D8580(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(state, 0);
    int arg = a_thread->ParamInt(1, 0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0 && lbl_804E674C == 1) {
        switch (state) {
        case 0:
            if (screen->fn_vt2C(3)) {
                a_thread->PushInt(1);
            }
            break;
        case 1:
            fn_800DAB80(0);
            a_thread->PushInt(1);
            break;
        case 2: {
            if (screen->unk34 != 0) {
                screen->unk34->unk158 = arg != 0;
            }
            a_thread->PushInt(screen->fn_vt2C(7));
            a_thread->PushInt(1);
            break;
        }
        case 3:
            fn_800DAB80(lbl_804E69C0->fn_profile()->fn_80100AC4());
            a_thread->PushInt(1);
            break;
        case 4:
            fn_800DAB80(0);
            a_thread->PushInt(1);
            break;
        }
    }
    return GM_OK;
}

// 0x800D8814
// Stops the level the game's screen is showing
int fn_800D8814(gmThread* a_thread) {
    Struct_800D3630* screen = fn_screen();
    if (screen != 0 && lbl_804E674C == 1) {
        screen->fn_80179D90();
    }
    return GM_OK;
}

// 0x800D8854
// Ends a tie break: the winner (named by its character) is shown on the tally
int fn_800D8854(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(winner, 0);
    Struct_800C8D3C* top = fn_800213F0(lbl_804E674C);
    if (top != 0 && lbl_804E674C == 1) {
        Struct_800D3630* screen = reinterpret_cast<Struct_800D3630*>(top);
        Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
        if (level->unk21C) {
            fn_800DAB80(screen->unk24);
            fn_800C8668();
            return GM_OK;
        }
        if (lbl_804E69C0->unkB10 == 0 && level != 0) {
            level->fn_800CC930(winner);
            level->fn_800CCA24("talentscout", "winner", winner);
        }
        if (screen->unk34 != 0) {
            screen->unk34->unk14C = true;
            if (lbl_804E69C0->unkB10 != 0) {
                screen->unk34->unk150 = winner;
            }
        }
        a_thread->PushInt(screen->fn_vt2C(7));
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D8A08
// Whether the game being shown is one the tie break is played as an audition
int fn_800D8A08(gmThread* a_thread) {
    int result = 0;
    Struct_800D3630* screen = fn_screen();
    if (screen != 0 && lbl_804E674C == 1) {
        Struct_80397438* game = fn_800C5BDC(screen->unk24);
        if (game != 0 && lbl_804E69C0->fn_80103EB0(game->unk0)) {
            result = 1;
        }
    }
    a_thread->PushInt(result);
    return GM_OK;
}

// 0x800D8AB0
// Has the tally show the final unlock screen
int fn_800D8AB0(gmThread* a_thread) {
    Struct_800D3630* screen = fn_screen();
    if (screen != 0 && lbl_804E67C8 != 0 && !fn_level()->unk21C) {
        if (screen != 0 && screen->unk34 != 0) {
            screen->unk34->unk174 = true;
        }
    }
    return GM_OK;
}

// 0x800D8B14
// Starts the game over in a boot mode (the first parameter; 3 is the normal one): the title's screen,
// or a level's
int fn_800D8B14(gmThread* a_thread) {
    int mode = a_thread->ParamInt(0, 3);
    if (mode == 3) {
        if (lbl_804E674C == 2) {
            Struct_800D3630* screen = fn_screen();
            if (screen != 0) {
                screen->fn_vt2C(8);
            }
        } else {
            fn_800DAB80(0);
        }
    } else {
        fn_800DAB98(mode);
    }
    return GM_OK;
}

// 0x800D8BB8
// Loads a level (the framework starts from it)
int fn_800D8BB8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(level, 0);
    if (fn_800213F0(lbl_804E674C) != 0) {
        fn_800DAB80(level);
    }
    return GM_OK;
}

// 0x800D8C34
// The index of the scene with the given code
int fn_800D8C34(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(code, 0);
    if (fn_800213F0(lbl_804E674C) != 0) {
        a_thread->PushInt(fn_800C5BF0(code));
    }
    return GM_OK;
}

// 0x800D8CF0
// Whether the menus are in the title's state
int fn_800D8CF0(gmThread* a_thread) {
    Struct_800D3630* screen = fn_screen();
    if (screen != 0 && screen->unk20 == 8) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D8DA4
// Whether the menus are in the trailer's state
int fn_800D8DA4(gmThread* a_thread) {
    Struct_800D3630* screen = fn_screen();
    if (screen != 0 && screen->unk20 == 10) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D8E58
// Whether the title's module is idle
int fn_800D8E58(gmThread* a_thread) {
    Struct_800D3630* screen = fn_screen();
    Struct_80298B14* title;
    if (screen != 0 && screen->unk20 == 3 &&
        (title = static_cast<Struct_80298B14*>(screen->fn_8006202C("TitleModule"))) != 0 &&
        title->unk1C == 0) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D8F30
// Gives the menu a command (S_CLOSE if there's none); a new game and a save close the card's menu first
int fn_800D8F30(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const char* command = a_thread->ParamString(0, "S_CLOSE");
    if (stricmp("S_SAVEGAME", command) == 0 || stricmp("S_NEWGAME", command) == 0) {
        fn_800C86D0(-1);
    }
    lbl_804E69A0->fn_vt14(command);
    return GM_OK;
}

// 0x800D9010
// A player's name as the language has it
int fn_800D9010(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    char text[0x40];
    fn_800C8AB4(name, text);
    a_thread->PushNewString(text, strlen(text));
    return GM_OK;
}

// 0x800D90CC
// The name of the story mode's i'th player's profile
int fn_800D90CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    if (i >= 0 && i < 4) {
        Struct_800FF250* player = lbl_804E69C0->unk38[0].fn_player(i);
        a_thread->PushNewString(player->unk0);
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800D91C0
// The pad the story mode's i'th player uses
int fn_800D91C0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    if (i >= 0 && i < 4) {
        Struct_800FF250* player = lbl_804E69C0->unk38[0].fn_player(i);
        a_thread->PushInt(player->unkA8);
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800D9288
// Sets the pad the story mode's i'th player uses (-1 for none)
int fn_800D9288(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(i, 0);
    GM_CHECK_INT_PARAM(pad, 1);
    if (i >= 0 && i < 4 && pad >= -1 && pad < 4) {
        Struct_800FF250* player = lbl_804E69C0->unk38[0].fn_player(i);
        player->unkA8 = pad;
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800D934C
// Whether it's the first play after the triplet's movie
int fn_800D934C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69C0->unkB10 == 0 && lbl_804E69C0->unkB14) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D93F0
// Whether it's the E3 version (never)
int fn_800D93F0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D9440
// The name of the language
int fn_800D9440(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushNewString(fn_800C8B94());
    return GM_OK;
}

// Sets the front end's entry point (kept to the ones there are) and gives back the one it was
static inline int fn_setEntryPoint(int entry) {
    int old = lbl_804E69B8;
    lbl_804E69B8 = fn_limit(entry, lbl_804E5804, lbl_804E5808);
    return old;
}

// 0x800D94C4
// Sets the front end's entry point back to the title's
int fn_800D94C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    fn_setEntryPoint(0);
    return GM_OK;
}

// 0x800D9508
// Whether the front end starts at the title
int fn_800D9508(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9598
// Whether the front end starts at the level select
int fn_800D9598(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 1) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9628
// Whether the front end starts at the character select
int fn_800D9628(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 2) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D96B8
// Whether the front end starts at the rewards
int fn_800D96B8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 3) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9748
// Whether the front end starts at the outro cut scene
int fn_800D9748(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 4) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D97D8
// Whether the front end starts at the bonuses
int fn_800D97D8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 5) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9868
// Whether the front end starts at the credits
int fn_800D9868(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 8) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D98F8
// Whether the front end starts at the continued story mode
int fn_800D98F8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 9) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9988
// Whether the front end starts at the movie maker's movie
int fn_800D9988(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E69B8 == 10) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9A18
// Sets the front end's entry point
int fn_800D9A18(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(entry, 0);
    if (entry < 11) {
        fn_setEntryPoint(entry);
    }
    return GM_OK;
}

// 0x800D9A8C
// The front end's entry point
int fn_800D9A8C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(lbl_804E69B8);
    return GM_OK;
}

// 0x800D9ADC
// Goes to the front end's entry point: has the display on the level's TV start the matching part,
// and forgets the entry point
int fn_800D9ADC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (lbl_804E67C8 == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* tv = lbl_804E67C8->fn_8005E4E0("OBJ_DisplayTVBig");
    if (tv == 0) {
        return GM_EXCEPTION;
    }
    int entry = fn_setEntryPoint(0);
    switch (entry) {
    case 1:
        fn_800DA790(tv, "OnLevelSelectStart");
        break;
    case 2:
        fn_800DA790(tv, "OnCharSelectStart");
        break;
    case 3:
        fn_800DA790(tv, "OnRewardsStart");
        break;
    case 4:
        fn_800DA790(tv, "OnOutroCutSceneStart");
        break;
    case 5:
        fn_800DA790(tv, "OnBonusesStart");
        break;
    case 6:
        fn_800DA790(tv, "OnCrossSaveStart");
        break;
    case 7:
        fn_800DA790(tv, "OnNormalStart");
        break;
    case 8:
        fn_800DA790(tv, "OnCreditsStart");
        break;
    case 9:
        fn_800DA790(tv, "OnContinueStoryModeStart");
        break;
    case 10:
        fn_800DA790(tv, "OnPointMMovieStart");
        break;
    default:
        fn_800DA790(tv, "OnNormalStart");
        break;
    }
    return GM_OK;
}

// 0x800D9C68
// Whether the hermit's role has been awarded
int fn_800D9C68(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int role = -1;
    if (lbl_804E67C8 != 0) {
        role = fn_level()->fn_800CCCA4("hermit");
    }
    if (role == -1) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D9D3C
// Whether the current role has been awarded
int fn_800D9D3C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int role = -1;
    if (lbl_804E67C8 != 0) {
        role = fn_level()->fn_800CCCA4(0);
    }
    if (role == -1) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D9E08
// Does what a code entered does: unlocks the games, the movie maker or the mini-games
int fn_800D9E08(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(code, 0);
    switch (code) {
    case 0:
        lbl_804E69C0->unk8CC.fn_801014C0();
        break;
    case 1:
        lbl_804E69C0->unk8CC.fn_801016EC();
        break;
    case 2:
        lbl_804E69C0->unk8CC.fn_80101A48();
        break;
    case 3:
        lbl_804E69C0->unk8CC.fn_80101BCC();
        break;
    case 4:
        lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(lbl_804E57F4));
        break;
    case 5:
        lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(lbl_804E57F8));
        break;
    case 6:
        lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(lbl_804E57FC));
        break;
    case 7:
        lbl_804E69C0->unk8CC.fn_set0(fn_800C5BF0(lbl_804E5800));
        break;
    case 8:
        lbl_804E69C0->unk8CC.fn_80101D50();
        break;
    case 9:
        lbl_804E69C0->unk8CC.fn_80101DD4();
        break;
    }
    return GM_OK;
}

// 0x800DA050
// Plays the interface sounds
int fn_800DA050(gmThread* a_thread) {
    fn_800C5D18("ui_accept");
    return GM_OK;
}

// 0x800DA080
int fn_800DA080(gmThread* a_thread) {
    fn_800C5D18("ui_cancel");
    return GM_OK;
}

// 0x800DA0B0
int fn_800DA0B0(gmThread* a_thread) {
    fn_800C5D18("ui_denied");
    return GM_OK;
}

// 0x800DA0E0
int fn_800DA0E0(gmThread* a_thread) {
    fn_800C5D18("ui_change");
    return GM_OK;
}

// 0x800DA110
// Has the level select module use the camera of the object with the given name
int fn_800DA110(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (lbl_804E67C8 != 0) {
        Struct_80021F3C* camera = lbl_804E67C8->fn_8005E4E0(name);
        Struct_800D3630* screen = fn_screen();
        if (camera != 0 && screen != 0) {
            Struct_8026FD28* module =
                static_cast<Struct_8026FD28*>(screen->fn_8006202C("LevelSelectModule"));
            if (module != 0) {
                Struct_80026CAC ref = camera->unk58;
                module->unkFC = ref;
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x800DA1D0
// Starts the data over (the profile and what's unlocked)
int fn_800DA1D0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    lbl_804E69C0->fn_800FE58C();
    return GM_OK;
}

// Clears a player's score in every game
static inline void fn_resetScores(Struct_800FF250* player) {
    for (int j = 0; j < 0x20; j++) {
        player->unk20[j] = 0.0f;
    }
}

// 0x800DA20C
// Clears the players' scores
int fn_800DA20C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    for (int i = 0; i < 4; i++) {
        Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
        fn_resetScores(player);
    }
    return GM_OK;
}

// 0x800DA3CC
// Tells the loading screen to stay up till the scripts say, and whether it has finished
int fn_800DA3CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        Struct_801F8B5C* loading =
            static_cast<Struct_801F8B5C*>(screen->fn_8006202C("SBLoadingModule"));
        if (loading != 0) {
            loading->unk100 = true;
            if (!loading->fn_801FB41C()) {
                a_thread->PushInt(0);
                return GM_OK;
            }
        }
    }
    a_thread->PushInt(1);
    return GM_OK;
}

// 0x800DA4B4
// The scripts' object for the loading screen (once it has finished)
int fn_800DA4B4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        Struct_801F8B5C* loading =
            static_cast<Struct_801F8B5C*>(screen->fn_8006202C("SBLoadingModule"));
        if (loading != 0 && !loading->fn_801FB41C()) {
            a_thread->PushUser(loading->fn_8006CA14());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800DA580
// Sets how many players the character select is for
int fn_800DA580(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(players, 0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        Struct_80293A48* select =
            static_cast<Struct_80293A48*>(screen->fn_8006202C("CharSelectModule"));
        if (select != 0) {
            select->unk200 = players;
        }
    }
    return GM_OK;
}

// 0x800DA610
// How many players the character select is for
int fn_800DA610(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_800D3630* screen = fn_screen();
    if (screen != 0) {
        Struct_80293A48* select =
            static_cast<Struct_80293A48*>(screen->fn_8006202C("CharSelectModule"));
        if (select != 0) {
            a_thread->PushInt(select->unk200);
        }
    }
    return GM_OK;
}

// 0x800DA6AC
// A script function that pushes 0
int fn_800DA6AC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(0);
    return GM_OK;
}

// The scripts' functions for the game's own state
gmFunctionEntry lbl_8039AD14[] = {
    {"SBGetNumConnectedPads", fn_800D5F00},
    {"SBDoesPadExist", fn_800D5FBC},
    {"SBIsButtonDown", fn_800D60C4},
    {"SBIsSelectButtonPressed", fn_800D62CC},
    {"SBGetAnalogueMove", fn_800D637C},
    {"SBSetPadRumble", fn_800D6518},
    {"SBSetPadPlayback", fn_800D6750},
    {"SBPadPlayback", fn_800D684C},
    {"SBGetMusicVolume", fn_800D697C},
    {"SBSetMusicVolume", fn_800D69D0},
    {"SBGetSFXVolume", fn_800D6A5C},
    {"SBSetSFXVolume", fn_800D6AB0},
    {"SBGetSoundStereo", fn_800D6B3C},
    {"SBSetSoundStereo", fn_800D6B90},
    {"SBGetPadRumbleEnabled", fn_800D6BF0},
    {"SBSetPadRumbleEnabled", fn_800D6C6C},
    {"SBApplyDeviceProfile", fn_800D842C},
    {"SBApplySoundSettings", fn_800D846C},
    {"SBApplyGamePadSettings", fn_800D84AC},
    {"SBNewGame", fn_800D8514},
    {"SBLoadGame", fn_800D8538},
    {"SBSaveGame", fn_800D855C},
    {"SBSetCurrentProfileType", fn_800D6CE8},
    {"SBGetCurrentProfileType", fn_800D6D34},
    {"SBPushGameIndex", fn_800D6D88},
    {"SBSetLastGameIndex", fn_800D6E10},
    {"SBGetLastGameIndex", fn_800D6E7C},
    {"SBGetGameSceneIndex", fn_800D6EE0},
    {"SBSetLastGroupIndex", fn_800D6F90},
    {"SBGetLastGroupIndex", fn_800D701C},
    {"SBGetGameGroupCount", fn_800D7080},
    {"SBGetStoryGameGroupCount", fn_800D70E4},
    {"SBGetTotalGameCount", fn_800D7170},
    {"SBAddGameGroup", fn_800D71F8},
    {"SBAddStoryModeGameGroup", fn_800D72D8},
    {"SBIsUnlocked", fn_800D7430},
    {"SBUnlock", fn_800D7524},
    {"SBGetUnlockedCount", fn_800D75C4},
    {"SBUnlockGroup", fn_800D7618},
    {"SBIsBronze", fn_800D7778},
    {"SBAwardBronze", fn_800D7880},
    {"SBGetBronzeCount", fn_800D799C},
    {"SBIsSilver", fn_800D79F0},
    {"SBAwardSilver", fn_800D7AF8},
    {"SBGetSilverCount", fn_800D7C14},
    {"SBIsGold", fn_800D7C68},
    {"SBAwardGold", fn_800D7D70},
    {"SBGetGoldCount", fn_800D7E8C},
    {"SBIsLevelGoldUnlocked", fn_800D7EE0},
    {"SBIsLevelUnlocked", fn_800D7FD4},
    {"SBUnlockLevel", fn_800D80C4},
    {"SBUnlockMovieMaker", fn_800D8178},
    {"SBSetPlayThruType", fn_800D81B8},
    {"SBIsPlayThruTypeBronze", fn_800D822C},
    {"SBIsPlayThruTypeSilver", fn_800D8290},
    {"SBIsPlayThruTypeGold", fn_800D82F4},
    {"SBIsMYOMovieUnlocked", fn_800D8358},
    {"SetFSMState", fn_800D8F30},
    {"SBSetState", fn_800D8580},
    {"SBStopLevelModule", fn_800D8814},
    {"SBEndTieBreak", fn_800D8854},
    {"SBIsTieBreakerPlayedAsAudition", fn_800D8A08},
    {"SBShowFinalUnlockScreen", fn_800D8AB0},
    {"SBResetAndSetBootMode", fn_800D8B14},
    {"SBResetFrameWorkLoadLevel", fn_800D8BB8},
    {"SBGetSceneIndexFromSceneCode", fn_800D8C34},
    {"SBIsMenuModeInTitleState", fn_800D8CF0},
    {"SBIsMenuModeInTrailerState", fn_800D8DA4},
    {"SBMenuModeIsTitleModuleIdle", fn_800D8E58},
    {"SBGetLocalizedPlayerName", fn_800D9010},
    {"SBGetStoryModePlayerProfileSafeName", fn_800D90CC},
    {"SBGetStoryModePlayerProfilePadIndex", fn_800D91C0},
    {"SBSetStoryModePadIndexByProfileIndex", fn_800D9288},
    {"SBIsPostTripletFirstPlay", fn_800D934C},
    {"SBGetE3Mode", fn_800D93F0},
    {"GetLanguage", fn_800D9440},
    {"SBResetFEEntryPoint", fn_800D94C4},
    {"SBIsFEEntryPointTitle", fn_800D9508},
    {"SBIsFEEntryPointLevelSelect", fn_800D9598},
    {"SBIsFEEntryPointCharSelect", fn_800D9628},
    {"SBIsFEEntryPointRewards", fn_800D96B8},
    {"SBIsFEEntryPointOutroCutScene", fn_800D9748},
    {"SBIsFEEntryPointBonuses", fn_800D97D8},
    {"SBIsFEEntryPointCredits", fn_800D9868},
    {"SBIsFEEntryPointContinueStoryMode", fn_800D98F8},
    {"SBIsFEEntryPointMMovie", fn_800D9988},
    {"SBSetFEEntryPoint", fn_800D9A18},
    {"SBGetFEEntryPoint", fn_800D9A8C},
    {"SBGotoFEEntryPoint", fn_800D9ADC},
    {"SBHasHermitRoleBeenAwarded", fn_800D9C68},
    {"SBHasCurrentRoleBeenAwarded", fn_800D9D3C},
    {"SBDoCodeEntry", fn_800D9E08},
    {"SBPlayUISoundAccept", fn_800DA050},
    {"SBPlayUISoundCancel", fn_800DA080},
    {"SBPlayUISoundDenied", fn_800DA0B0},
    {"SBPlayUISoundChangeOption", fn_800DA0E0},
    {"SBSetLSMRandomizeCamera", fn_800DA110},
    {"SBResetProfile", fn_800DA1D0},
    {"SBClearProgressScores", fn_800DA20C},
    {"IsLoadingScreenFinished", fn_800DA3CC},
    {"WaitOnLoadingScreenFinished", fn_800DA4B4},
    {"SBSetCharacterSelectNumPlayers", fn_800DA580},
    {"SBGetCharacterSelectNumPlayers", fn_800DA610},
    {"SBIsMTapWarningRequired", fn_800DA6AC},
};

// 0x800DA6FC
// Registers every library of scripts' functions
void fn_800DA6FC(gmMachine* a_machine) {
    fn_800C5ABC(a_machine);
    fn_800B7194(a_machine);
    fn_800D16D4(a_machine);
    fn_800B9310(a_machine);
    fn_800C4834(a_machine);
    fn_800BA2F0(a_machine);
    fn_800BCC20(a_machine);
    fn_800D5D7C(a_machine);
    fn_801E8214(a_machine);
    fn_802B5ECC(a_machine);
    fn_800FE3B8(a_machine);
    a_machine->RegisterLibrary(lbl_8039AD14, 0x68, NULL);
}
