// The file name is made up (the original's isn't known).
// The SB script functions: pads and rumble, sound settings, profiles and game groups, unlocks and
// medals, screen states, front end entry points, codes and interface sounds. The script function
// names are real (scripts); the other names are made up, and unknown things keep their address
// names.
#include "game/system/SBScriptLib.h"
#include "game/system/CookieJar.h"
#include "game/system/SBGame.h"
#include "game/system/GameMain.h"
#include "game/system/SBLevel.h"
#include "game/system/SBLevelModule.h"
#include "game/system/SBGameScreen.h"
#include "game/ui/SBScreenFxModule.h"
#include "game/menus/SBTallyModule.h"
#include "game/menus/SBLoadingModule.h"
#include "game/menus/SBLevelSelectModule.h"
#include "game/menus/SBCharSelectModule.h"
#include "game/menus/SBTitleModule.h"
#include "game/system/SBZone.h"
#include "game/system/SBGameGroup.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/world/World.h"
#include "engine/input/Input.h"
#include "engine/files/ResourceSystem.h"
#include "engine/files/CodeModule.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <string.h>
#include "engine/objects/parts/IPfx.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "gmCallScript.h"
#include "engine/macros.h"

// The flash menu the commands go to (defined in SBGame.cpp)
extern MenuFSM* g_memCardFSM;

// The pad mask the script functions read the pads with
int g_scriptPadMask;

// The lowest last game index
#pragma explicit_zero_data on
int g_firstLastGameIndex = 0;
#pragma explicit_zero_data off

// The mini-games that codes unlock
static const char* s_codeGameMOP = "mg_0003";
static const char* s_codeGameHLC = "mg_0097";
static const char* s_codeGameTW = "mg_0008";
static const char* s_codeGameLS = "mg_0046";

// The ranges of the front end entry point and the play-through type
#pragma explicit_zero_data on
int g_minEntryPoint = 0;
int g_maxEntryPoint = 10;
int g_minPlayThruType = 0;
int g_maxPlayThruType = 3;
#pragma explicit_zero_data off

// The active screen, as the level screen
static inline SBGameScreen* GetGameScreen() {
    return reinterpret_cast<SBGameScreen*>(GetScreen(g_activeScreen));
}

static inline Gamepad* GetPad(int a_padIndex, unsigned int a_mask) {
    return g_input->GetPad(a_padIndex, a_mask);
}

extern void (*g_bindGameLibs)(gmMachine*);

// Other files' script libraries (PlayerObject.cpp, TextObject, IThink_ClimbRope, WindFollower,
// Wind, SBDisplayModuleLib, SBTrailerModule)
void BindPlayerObjectLib(gmMachine* a_machine);

void BindTextLib(gmMachine* a_machine);

void BindClimbRopeLib(gmMachine* a_machine);

void BindWindFollowerLib(gmMachine* a_machine);

void BindWindLib(gmMachine* a_machine);

void BindDisplayModuleLib(gmMachine* a_machine);

void BindFMVLib(gmMachine* a_machine);

// 0x800D5EF0
bool SetScriptPadMask() {
    g_scriptPadMask = INPUT_GAME;
    return true;
}

// Named after their script functions (real); the gmf prefix is made up

// 0x800D5F00
int gmfSBGetNumConnectedPads(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int connected = 0;
    for (int i = 0; i < 4; i++) {
        if (GetPad(i, INPUT_ALL) != 0) {
            connected++;
        }
    }
    a_thread->PushInt(connected);
    return GM_OK;
}

