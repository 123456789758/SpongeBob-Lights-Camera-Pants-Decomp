#ifndef GAME_SBTALLYMODULE_H
#define GAME_SBTALLYMODULE_H

// The file name is made up (the original's isn't known).
// The tally screen: the game's "Tally" module, which shows the players' scores after a mini-game
// and the screens that follow. The names are made up; unknown things keep their address names.

#include "game/ui/SBHUDisplayModule.h"

class TextWidget;
class TextureWidget;
class MenuTreeWidget;
class SoundInstance;
class PlayerRecord;
class FlashInstance;
class SBFSMDisplayModule;

// One player's column of the tally
struct TallyColumn {
    // 0x80260914
    TallyColumn() {
        m_column = 0;
        m_head = 0;
        m_score = 0;
        m_bars[0] = 0;
        m_bars[1] = 0;
        m_bars[2] = 0;
        m_name = 0;
        m_isPlaceShown = false;
        m_shownScore = 0.0f;
    }

    /* 0x00 */ Widget* m_column;
    /* 0x04 */ TextureWidget* m_head;  // the character's head
    /* 0x08 */ TextWidget* m_score;
    /* 0x0C */ TextureWidget* m_bars[3];  // stacked, one per part of the score
    /* 0x18 */ TextWidget* m_name;
    /* 0x1C */ bool m_isPlaceShown;  // whether the head shows the place yet
    /* 0x20 */ int m_place;  // 0 first, 3 last; picks the head's frame
    /* 0x24 */ float m_shownScore;  // counts up to the score
};

// The tally screen's widgets
struct TallyWidgets {
    TallyWidgets() {
        m_winnerHead = 0;
        m_winnerName = 0;
        m_winnerMessage = 0;
        m_confetti = 0;
        m_layout = 0;
        m_previousLayoutName = "";
        m_fullBackground = 0;
        m_board = 0;
        m_title = 0;
        m_goalBar = 0;
        m_unlockMessage = 0;
        m_tieMessage = 0;
        m_role = 0;
        m_rolePoints = 0;
    }

    /* 0x00 */ TallyColumn m_columns[4];  // one per player
    /* 0xA0 */ DisplayLayout* m_layout;   // the tally screen
    /* 0xA4 */ String m_previousLayoutName;  // the screen shown before the tally
    /* 0xA8 */ TextureWidget* m_fullBackground;
    /* 0xAC */ TextureWidget* m_board;
    /* 0xB0 */ TextureWidget* m_goalBar;
    /* 0xB4 */ TextWidget* m_role;
    /* 0xB8 */ TextWidget* m_rolePoints;
    /* 0xBC */ TextWidget* m_title;
    /* 0xC0 */ TextWidget* m_unlockMessage;
    /* 0xC4 */ TextWidget* m_tieMessage;
    /* 0xC8 */ TextureWidget* m_winnerHead;
    /* 0xCC */ TextWidget* m_winnerName;
    /* 0xD0 */ TextWidget* m_winnerMessage;
    /* 0xD4 */ FlashInstance* m_confetti;  // the confetti movie
};

// The menu after the game
struct TallyMenu {
    TallyMenu() {
        m_tree = 0;
        m_items[0] = 0;
        m_items[1] = 0;
        m_items[2] = 0;
    }

    /* 0x00 */ MenuTreeWidget* m_tree;
    /* 0x04 */ Widget* m_items[3];  // play again, choose another, exit
};

// The tally screen
class SBTallyModule : public Module {
public:
    // m_state
    enum {
        STATE_START,
        STATE_COUNT_GAME,    // counting this game's scores up
        STATE_COUNT_DONE,    // picks what follows the count
        STATE_COUNT_TOTALS,  // counting the totals of the group's games up
        STATE_SAVE,
        STATE_UNLOCK,  // the unlock screen
        STATE_WINNER,
        STATE_MENU,
        STATE_LEAVE,
    };
    // The menu's items
    enum { MENU_PLAY_AGAIN, MENU_CHOOSE_ANOTHER, MENU_EXIT };

    SBTallyModule();
    virtual ~SBTallyModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    // 0x80260944
    virtual bool Draw(float a_dt) { return true; }
    virtual bool Stop();

