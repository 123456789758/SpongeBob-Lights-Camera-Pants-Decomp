#ifndef GAME_SBINGAMEPAUSEMODULE_H
#define GAME_SBINGAMEPAUSEMODULE_H

// The file name is made up (the original's isn't known).
// The pause menu. Its name follows the module name "InGamePause"; the names are made up, and unknown
// things keep their address names.

#include "game/rendering/PrimitivePasses.h"
#include "game/menus/SBLoadingModule.h"
#include "game/ui/widgets/MenuTreeWidget.h"

class TextWidget;
class SBInGamePauseModule;

// Which item a confirm callback is for
struct PauseMenuConfirmData {
    /* 0x00 */ SBInGamePauseModule* m_menu;
    /* 0x04 */ int m_item;
};

struct PauseMenuItem {
    /* 0x00 */ unsigned int m_textId;
    /* 0x04 */ unsigned int m_promptId;
    /* 0x08 */ void (*m_onSelect)(void* a_data);
    /* 0x0C */ void (*m_onConfirm)(void* a_data);  // only if it's confirmed first
    /* 0x10 */ Widget* m_widget;
    /* 0x14 */ PauseMenuConfirmData m_confirmData;
};

// The menu buttons pressed, repeating a held direction
struct PauseMenuInput {
    enum {
        UP = 1,
        DOWN = 2,
        LEFT = 4,
        RIGHT = 8,
        SELECT = 0x2000,
        START = 0x8000,
        BACK = 0x10000,
    };

    void Clear() {
        m_pressed = 0;
        m_isHeld[0] = false;
        m_isHeld[1] = false;
        m_isHeld[2] = false;
        m_isHeld[3] = false;
        m_repeatTime = 0.0f;
    }
    bool Read(float a_dt, int a_port, int a_mask);
    bool IsDown(unsigned int a_button) const { return m_pressed & a_button ? true : false; }

    /* 0x00 */ unsigned int m_pressed;
    /* 0x04 */ bool m_isHeld[4];       // up, down, left, right
    /* 0x08 */ float m_repeatTime;
};

struct PauseMenuPage {
    PauseMenuItem& GetItem(unsigned int a_index) { return m_items.m_data[a_index]; }

    /* 0x00 */ DisplayLayout* m_layout;
    /* 0x04 */ Widget* m_fullBackground;
    /* 0x08 */ Widget* m_panel;
    /* 0x0C */ MenuTreeWidget* m_tree;  // the items
    /* 0x10 */ TextWidget* m_heading;
    /* 0x14 */ Array<PauseMenuItem> m_items;
};

// The prompt that confirms an item
struct PauseMenuPrompt {
    /* 0x00 */ DisplayLayout* m_layout;
    /* 0x04 */ Widget* m_fullBackground;
    /* 0x08 */ Widget* m_panel;
    /* 0x0C */ TextWidget* m_question;
    /* 0x10 */ TextWidget* m_yes;
    /* 0x14 */ TextWidget* m_no;
    /* 0x18 */ TextWidget* m_heading;
    /* 0x1C */ MenuTreeWidget* m_tree;  // yes and no
};

class SBInGamePauseModule : public Module {
public:
    // Which items it has
    enum { ITEMS_STORY, ITEMS_AUDITION, ITEMS_TOURNAMENT, ITEMS_BONUS };

    SBInGamePauseModule();
    virtual ~SBInGamePauseModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();

    // The screen it's a system of
    LevelScreenBase* GetGameScreen() { return reinterpret_cast<LevelScreenBase*>(m_list); }

    bool CreatePrompt();
    void fn_801FEC14();  // empty
    // Open and close the menu
    void Open();
    void Close();
    void ResetPadMask();  // puts the pad mask back to 4
    void AskToConfirm(int a_item);
    void ClosePrompt();
    void SetConfirmItem(int a_item);
    void FitPanel();  // to what's shown
    void SetInputLayout(DisplayLayout* a_screen);
    void AddItems(int a_itemSet);
    void AddItem(unsigned int a_textId, void (*a_onSelect)(void*)) {
        PauseMenuItem item;
        item.m_textId = 0;
        item.m_promptId = 0;
        item.m_onSelect = 0;
        item.m_onConfirm = 0;
        item.m_widget = 0;
        item.m_confirmData.m_menu = 0;
        item.m_confirmData.m_item = 0;
        item.m_textId = a_textId;
        item.m_onSelect = a_onSelect;
        item.m_widget = 0;
        m_page.m_items.Add(item);
    }
    // An item that's confirmed first
    void AddItem(unsigned int a_textId, unsigned int a_promptId, void (*a_onSelect)(void*),
                 void (*a_onConfirm)(void*)) {
        PauseMenuItem item;
        item.m_textId = 0;
        item.m_promptId = 0;
        item.m_onSelect = 0;
        item.m_onConfirm = 0;
        item.m_widget = 0;
        item.m_confirmData.m_menu = 0;
        item.m_confirmData.m_item = 0;
        item.m_textId = a_textId;
        item.m_promptId = a_promptId;
        item.m_onSelect = a_onSelect;
        item.m_onConfirm = a_onConfirm;
        item.m_widget = 0;
        m_page.m_items.Add(item);
    }

    /* 0x18 */ PauseMenuPage m_page;
    /* 0x3C */ PauseMenuPrompt m_prompt;
    /* 0x5C */ PauseMenuInput m_input;
    /* 0x68 */ int m_itemSet;            // ITEMS_...
    /* 0x6C */ SBHUDisplayModule* m_hud;  // the HUD
    /* 0x70 */ int m_confirmItem;        // -1 if none
    /* 0x74 */ int m_port;                // the controller's port
    /* 0x78 */ bool m_isJustOpened;
    /* 0x7C */ int m_padMask;
    /* 0x80 */ bool unk80;     // set to false, never read
    /* 0x81 */ bool unk81;     // set to false, never read
    /* 0x82 */ bool unk82;     // set to false, never read
    /* 0x83 */ bool unk83;     // set to false, never read
    /* 0x84 */ char unk84[4];  // never used
};

// The items' callbacks
void OnConfirmItem(void* a_data);
void OnRestart(void* a_screen);
void OnChooseAnotherAudition(void* a_screen);
void OnResume(void* a_screen);
void OnQuitToFrontEnd(void* a_screen);
void OnQuitToRewards(void* a_screen);
void OnPromptNo(void* a_menu);

#endif