// 0x800D5FBC
int gmfSBDoesPadExist(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(padIndex, 0);
    if (padIndex < 0 || padIndex > 3) {
        return GM_EXCEPTION;
    }
    if (GetPad(padIndex, INPUT_ALL) != 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// Button names are four characters, read as an int (-1 if there's no such button)
static int GetButtonByName(const char* a_name) {
#if AVOID_UB
    // the name may be shorter than an int, and need not be aligned like one: copy what there is
    int code = 0;
    strncpy(reinterpret_cast<char*>(&code), a_name, sizeof(code));
    switch (code)
#else
    switch (*reinterpret_cast<const int*>(a_name))
#endif
    {
    case 'D_UP':
        return MENU_UP;
    case 'D_DN':
        return MENU_DOWN;
    case 'D_LT':
        return MENU_LEFT;
    case 'D_RT':
        return MENU_RIGHT;
    case 'B_FA':
        return ACTION_B_FA;
    case 'B_FB':
        return ACTION_B_FB;
    case 'B_FC':
        return ACTION_B_FC;
    case 'B_FD':
        return ACTION_B_FD;
    case 'B_ST':
        return MENU_START;
    }
    return -1;
}

// 0x800D60C4
// SBIsButtonDown(button, pad = 0)
int gmfSBIsButtonDown(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int padIndex = a_thread->ParamInt(1, 0);
    int button = GetButtonByName(name);
    if (button < 0) {
        return GM_EXCEPTION;
    }
    Gamepad* pad = GetPad(padIndex, g_scriptPadMask);
    unsigned int down;
    if (pad != 0) {
        unsigned int mapped = pad->m_buttonMap != 0 ? pad->m_buttonMap[button & 0xFF] : (button & 0xFF);
        down = pad->m_buttons & (1 << mapped);
    } else {
        down = 0;
    }
    a_thread->PushInt(down);
    return GM_OK;
}

// The menus' select (confirm) button
static inline bool IsMenuSelectPressed() {
    return g_menuNav.IsBitSet(MENU_SELECT);
}

// 0x800D62CC
int gmfSBIsSelectButtonPressed(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsMenuSelectPressed()) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D637C
// SBGetAnalogueMove(direction, pad): direction 1 is right, 0 left; pushes nothing without a pad
int gmfSBGetAnalogueMove(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(direction, 0);
    GM_CHECK_INT_PARAM(padIndex, 1);
    Gamepad* pad = GetPad(padIndex, g_scriptPadMask);
    if (pad != 0) {
        float move = (float)pad->GetAxis(0) / 127.0f;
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
// SBSetPadRumble(motor, curve name, pad = 0) plays a rumble curve on a pad's motor;
// SBSetPadRumble(motor, strength, decay, pad = 0) starts it at a strength that falls by decay a second
int gmfSBSetPadRumble(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(motor, 0);
    if (a_thread->ParamType(1) == GM_STRING) {
        GM_CHECK_STRING_PARAM(name, 1);
        int padIndex = a_thread->ParamInt(2, 0);
        Gamepad* pad = GetPad(padIndex, INPUT_ALL);
        if (pad != 0) {
            Curve* curve = static_cast<Curve*>(FindSymbolAddress(name));
            if (curve != 0) {
                pad->PlayRumble(curve, motor);
            } else {
                return GM_EXCEPTION;
            }
        }
    } else {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_FLOAT_PARAM(strength, 1);
        GM_CHECK_FLOAT_PARAM(fade, 2);
        int padIndex = a_thread->ParamInt(3, 0);
        Gamepad* pad = GetPad(padIndex, g_scriptPadMask);
        if (pad != 0) {
            pad->PlayRumble(0, motor);
#if AVOID_UB
            // there are two motors, and the number isn't checked
            if ((motor & 0xFF) >= ARRAY_SIZE(pad->m_rumble)) {
                return GM_OK;
            }
#endif
            pad->m_rumble[motor & 0xFF] = strength;
            pad->m_rumbleFade[motor & 0xFF] = fade;
        }
    }
    return GM_OK;
}

// 0x800D6750
int gmfSBSetPadPlayback(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int padIndex = a_thread->ParamInt(1, 0);
    Gamepad* pad = GetPad(padIndex, INPUT_ALL);
    if (pad != 0 && pad->SetPadPlayback(name)) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D684C
int gmfSBPadPlayback(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(command, 0);
    int padIndex = a_thread->ParamInt(1, 0);
    Gamepad* pad = GetPad(padIndex, INPUT_ALL);
    if (pad != 0) {
        if (pad->PadPlayback(command)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
    }
    return GM_OK;
}

// 0x800D697C
int gmfSBGetMusicVolume(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushFloat(g_gameData->m_settings.m_musicVolume);
    return GM_OK;
}

// 0x800D69D0
int gmfSBSetMusicVolume(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(volume, 0);
    g_gameData->m_settings.m_musicVolume = volume;
    return GM_OK;
}

// 0x800D6A5C
int gmfSBGetSFXVolume(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushFloat(g_gameData->m_settings.m_sfxVolume);
    return GM_OK;
}

// 0x800D6AB0
int gmfSBSetSFXVolume(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(volume, 0);
    g_gameData->m_settings.m_sfxVolume = volume;
    return GM_OK;
}

// 0x800D6B3C
int gmfSBGetSoundStereo(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->m_settings.m_stereo);
    return GM_OK;
}

// 0x800D6B90
int gmfSBSetSoundStereo(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(stereo, 0);
    g_gameData->m_settings.m_stereo = stereo >= 1;
    return GM_OK;
}

// 0x800D6BF0
int gmfSBGetPadRumbleEnabled(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(padIndex, 0);
#if AVOID_UB
    // the pad number isn't checked against the four there are
    if (padIndex < 0 || padIndex >= ARRAY_SIZE(g_gameData->m_settings.m_rumbleEnabled)) {
        return GM_EXCEPTION;
    }
#endif
    a_thread->PushInt(g_gameData->m_settings.m_rumbleEnabled[padIndex]);
    return GM_OK;
}

// 0x800D6C6C
int gmfSBSetPadRumbleEnabled(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(padIndex, 0);
    GM_CHECK_INT_PARAM(isOn, 1);
#if AVOID_UB
    // as in gmfSBGetPadRumbleEnabled
    if (padIndex < 0 || padIndex >= ARRAY_SIZE(g_gameData->m_settings.m_rumbleEnabled)) {
        return GM_EXCEPTION;
    }
#endif
    g_gameData->m_settings.m_rumbleEnabled[padIndex] = isOn >= 1;
    return GM_OK;
}

// 0x800D6CE8
// Picks the profile (0 is the story mode's)
int gmfSBSetCurrentProfileType(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(type, 0);
#if AVOID_UB
    // the type indexes the array of profiles
    if (type < 0 || type >= ARRAY_SIZE(g_gameData->m_profiles)) {
        return GM_EXCEPTION;
    }
#endif
    g_gameData->m_profileType = type;
    return GM_OK;
}

// 0x800D6D34
int gmfSBGetCurrentProfileType(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->m_profileType);
    return GM_OK;
}

// 0x800D6D88
// Picks the profile's next game and pushes its number
int gmfSBPushGameIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->GetProfile()->PushGameIndex());
    return GM_OK;
}

// Never below the first game
static inline void SetLastGameIndex(SBProfile* a_profile, int a_game) {
    a_profile->m_gameIndex = g_firstLastGameIndex > a_game ? g_firstLastGameIndex : a_game;
}

// 0x800D6E10
int gmfSBSetLastGameIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(game, 0);
    SetLastGameIndex(g_gameData->GetProfile(), game);
    return GM_OK;
}

// 0x800D6E7C
int gmfSBGetLastGameIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->GetProfile()->m_gameIndex);
    return GM_OK;
}

// 0x800D6EE0
// The scene index of the picked group's index'th game
int gmfSBGetGameSceneIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    a_thread->PushInt(g_gameData->GetProfile()->GetGameSceneIndex(index));
    return GM_OK;
}

// 0x800D6F90
// The first group if there's no such group
int gmfSBSetLastGroupIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(group, 0);
    SBProfile* profile = g_gameData->GetProfile();
    bool isValid = false;
    if (group >= 0 && group < (int)profile->m_groups.m_size) {
        isValid = true;
    }
    profile->m_groupIndex = isValid ? group : 0;
    return GM_OK;
}

// 0x800D701C
int gmfSBGetLastGroupIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->GetProfile()->m_groupIndex);
    return GM_OK;
}