    // A player's score in up to three parts; returns the total
    float GetScores(PlayerRecord* a_player, float* a_first, float* a_second, float* a_third);
    // The best score among the players; keeps its player's name in m_winner
    float FindBestScore();
    // Counts a column up to the score; false once it's there
    bool CountUp(float a_dt, float a_max, float a_first, float a_second, float a_third,
                 int a_column, bool a_skip);
    void SetState(int a_state);
    // Story mode won: gives the best player the hermit role and unlocks a game
    void AwardHermitRole();
    void UpdateSave(float a_dt);
    void UpdateSaveIcon(float a_dt);
    bool CreateSaveScreens();
    void ShowSaveIcon(bool a_show);
    void SetSaveIconFrame(float a_time);
    void UpdateMenu(float a_dt);
    bool CreateMenu();
    void UpdateUnlockScreen(float a_dt);
    bool CreateUnlockScreen();
    void UpdateWinner(float a_dt);
    bool CreateWinner();
    // The module that saves the game
    SBFSMDisplayModule* GetFSMDisplay() const;
    void StartSave();
    // Goes on after saving
    void GoToNext();
    // Leaves for the next game, or for the given screen
    void LeaveForNext();
    void LeaveFor(int a_screen);
    // The menu's choices
    static void OnMenuPlayAgain(void* a_data);
    static void OnMenuChooseAnother(void* a_data);
    static void OnMenuExit(void* a_data);
    void DoMenuChoice(int a_choice);
    // Sets the widgets up for this game's scores, for the totals and for the winner
    void ResetForGame();
    void ResetForTotals();
    void ResetForWinner();
    // Shows and hides the tally
    void Show();
    void Hide();
    // Sets which message tells of a new medal (0 or 1)
    void SetUnlockMessage(int a_kind);
    // Places the players by this game's scores or by their totals
    void SetPlaces(bool a_thisGame);
    // The counting sound; stopping it can play a sting (the final one after the totals)
    void StartCountSound();
    void StopCountSound(bool a_sting, bool a_isFinal);
    void PlayWinnerLine();
    // Works out what comes after this game
    void DecideNext();
    // Whether the current game can be played with the picked profile as an audition
    bool IsAudition();

    /* 0x18 */ int m_state;
    /* 0x1C */ int m_step;  // in STATE_COUNT_TOTALS: 0 wait, 1 show the goal, 2 count
    /* 0x20 */ bool m_isCounted;  // the counting is done
    /* 0x21 */ bool m_isSkipping;  // a button was pressed to skip
    /* 0x22 */ bool m_isSaving;
    /* 0x24 */ float m_timer;
    /* 0x28 */ SBHUDisplayModule* m_hud;  // the HUD
    /* 0x2C */ TallyWidgets m_widgets;
    /* 0x104 */ DisplayLayout* m_saveScreen;
    /* 0x108 */ DisplayLayout* m_saveBackground;
    /* 0x10C */ bool m_isFadingIn;
    /* 0x110 */ DisplayLayout* m_menuScreen;
    /* 0x114 */ DisplayLayout* m_menuBackground;
    /* 0x118 */ int unk118;  // set to 0, never read
    /* 0x11C */ TallyMenu m_menu;
    /* 0x12C */ bool m_isMenuNew;
    /* 0x130 */ DisplayLayout* m_unlockScreen;
    /* 0x134 */ DisplayLayout* m_unlockBackground;
    /* 0x138 */ TextWidget* m_unlockTitle;
    /* 0x13C */ TextWidget* m_unlockText;
    /* 0x140 */ bool m_isUnlockScreenNew;
    /* 0x144 */ int m_saveState;  // the save's progress: 1 saving, 2 done
    /* 0x148 */ SoundInstance* m_countSound;
    /* 0x14C */ bool m_isTieBreakOver;  // the tie break is over
    /* 0x150 */ String m_tieBreakWinner;  // who won the tie break
    /* 0x154 */ int m_unlockMessageKind;  // -1 for no message
    /* 0x158 */ bool m_playsWinnerLine;  // whether to play the winner's line
    /* 0x15C */ String m_winner;  // the winner's character name
    /* 0x160 */ bool m_isWinnerNew;
    /* 0x164 */ int m_nextScreen;
    /* 0x168 */ bool m_isGroupOver;  // the group's last game was played
    /* 0x169 */ bool m_isSaveIconMade;
    /* 0x16C */ float m_saveTime;  // drives the save icon's animation
    /* 0x170 */ float m_busyTime;  // drives the save icon's blinking
    /* 0x174 */ bool m_showsUnlockScreen;  // whether to show the unlock screen after saving
    /* 0x175 */ bool m_isAudition;
    /* 0x178 */ int unk178;  // set to -1, never read
    /* 0x17C */ bool m_isTied;
    /* 0x180 */ int unk180;  // set to -1, never read
};

#endif
