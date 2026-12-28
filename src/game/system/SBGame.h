#ifndef GAME_SBGAME_H
#define GAME_SBGAME_H

// The file name is made up (the original's isn't known).
// The game's start-up and top level state (SBGame.cpp): the mini-game and character tables,
// the screens' base and the menu navigation. The names are made up; unknown things keep their
// address names.

#include "engine/macros.h"
#include "engine/world/LevelModule.h"
#include "engine/input/Input.h"

// The menus' buttons: bit numbers in MenuNav::m_pressed, and the game's actions on a pad
enum {
    MENU_UP = 0,
    MENU_DOWN = 1,
    MENU_LEFT = 2,
    MENU_RIGHT = 3,
    MENU_START = 10,         // Start
    MENU_SKIP_VERSUS = 12,   // Start: skips the versus screen
    MENU_SELECT = 13,        // A
    MENU_SKIP_MOVIES = 15,   // Start: skips the movies
    MENU_BACK = 16,          // B
    MENU_SCOUT = 17          // X
};

// The face buttons' actions, after the scripts' names for them
enum {
    ACTION_B_FA = 4,  // A
    ACTION_B_FB = 5,  // Y
    ACTION_B_FC = 6,  // B
    ACTION_B_FD = 7   // X
};

// The menus' navigation from the pads
struct MenuNav {
    MenuNav();
    // Whether the button was pressed, ignoring the input lock
    bool IsPressedIgnoringLock(int a_bit) {
        int oldLock = m_inputLock;
        m_inputLock = INPUT_GAME;
        bool pressed = IsPressed(a_bit);
        m_inputLock = oldLock;
        return pressed;
    }
    bool IsPressed(int a_bit) {
        if (!m_isEnabled) {
            return false;
        }
        return (m_pressed >> a_bit) & 1;
    }
    // The same, compiled as a mask test
    bool IsBitSet(int a_bit) { return m_isEnabled ? (m_pressed & (1 << a_bit)) != 0 : false; }
    void SetPadRead(int a_pad, bool a_isOn) {
        if (a_pad >= 0 && a_pad < ARRAY_SIZE(m_isPadRead)) {
            m_isPadRead[(unsigned int)a_pad] = a_isOn;
        }
    }

    /* 0x00 */ int m_pressed;   // bit per button pressed this frame (1 << MENU_)
    /* 0x04 */ float m_repeatTime;
    /* 0x08 */ float m_debounceTime;
    /* 0x0C */ int m_inputLock;   // the INPUT_ mask the pads are asked with
    /* 0x10 */ unsigned char m_direction;  // the direction (1 up, 2 down, 3 left, 4 right)
    /* 0x11 */ bool m_isPadRead[4];
    /* 0x15 */ bool m_isEnabled;  // whether input is read
    /* 0x16 */ bool m_isCameraBlendIgnored;  // read even while the camera blends
};
extern MenuNav g_menuNav;

// The demo: whether it's running, cut short, and how long it has run
extern bool g_isDemo;
extern bool g_isDemoCutShort;
extern float g_demoTime;

// The screens' base: a list of modules
class Screen : public ModuleList {
public:
    Screen() { m_isActive = true; }
    // 0x800C8D3C
    virtual ~Screen() {}
    virtual int GetOwnSlot() = 0;

    /* 0x0C */ bool m_isActive;  // the game loop updates and draws it only while this is set
};

// A mini-game's table entry: its level name, text ids, HUD texture and sound
struct MiniGameInfo {
    /* 0x00 */ char m_id[0x20];
    /* 0x20 */ char m_nameTextId[0x40];
    /* 0x60 */ char m_helpTextId[0x20];
    /* 0x80 */ char m_instructionsTextId[0x20];
    /* 0xA0 */ char m_descriptionTextId[0x20];
    /* 0xC0 */ char m_hudTexture[0x20];
    /* 0xE0 */ int m_hasMultiCharacter;
    /* 0xE4 */ int m_hasTally;
    /* 0xE8 */ float unkE8;  // 0 or 0.5 in the table, never read
    /* 0xEC */ int m_teamConfiguration;
    /* 0xF0 */ char m_selectSound[0x20];
};

// A character the players can pick: its name, name text id and select screen texture
struct CharacterInfo {
    /* 0x00 */ char m_name[0x40];
    /* 0x40 */ char m_nameTextId[0x20];
    /* 0x60 */ char m_cssTexture[0x20];
};

// A cut scene character: its name, the text ids of its role, location and host, and its cut scene
struct CutSceneCharacter {
    /* 0x00 */ char m_name[0x20];
    /* 0x20 */ char m_roleNameTextId[0x20];
    /* 0x40 */ char m_locationNameTextId[0x20];
    /* 0x60 */ char m_hostNameTextId[0x20];
    /* 0x80 */ char m_cutScene[0x60];
};

// The mini-game, character and cut scene character tables; indices by name are -1 if none
MiniGameInfo* GetMiniGame(int a_index);
int GetMiniGameIndex(const char* a_name);
int GetMiniGameCount();
CharacterInfo* GetCharacter(int a_index);
int GetCharacterCount();
int GetCharacterIndex(const char* a_name);
CutSceneCharacter* GetCutSceneCharacter(int a_index);
int GetCutSceneCharacterCount();

// Plays an interface sound
void PlayUISound(const char* a_name);
void PlayUISoundByIndex(int a_index);

bool InitGameData();
void StepGame(float a_dt);
void ShutdownGameData();

// Screens and level files
bool SwitchScreen(int a_slot);
bool LoadLevelFiles(int a_level);
bool UnloadLevelFiles();
bool LoadLevelData(int a_level);

bool UpdateMenuNav(MenuNav* a_nav, float a_dt);

// NewGame resets the unlocks before saving
bool NewGame();
bool LoadGame();
bool SaveGame();

// The save screen's message, and showing the save screen
void SetSaveMessage(int a_game);
void ShowSaveMenu(int a_game);

// Whether a demo is running
bool IsDemoRunning(bool a_all);

void GetLocalizedPlayerName(const char* a_name, char* a_out);

// The language: the text with id 997-1 in the boot file (empty until read)
const char* GetLanguage();
void SetLanguage(const char* a_code);

// IsTieBreaker: whether it's a tie breaker
bool IsBonusGame(const char* a_name);
bool IsTieBreaker(const char* a_name);

#endif