// 0x800D7080
int gmfSBGetGameGroupCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->GetProfile()->m_groupCount);
    return GM_OK;
}

// The story mode's profile is the first: makes it current and returns the one that was
static inline int UseStoryProfile() {
    int saved = g_gameData->m_profileType;
    if (saved != 0) {
        g_gameData->m_profileType = 0;
    }
    return saved;
}
static inline void RestoreProfile(int a_saved) {
    if (a_saved != 0) {
        g_gameData->m_profileType = a_saved;
    }
}

// 0x800D70E4
int gmfSBGetStoryGameGroupCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int saved = UseStoryProfile();
    a_thread->PushInt(g_gameData->GetProfile()->m_groupCount);
    RestoreProfile(saved);
    return GM_OK;
}

// 0x800D7170
int gmfSBGetTotalGameCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->GetProfile()->GetTotalGameCount());
    return GM_OK;
}

// 0x800D71F8
// Adds a game group to the profile and pushes its script object
int gmfSBAddGameGroup(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    SBGameGroup* group = g_gameData->GetProfile()->AddGroup(name);
    if (group == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushUser(group->GetScriptObject());
    return GM_OK;
}

// 0x800D72D8
// Adds the index'th cut scene character's group to the story profile and pushes its script object
int gmfSBAddStoryModeGameGroup(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    //! @bug: lets index == GetCutSceneCharacterCount() through, one past the last cut scene character. The
    //! scripts' game list is shorter, so it never happens
    if (index < 0 || index > GetCutSceneCharacterCount()) {
        return GM_EXCEPTION;
    }
#if AVOID_UB || FIX_BUGS
    if (index == GetCutSceneCharacterCount()) {
        return GM_EXCEPTION;
    }
#endif
    bool isAdded = true;
    CutSceneCharacter* character = GetCutSceneCharacter(index);
    int saved = UseStoryProfile();
    if (character != 0) {
        SBGameGroup* group = g_gameData->GetProfile()->AddGroup(character->m_name);
        if (group == 0) {
            isAdded = false;
        } else {
            a_thread->PushUser(group->GetScriptObject());
        }
    }
    RestoreProfile(saved);
    if (!isAdded) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

static inline bool IsGameUnlocked(Unlocks* a_unlocks, int a_game) {
    return a_unlocks->IsValidGame(a_game) ? a_unlocks->m_games[a_game].m_unlocked : false;
}
static inline bool HasBronze(Unlocks* a_unlocks, int a_game) {
    return a_unlocks->IsValidGame(a_game) ? a_unlocks->m_games[a_game].m_bronze : false;
}
static inline bool HasSilver(Unlocks* a_unlocks, int a_game) {
    return a_unlocks->IsValidGame(a_game) ? a_unlocks->m_games[a_game].m_silver : false;
}
static inline bool HasGold(Unlocks* a_unlocks, int a_game) {
    return a_unlocks->IsValidGame(a_game) ? a_unlocks->m_games[a_game].m_gold : false;
}

// False if the game already has the medal
static inline bool AwardBronzeMedal(Unlocks* a_unlocks, int a_game) {
    if (a_unlocks->IsValidGame(a_game)) {
        if (a_unlocks->m_games[a_game].m_bronze) {
            return false;
        }
        a_unlocks->m_isChanged = true;
        a_unlocks->m_games[a_game].m_bronze = true;
        a_unlocks->m_counts[1]++;
        return true;
    }
    return false;
}
static inline bool AwardSilverMedal(Unlocks* a_unlocks, int a_game) {
    if (a_unlocks->IsValidGame(a_game)) {
        if (a_unlocks->m_games[a_game].m_silver) {
            return false;
        }
        a_unlocks->m_isChanged = true;
        a_unlocks->m_games[a_game].m_silver = true;
        a_unlocks->m_counts[2]++;
        return true;
    }
    return false;
}
static inline bool AwardGoldMedal(Unlocks* a_unlocks, int a_game) {
    if (a_unlocks->IsValidGame(a_game)) {
        if (a_unlocks->m_games[a_game].m_gold) {
            return false;
        }
        a_unlocks->m_isChanged = true;
        a_unlocks->m_games[a_game].m_gold = true;
        a_unlocks->m_counts[3]++;
        return true;
    }
    return false;
}

// 0x800D7430
// This and the medal functions below act on the game on screen
int gmfSBIsUnlocked(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (IsGameUnlocked(&g_gameData->m_unlocks, GetGameScreen()->m_sceneIndex)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D7524
int gmfSBUnlock(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        Unlocks& unlocks = g_gameData->m_unlocks;
        unlocks.UnlockGame(screen->m_sceneIndex);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D75C4
int gmfSBGetUnlockedCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->m_unlocks.m_counts[0]);
    return GM_OK;
}

static inline int GetGroupCount() {
    return g_gameData->GetProfile()->m_groupCount;
}

// 0x800D7618
// Unlocks the games of one of the profile's groups (never group 0)
int gmfSBUnlockGroup(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(groupIndex, 0);
    SBProfile* profile = g_gameData->GetProfile();
    int count = GetGroupCount();
    if (groupIndex > 0 && groupIndex < count) {
        SBGameGroup* group = (unsigned int)groupIndex < profile->m_groups.m_size ? profile->m_groups[groupIndex] : 0;
        if (group != 0) {
            //! @bug: runs to the number of groups, not to the number of games in the group. No script
            //! calls SBUnlockGroup, so nothing uses this.
#if FIX_BUGS
            for (int j = 0; j < (int)group->m_gameCount; j++)
#else
            for (int j = 0; j < count; j++)
#endif
            {
                SBGameGroupGame* game = (unsigned int)j < group->m_gameCount ? group->m_games[j] : 0;
                if (game != 0) {
                    g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(game->m_id));
                }
            }
        }
    }
    return GM_OK;
}

// 0x800D7778
int gmfSBIsBronze(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        if (HasBronze(&g_gameData->m_unlocks, screen->m_sceneIndex)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

static inline bool FindGameScreen(SBGameScreen*& a_screen) {
    a_screen = GetGameScreen();
    return a_screen != 0;
}

static inline Unlocks* GetUnlocks() {
    return &g_gameData->m_unlocks;
}

// 0x800D7880
// The first time, the tally shows the medal. Nothing is awarded while scoring is disabled
int gmfSBAwardBronze(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(score, 0);
    SBGameScreen* screen;
    // screen is tested for NULL twice in the original
    if (FindGameScreen(screen) && screen != 0) {
        if (!GetLevel()->m_isScoringDisabled) {
            if (AwardBronzeMedal(GetUnlocks(), screen->m_sceneIndex) && screen != 0 && screen->m_tally != 0) {
                screen->m_tally->SetUnlockMessage(score);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D799C
int gmfSBGetBronzeCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->m_unlocks.m_counts[1]);
    return GM_OK;
}

// 0x800D79F0
int gmfSBIsSilver(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        if (HasSilver(&g_gameData->m_unlocks, screen->m_sceneIndex)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7AF8
int gmfSBAwardSilver(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(score, 0);
    SBGameScreen* screen;
    // screen is tested for NULL twice in the original
    if (FindGameScreen(screen) && screen != 0) {
        if (!GetLevel()->m_isScoringDisabled) {
            if (AwardSilverMedal(GetUnlocks(), screen->m_sceneIndex) && screen != 0 && screen->m_tally != 0) {
                screen->m_tally->SetUnlockMessage(score);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7C14
int gmfSBGetSilverCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->m_unlocks.m_counts[2]);
    return GM_OK;
}

// 0x800D7C68
int gmfSBIsGold(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        if (HasGold(&g_gameData->m_unlocks, screen->m_sceneIndex)) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7D70
int gmfSBAwardGold(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(score, 0);
    SBGameScreen* screen;
    // screen is tested for NULL twice in the original
    if (FindGameScreen(screen) && screen != 0) {
        if (!GetLevel()->m_isScoringDisabled) {
            if (AwardGoldMedal(GetUnlocks(), screen->m_sceneIndex) && screen != 0 && screen->m_tally != 0) {
                screen->m_tally->SetUnlockMessage(score);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D7E8C
int gmfSBGetGoldCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_gameData->m_unlocks.m_counts[3]);
    return GM_OK;
}

// 0x800D7EE0
// These take a level's scene code
int gmfSBIsLevelGoldUnlocked(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_STRING_PARAM(name, 0);
    int won = 0;
    if (HasGold(&g_gameData->m_unlocks, GetMiniGameIndex(name))) {
        won = 1;
    }
    a_thread->PushInt(won);
    return GM_OK;
}

// 0x800D7FD4
int gmfSBIsLevelUnlocked(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_STRING_PARAM(name, 0);
    int unlocked = 0;
    if (IsGameUnlocked(&g_gameData->m_unlocks, GetMiniGameIndex(name))) {
        unlocked = 1;
    }
    a_thread->PushInt(unlocked);
    return GM_OK;
}

// 0x800D80C4
int gmfSBUnlockLevel(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(name));
    return GM_OK;
}

// 0x800D8178
int gmfSBUnlockMovieMaker(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    g_gameData->m_unlocks.UnlockMovieMaker();
    return GM_OK;
}

// 0x800D81B8
// 0 bronze, 1 silver, 2 gold
int gmfSBSetPlayThruType(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(type, 0);
    //! @bug: arguments in the wrong order (value goes first): a type below 0 is stored as it is. The
    //! scripts only pass 1 and 2
#if AVOID_UB || FIX_BUGS
    // the type indexes arrays of three
    g_gameData->m_unlocks.m_playThruType = Clamp(type, 0, 2);
#else
    g_gameData->m_unlocks.m_playThruType = Clamp(g_maxPlayThruType, g_minPlayThruType, type);
#endif
    return GM_OK;
}

// 0x800D822C
int gmfSBIsPlayThruTypeBronze(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int medal = 0;
    if (g_gameData->m_unlocks.m_playThruType == 0) {
        medal = 1;
    }
    a_thread->PushInt(medal);
    return GM_OK;
}

// 0x800D8290
int gmfSBIsPlayThruTypeSilver(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int medal = 0;
    if (g_gameData->m_unlocks.m_playThruType == 1) {
        medal = 1;
    }
    a_thread->PushInt(medal);
    return GM_OK;
}

// 0x800D82F4
int gmfSBIsPlayThruTypeGold(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int medal = 0;
    if (g_gameData->m_unlocks.m_playThruType == 2) {
        medal = 1;
    }
    a_thread->PushInt(medal);
    return GM_OK;
}

// 0x800D8358
// Whether Loot Scootin' (mg_0046) has its gold medal
int gmfSBIsMYOMovieUnlocked(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int unlocked = 0;
    if (HasGold(&g_gameData->m_unlocks, GetMiniGameIndex("mg_0046"))) {
        unlocked = 1;
    }
    a_thread->PushInt(unlocked);
    return GM_OK;
}

// 0x800D842C
int gmfSBApplyDeviceProfile(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    g_gameData->m_settings.ApplyDeviceProfile();
    return GM_OK;
}

// 0x800D846C
int gmfSBApplySoundSettings(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    g_gameData->m_settings.ApplySoundSettings();
    return GM_OK;
}

// 0x800D84AC
int gmfSBApplyGamePadSettings(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(padIndex, 0);
    g_gameData->m_settings.ApplyGamePadSettings(padIndex);
    return GM_OK;
}

// 0x800D8514
// Resets the unlocks and saves
int gmfSBNewGame(gmThread* a_thread) {
    NewGame();
    return GM_OK;
}

// 0x800D8538
int gmfSBLoadGame(gmThread* a_thread) {
    LoadGame();
    return GM_OK;
}

// 0x800D855C
int gmfSBSaveGame(gmThread* a_thread) {
    SaveGame();
    return GM_OK;
}

// 0x800D8580
// 0 resumes playing, 1 and 4 load level 0, 2 shows the tally, 3 loads the next game
int gmfSBSetState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(state, 0);
    int arg = a_thread->ParamInt(1, 0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0 && g_activeScreen == 1) {
        switch (state) {
        case 0:
            if (screen->SetState(3)) {
                a_thread->PushInt(1);
            }
            break;
        case 1:
            SetNextLevel(0);
            a_thread->PushInt(1);
            break;
        case 2: {
            if (screen->m_tally != 0) {
                screen->m_tally->m_playsWinnerLine = arg != 0;
            }
            a_thread->PushInt(screen->SetState(7));
            a_thread->PushInt(1);
            break;
        }
        case 3:
            SetNextLevel(g_gameData->GetProfile()->PushGameIndex());
            a_thread->PushInt(1);
            break;
        case 4:
            SetNextLevel(0);
            a_thread->PushInt(1);
            break;
        }
    }
    return GM_OK;
}

// 0x800D8814
int gmfSBStopLevelModule(gmThread* a_thread) {
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0 && g_activeScreen == 1) {
        screen->StopLevelModule();
    }
    return GM_OK;
}

// 0x800D8854
// Shows the tie break's winner (a character's name) on the tally
int gmfSBEndTieBreak(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(winner, 0);
    Screen* activeScreen = GetScreen(g_activeScreen);
    if (activeScreen != 0 && g_activeScreen == 1) {
        SBGameScreen* screen = reinterpret_cast<SBGameScreen*>(activeScreen);
        SBLevel* level = static_cast<SBLevel*>(g_world);
        if (level->m_isScoringDisabled) {
            SetNextLevel(screen->m_sceneIndex);
            SaveGame();
            return GM_OK;
        }
        if (g_gameData->m_profileType == 0 && level != 0) {
            level->SetPickedRoleCharacter(winner);
            level->SetCharacterInRole("talentscout", "winner", winner);
        }
        if (screen->m_tally != 0) {
            screen->m_tally->m_isTieBreakOver = true;
            if (g_gameData->m_profileType != 0) {
                screen->m_tally->m_tieBreakWinner = winner;
            }
        }
        a_thread->PushInt(screen->SetState(7));
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D8A08
int gmfSBIsTieBreakerPlayedAsAudition(gmThread* a_thread) {
    int result = 0;
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0 && g_activeScreen == 1) {
        MiniGameInfo* game = GetMiniGame(screen->m_sceneIndex);
        if (game != 0 && g_gameData->IsTieBreakerPlayedAsAudition(game->m_id)) {
            result = 1;
        }
    }
    a_thread->PushInt(result);
    return GM_OK;
}

// 0x800D8AB0
int gmfSBShowFinalUnlockScreen(gmThread* a_thread) {
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0 && g_world != 0 && !GetLevel()->m_isScoringDisabled) {
        if (screen != 0 && screen->m_tally != 0) {
            screen->m_tally->m_showsUnlockScreen = true;
        }
    }
    return GM_OK;
}

// 0x800D8B14
// Boot mode 3 goes back to the title (or level 0); other modes restart in that mode
int gmfSBResetAndSetBootMode(gmThread* a_thread) {
    int mode = a_thread->ParamInt(0, 3);
    if (mode == 3) {
        if (g_activeScreen == 2) {
            SBGameScreen* screen = GetGameScreen();
            if (screen != 0) {
                screen->SetState(8);
            }
        } else {
            SetNextLevel(0);
        }
    } else {
        ResetAndSetBootMode(mode);
    }
    return GM_OK;
}

// 0x800D8BB8
int gmfSBResetFrameWorkLoadLevel(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(level, 0);
    if (GetScreen(g_activeScreen) != 0) {
        SetNextLevel(level);
    }
    return GM_OK;
}

// 0x800D8C34
int gmfSBGetSceneIndexFromSceneCode(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(code, 0);
    if (GetScreen(g_activeScreen) != 0) {
        a_thread->PushInt(GetMiniGameIndex(code));
    }
    return GM_OK;
}

// 0x800D8CF0
int gmfSBIsMenuModeInTitleState(gmThread* a_thread) {
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0 && screen->m_state == 8) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D8DA4
int gmfSBIsMenuModeInTrailerState(gmThread* a_thread) {
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0 && screen->m_state == 10) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D8E58
int gmfSBMenuModeIsTitleModuleIdle(gmThread* a_thread) {
    SBGameScreen* screen = GetGameScreen();
    SBTitleModule* title;
    if (screen != 0 && screen->m_state == 3 &&
        (title = static_cast<SBTitleModule*>(screen->GetModule("TitleModule"))) != 0 &&
        title->m_state == 0) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D8F30
// Gives the menu a command (S_CLOSE by default); saving and new game set the save message first
int gmfSetFSMState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const char* command = a_thread->ParamString(0, "S_CLOSE");
    if (stricmp("S_SAVEGAME", command) == 0 || stricmp("S_NEWGAME", command) == 0) {
        SetSaveMessage(-1);
    }
    g_memCardFSM->SetState(command);
    return GM_OK;
}

// 0x800D9010
int gmfSBGetLocalizedPlayerName(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    char text[0x40];
    GetLocalizedPlayerName(name, text);
    a_thread->PushNewString(text, strlen(text));
    return GM_OK;
}

// 0x800D90CC
int gmfSBGetStoryModePlayerProfileSafeName(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(playerIndex, 0);
    if (playerIndex >= 0 && playerIndex < 4) {
        PlayerRecord* player = g_gameData->m_profiles[0].GetPlayer(playerIndex);
        a_thread->PushNewString(player->m_name);
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800D91C0
int gmfSBGetStoryModePlayerProfilePadIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(playerIndex, 0);
    if (playerIndex >= 0 && playerIndex < 4) {
        PlayerRecord* player = g_gameData->m_profiles[0].GetPlayer(playerIndex);
        a_thread->PushInt(player->m_padIndex);
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800D9288
// -1 for no pad
int gmfSBSetStoryModePadIndexByProfileIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(playerIndex, 0);
    GM_CHECK_INT_PARAM(padIndex, 1);
    if (playerIndex >= 0 && playerIndex < 4 && padIndex >= -1 && padIndex < 4) {
        PlayerRecord* player = g_gameData->m_profiles[0].GetPlayer(playerIndex);
        player->m_padIndex = padIndex;
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800D934C
int gmfSBIsPostTripletFirstPlay(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_gameData->m_profileType == 0 && g_gameData->m_isTripletComplete) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x800D93F0
// Always 0 without E3_DEMO_MODE: this isn't the E3 version
int gmfSBGetE3Mode(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
#if E3_DEMO_MODE
    // E3 mode has no main menu, which is where the game mode is picked: single audition
    const int singleAudition = 2;  // an m_profileType
    g_gameData->m_profileType = singleAudition;
    a_thread->PushInt(1);
#else
    a_thread->PushInt(0);
#endif
    return GM_OK;
}

// 0x800D9440
int gmfGetLanguage(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushNewString(GetLanguage());
    return GM_OK;
}

// Returns the old entry point
static inline int SetEntryPoint(int a_entry) {
    int oldEntry = g_frontEndEntryPoint;
    g_frontEndEntryPoint = Clamp(a_entry, g_minEntryPoint, g_maxEntryPoint);
    return oldEntry;
}

// 0x800D94C4
// Entry points: 0 title, 1 level select, 2 character select, 3 rewards, 4 outro cut scene,
// 5 bonuses, 6 cross save, 7 normal, 8 credits, 9 continue story mode, 10 movie maker's movie
int gmfSBResetFEEntryPoint(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SetEntryPoint(0);
    return GM_OK;
}

// 0x800D9508
int gmfSBIsFEEntryPointTitle(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9598
int gmfSBIsFEEntryPointLevelSelect(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 1) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9628
int gmfSBIsFEEntryPointCharSelect(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 2) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D96B8
int gmfSBIsFEEntryPointRewards(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 3) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9748
int gmfSBIsFEEntryPointOutroCutScene(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 4) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D97D8
int gmfSBIsFEEntryPointBonuses(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 5) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9868
int gmfSBIsFEEntryPointCredits(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 8) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D98F8
int gmfSBIsFEEntryPointContinueStoryMode(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 9) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9988
int gmfSBIsFEEntryPointMMovie(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_frontEndEntryPoint == 10) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x800D9A18
int gmfSBSetFEEntryPoint(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(entry, 0);
    if (entry < 11) {
        SetEntryPoint(entry);
    }
    return GM_OK;
}

// 0x800D9A8C
int gmfSBGetFEEntryPoint(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(g_frontEndEntryPoint);
    return GM_OK;
}

// 0x800D9ADC
// Calls OBJ_DisplayTVBig's start function for the entry point, and resets it to the title
int gmfSBGotoFEEntryPoint(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    if (g_world == 0) {
        return GM_EXCEPTION;
    }
    GameObject* display = g_world->FindObject("OBJ_DisplayTVBig");
    if (display == 0) {
        return GM_EXCEPTION;
    }
    int entry = SetEntryPoint(0);
    switch (entry) {
    case 1:
        CallScriptFunction(display, "OnLevelSelectStart");
        break;
    case 2:
        CallScriptFunction(display, "OnCharSelectStart");
        break;
    case 3:
        CallScriptFunction(display, "OnRewardsStart");
        break;
    case 4:
        CallScriptFunction(display, "OnOutroCutSceneStart");
        break;
    case 5:
        CallScriptFunction(display, "OnBonusesStart");
        break;
    case 6:
        CallScriptFunction(display, "OnCrossSaveStart");
        break;
    case 7:
        CallScriptFunction(display, "OnNormalStart");
        break;
    case 8:
        CallScriptFunction(display, "OnCreditsStart");
        break;
    case 9:
        CallScriptFunction(display, "OnContinueStoryModeStart");
        break;
    case 10:
        CallScriptFunction(display, "OnPointMMovieStart");
        break;
    default:
        CallScriptFunction(display, "OnNormalStart");
        break;
    }
    return GM_OK;
}

// 0x800D9C68
int gmfSBHasHermitRoleBeenAwarded(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int role = -1;
    if (g_world != 0) {
        role = GetLevel()->FindRoleCharacter("hermit");
    }
    if (role == -1) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D9D3C
int gmfSBHasCurrentRoleBeenAwarded(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    int role = -1;
    if (g_world != 0) {
        role = GetLevel()->FindRoleCharacter(0);
    }
    if (role == -1) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800D9E08
// 0 all bronze, 1 all silver, 2 and 3 the prizes, 4-7 bonus games, 8 movie maker, 9 everything
int gmfSBDoCodeEntry(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(code, 0);
    switch (code) {
    case 0:
        g_gameData->m_unlocks.AwardAllBronze();
        break;
    case 1:
        g_gameData->m_unlocks.AwardAllSilver();
        break;
    case 2:
        g_gameData->m_unlocks.AwardFirstPrizes();
        break;
    case 3:
        g_gameData->m_unlocks.AwardSecondPrizes();
        break;
    case 4:
        g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(s_codeGameMOP));
        break;
    case 5:
        g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(s_codeGameHLC));
        break;
    case 6:
        g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(s_codeGameTW));
        break;
    case 7:
        g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(s_codeGameLS));
        break;
    case 8:
        g_gameData->m_unlocks.UnlockMovieMaker();
        break;
    case 9:
        g_gameData->m_unlocks.UnlockEverything();
        break;
    }
    return GM_OK;
}

// 0x800DA050
int gmfSBPlayUISoundAccept(gmThread* a_thread) {
    PlayUISound("ui_accept");
    return GM_OK;
}

// 0x800DA080
int gmfSBPlayUISoundCancel(gmThread* a_thread) {
    PlayUISound("ui_cancel");
    return GM_OK;
}

// 0x800DA0B0
int gmfSBPlayUISoundDenied(gmThread* a_thread) {
    PlayUISound("ui_denied");
    return GM_OK;
}

// 0x800DA0E0
int gmfSBPlayUISoundChangeOption(gmThread* a_thread) {
    PlayUISound("ui_change");
    return GM_OK;
}

// 0x800DA110
// Has the level select module use the named object's camera
int gmfSBSetLSMRandomizeCamera(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (g_world != 0) {
        GameObject* camera = g_world->FindObject(name);
        SBGameScreen* screen = GetGameScreen();
        if (camera != 0 && screen != 0) {
            SBLevelSelectModule* module =
                static_cast<SBLevelSelectModule*>(screen->GetModule("LevelSelectModule"));
            if (module != 0) {
                GameObjectHandle ref = camera->m_handle;
                module->m_cameraHandle = ref;
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x800DA1D0
int gmfSBResetProfile(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    g_gameData->ResetProfile();
    return GM_OK;
}

// 0x800DA20C
int gmfSBClearProgressScores(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    for (int i = 0; i < 4; i++) {
        PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
        ClearScores(player);
    }
    return GM_OK;
}

// 0x800DA3CC
// Tells the loading screen the scripts are waiting, and pushes whether it has finished
int gmfIsLoadingScreenFinished(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        SBLoadingModule* loading =
            static_cast<SBLoadingModule*>(screen->GetModule("SBLoadingModule"));
        if (loading != 0) {
            loading->m_isLoadingScreenFinished = true;
            if (!loading->IsFadedOut()) {
                a_thread->PushInt(0);
                return GM_OK;
            }
        }
    }
    a_thread->PushInt(1);
    return GM_OK;
}

// 0x800DA4B4
// Pushes the loading screen's script object while it isn't finished
int gmfWaitOnLoadingScreenFinished(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        SBLoadingModule* loading =
            static_cast<SBLoadingModule*>(screen->GetModule("SBLoadingModule"));
        if (loading != 0 && !loading->IsFadedOut()) {
            a_thread->PushUser(loading->GetUserObject());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800DA580
int gmfSBSetCharacterSelectNumPlayers(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(players, 0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        SBCharSelectModule* select =
            static_cast<SBCharSelectModule*>(screen->GetModule("CharSelectModule"));
        if (select != 0) {
            select->m_characterSelectNumPlayers = players;
        }
    }
    return GM_OK;
}

// 0x800DA610
int gmfSBGetCharacterSelectNumPlayers(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    SBGameScreen* screen = GetGameScreen();
    if (screen != 0) {
        SBCharSelectModule* select =
            static_cast<SBCharSelectModule*>(screen->GetModule("CharSelectModule"));
        if (select != 0) {
            a_thread->PushInt(select->m_characterSelectNumPlayers);
        }
    }
    return GM_OK;
}

// 0x800DA6AC
int gmfSBIsMTapWarningRequired(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(0);
    return GM_OK;
}

gmFunctionEntry s_SBLib[] = {
    {"SBGetNumConnectedPads", gmfSBGetNumConnectedPads},
    {"SBDoesPadExist", gmfSBDoesPadExist},
    {"SBIsButtonDown", gmfSBIsButtonDown},
    {"SBIsSelectButtonPressed", gmfSBIsSelectButtonPressed},
    {"SBGetAnalogueMove", gmfSBGetAnalogueMove},
    {"SBSetPadRumble", gmfSBSetPadRumble},
    {"SBSetPadPlayback", gmfSBSetPadPlayback},
    {"SBPadPlayback", gmfSBPadPlayback},
    {"SBGetMusicVolume", gmfSBGetMusicVolume},
    {"SBSetMusicVolume", gmfSBSetMusicVolume},
    {"SBGetSFXVolume", gmfSBGetSFXVolume},
    {"SBSetSFXVolume", gmfSBSetSFXVolume},
    {"SBGetSoundStereo", gmfSBGetSoundStereo},
    {"SBSetSoundStereo", gmfSBSetSoundStereo},
    {"SBGetPadRumbleEnabled", gmfSBGetPadRumbleEnabled},
    {"SBSetPadRumbleEnabled", gmfSBSetPadRumbleEnabled},
    {"SBApplyDeviceProfile", gmfSBApplyDeviceProfile},
    {"SBApplySoundSettings", gmfSBApplySoundSettings},
    {"SBApplyGamePadSettings", gmfSBApplyGamePadSettings},
    {"SBNewGame", gmfSBNewGame},
    {"SBLoadGame", gmfSBLoadGame},
    {"SBSaveGame", gmfSBSaveGame},
    {"SBSetCurrentProfileType", gmfSBSetCurrentProfileType},
    {"SBGetCurrentProfileType", gmfSBGetCurrentProfileType},
    {"SBPushGameIndex", gmfSBPushGameIndex},
    {"SBSetLastGameIndex", gmfSBSetLastGameIndex},
    {"SBGetLastGameIndex", gmfSBGetLastGameIndex},
    {"SBGetGameSceneIndex", gmfSBGetGameSceneIndex},
    {"SBSetLastGroupIndex", gmfSBSetLastGroupIndex},
    {"SBGetLastGroupIndex", gmfSBGetLastGroupIndex},
    {"SBGetGameGroupCount", gmfSBGetGameGroupCount},
    {"SBGetStoryGameGroupCount", gmfSBGetStoryGameGroupCount},
    {"SBGetTotalGameCount", gmfSBGetTotalGameCount},
    {"SBAddGameGroup", gmfSBAddGameGroup},
    {"SBAddStoryModeGameGroup", gmfSBAddStoryModeGameGroup},
    {"SBIsUnlocked", gmfSBIsUnlocked},
    {"SBUnlock", gmfSBUnlock},
    {"SBGetUnlockedCount", gmfSBGetUnlockedCount},
    {"SBUnlockGroup", gmfSBUnlockGroup},
    {"SBIsBronze", gmfSBIsBronze},
    {"SBAwardBronze", gmfSBAwardBronze},
    {"SBGetBronzeCount", gmfSBGetBronzeCount},
    {"SBIsSilver", gmfSBIsSilver},
    {"SBAwardSilver", gmfSBAwardSilver},
    {"SBGetSilverCount", gmfSBGetSilverCount},
    {"SBIsGold", gmfSBIsGold},
    {"SBAwardGold", gmfSBAwardGold},
    {"SBGetGoldCount", gmfSBGetGoldCount},
    {"SBIsLevelGoldUnlocked", gmfSBIsLevelGoldUnlocked},
    {"SBIsLevelUnlocked", gmfSBIsLevelUnlocked},
    {"SBUnlockLevel", gmfSBUnlockLevel},
    {"SBUnlockMovieMaker", gmfSBUnlockMovieMaker},
    {"SBSetPlayThruType", gmfSBSetPlayThruType},
    {"SBIsPlayThruTypeBronze", gmfSBIsPlayThruTypeBronze},
    {"SBIsPlayThruTypeSilver", gmfSBIsPlayThruTypeSilver},
    {"SBIsPlayThruTypeGold", gmfSBIsPlayThruTypeGold},
    {"SBIsMYOMovieUnlocked", gmfSBIsMYOMovieUnlocked},
    {"SetFSMState", gmfSetFSMState},
    {"SBSetState", gmfSBSetState},
    {"SBStopLevelModule", gmfSBStopLevelModule},
    {"SBEndTieBreak", gmfSBEndTieBreak},
    {"SBIsTieBreakerPlayedAsAudition", gmfSBIsTieBreakerPlayedAsAudition},
    {"SBShowFinalUnlockScreen", gmfSBShowFinalUnlockScreen},
    {"SBResetAndSetBootMode", gmfSBResetAndSetBootMode},
    {"SBResetFrameWorkLoadLevel", gmfSBResetFrameWorkLoadLevel},
    {"SBGetSceneIndexFromSceneCode", gmfSBGetSceneIndexFromSceneCode},
    {"SBIsMenuModeInTitleState", gmfSBIsMenuModeInTitleState},
    {"SBIsMenuModeInTrailerState", gmfSBIsMenuModeInTrailerState},
    {"SBMenuModeIsTitleModuleIdle", gmfSBMenuModeIsTitleModuleIdle},
    {"SBGetLocalizedPlayerName", gmfSBGetLocalizedPlayerName},
    {"SBGetStoryModePlayerProfileSafeName", gmfSBGetStoryModePlayerProfileSafeName},
    {"SBGetStoryModePlayerProfilePadIndex", gmfSBGetStoryModePlayerProfilePadIndex},
    {"SBSetStoryModePadIndexByProfileIndex", gmfSBSetStoryModePadIndexByProfileIndex},
    {"SBIsPostTripletFirstPlay", gmfSBIsPostTripletFirstPlay},
    {"SBGetE3Mode", gmfSBGetE3Mode},
    {"GetLanguage", gmfGetLanguage},
    {"SBResetFEEntryPoint", gmfSBResetFEEntryPoint},
    {"SBIsFEEntryPointTitle", gmfSBIsFEEntryPointTitle},
    {"SBIsFEEntryPointLevelSelect", gmfSBIsFEEntryPointLevelSelect},
    {"SBIsFEEntryPointCharSelect", gmfSBIsFEEntryPointCharSelect},
    {"SBIsFEEntryPointRewards", gmfSBIsFEEntryPointRewards},
    {"SBIsFEEntryPointOutroCutScene", gmfSBIsFEEntryPointOutroCutScene},
    {"SBIsFEEntryPointBonuses", gmfSBIsFEEntryPointBonuses},
    {"SBIsFEEntryPointCredits", gmfSBIsFEEntryPointCredits},
    {"SBIsFEEntryPointContinueStoryMode", gmfSBIsFEEntryPointContinueStoryMode},
    {"SBIsFEEntryPointMMovie", gmfSBIsFEEntryPointMMovie},
    {"SBSetFEEntryPoint", gmfSBSetFEEntryPoint},
    {"SBGetFEEntryPoint", gmfSBGetFEEntryPoint},
    {"SBGotoFEEntryPoint", gmfSBGotoFEEntryPoint},
    {"SBHasHermitRoleBeenAwarded", gmfSBHasHermitRoleBeenAwarded},
    {"SBHasCurrentRoleBeenAwarded", gmfSBHasCurrentRoleBeenAwarded},
    {"SBDoCodeEntry", gmfSBDoCodeEntry},
    {"SBPlayUISoundAccept", gmfSBPlayUISoundAccept},
    {"SBPlayUISoundCancel", gmfSBPlayUISoundCancel},
    {"SBPlayUISoundDenied", gmfSBPlayUISoundDenied},
    {"SBPlayUISoundChangeOption", gmfSBPlayUISoundChangeOption},
    {"SBSetLSMRandomizeCamera", gmfSBSetLSMRandomizeCamera},
    {"SBResetProfile", gmfSBResetProfile},
    {"SBClearProgressScores", gmfSBClearProgressScores},
    {"IsLoadingScreenFinished", gmfIsLoadingScreenFinished},
    {"WaitOnLoadingScreenFinished", gmfWaitOnLoadingScreenFinished},
    {"SBSetCharacterSelectNumPlayers", gmfSBSetCharacterSelectNumPlayers},
    {"SBGetCharacterSelectNumPlayers", gmfSBGetCharacterSelectNumPlayers},
    {"SBIsMTapWarningRequired", gmfSBIsMTapWarningRequired},
};

// 0x800DA6FC
// Registers every library of script functions
void BindSBLib(gmMachine* a_machine) {
    BindCookieLib(a_machine);
    BindPlayerObjectLib(a_machine);
    BindSBLevelLib(a_machine);
    BindTextLib(a_machine);
    BindClimbRopeLib(a_machine);
    BindWindFollowerLib(a_machine);
    BindWindLib(a_machine);
    BindFlashInstanceLib(a_machine);
    BindDisplayModuleLib(a_machine);
    BindFMVLib(a_machine);
    BindSBGameGroupLib(a_machine);
    a_machine->RegisterLibrary(s_SBLib, ARRAY_SIZE(s_SBLib), NULL);
}
