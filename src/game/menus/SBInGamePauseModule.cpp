// The file name is made up (the original's isn't known).
// The pause menu: its items, the prompt that confirms them, its input and what each item does. The
// names are made up, and unknown things keep their address names.

#include "game/menus/SBInGamePauseModule.h"
#include "game/system/SBGameGroup.h"
#include "game/system/GameMain.h"
#include "game/system/SBGame.h"
#include "game/ui/OverlayLayout.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include <stdio.h>
#if QUICK_MENU_SCROLLING
#include "game/menus/QuickMenuScrolling.h"
#endif

#pragma explicit_zero_data on

extern int g_frontEndEntryPoint;  // SBGame.cpp

int g_pauseMinEntryPoint = 0;
int g_pauseMaxEntryPoint = 10;
const char* g_blackTextureName = "tex_fe_blacksolid";
// The background's fade
extern const float g_menuBackgroundAlpha = 0.7f;
extern const float g_menuBackgroundFadeTime = 0.5f;
float g_minPageHeight = 0.01f;
float g_maxPageHeight = 1.0f;
float g_minPromptHeight = 0.01f;
float g_maxPromptHeight = 1.0f;

static const float s_pagePanelUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const float s_promptPanelUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const int s_white[3] = {255, 255, 255};
static const int s_yellow[3] = {255, 242, 0};

inline int ClampEntryPoint(int a_entryPoint, const int& a_min, const int& a_max) {
    if (a_entryPoint < a_min) {
        return a_min;
    }
    if (a_entryPoint > a_max) {
        return a_max;
    }
    return a_entryPoint;
}

// 0x801FD298
String TextIdToString(unsigned int a_id) {
    String name;
    name.Format("%d-%d", a_id >> 16, a_id & 0xFFFF);
    return name;
}

// 0x801FD310
void SBInGamePauseModule::AddItems(int a_itemSet) {
    switch (a_itemSet) {
    case ITEMS_STORY:
        AddItem(0x3E70133, OnResume);
        AddItem(0x3E7012D, 0x3E70136, OnConfirmItem, OnRestart);
        AddItem(0x3E70134, 0x3E70135, OnConfirmItem, OnQuitToFrontEnd);
        break;
    case ITEMS_AUDITION:
    case ITEMS_TOURNAMENT:
        AddItem(0x3E70133, OnResume);
        AddItem(0x3E7012D, 0x3E70136, OnConfirmItem, OnRestart);
        if (a_itemSet == ITEMS_AUDITION) {
            AddItem(0x3E7015E, 0x3E70160, OnConfirmItem, OnChooseAnotherAudition);
        }
        AddItem(0x3E70130, 0x3E70139, OnConfirmItem, OnQuitToFrontEnd);
        break;
    case ITEMS_BONUS:
        AddItem(0x3E70132, OnQuitToRewards);
        break;
    }
}

// 0x801FD934
SBInGamePauseModule::SBInGamePauseModule() {
    m_page.m_layout = 0;
    m_page.m_panel = 0;
    m_page.m_tree = 0;
    m_page.m_items.Resize(0);
    m_prompt.m_layout = 0;
    m_prompt.m_panel = 0;
    m_prompt.m_question = 0;
    m_prompt.m_yes = 0;
    m_prompt.m_no = 0;
    m_input.Clear();
    m_padMask = INPUT_GAME;
    m_itemSet = ITEMS_STORY;
    m_confirmItem = -1;
    m_port = -1;
}

// 0x801FDA2C
SBInGamePauseModule::~SBInGamePauseModule() {
}

// 0x801FDAC4
bool SBInGamePauseModule::Start() {
    unk80 = false;
    unk81 = false;
    unk82 = false;
    unk83 = false;
    m_page.m_layout = new DisplayLayout("PauseMenu");
    if (m_page.m_layout == 0) {
        return false;
    }
    m_page.m_layout->m_displayModule = m_hud;
    m_page.m_layout->m_enterTransition = 1;
    m_page.m_layout->m_exitTransition = 2;
    m_page.m_layout->m_justify = JT_MIDDLE_CENTER;

    m_page.m_fullBackground = m_page.m_layout->AddWidget("FullBackground", WT_TEXTURE, -1);
    if (m_page.m_fullBackground == 0) {
        return false;
    }
    static_cast<TextureWidget*>(m_page.m_fullBackground)->SetTexture(g_blackTextureName);
    static_cast<TextureWidget*>(m_page.m_fullBackground)->SetTextureUV(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    m_page.m_fullBackground->m_justify = JT_MIDDLE_CENTER;
    m_page.m_fullBackground->SetPosition(0.5f, 0.5f, 0.0f, 3);
    Vector2 backgroundSize;
    backgroundSize.x = 1.4f;
    backgroundSize.y = 1.4f;
    m_page.m_fullBackground->SetExtents(&backgroundSize);
    m_page.m_fullBackground->SetAlpha(0.0f, 0.0f);
    m_page.m_fullBackground->m_useLayout = false;
    m_page.m_fullBackground->Init();
    m_page.m_fullBackground->Update(0.0f);

    m_page.m_panel = m_page.m_layout->AddWidget("Background", WT_TEXTURE, -1);
    if (m_page.m_panel == 0) {
        return false;
    }
    static_cast<TextureWidget*>(m_page.m_panel)->SetTexture("tx8_fe_character_square");
    static_cast<TextureWidget*>(m_page.m_panel)->SetTextureUV(
        s_pagePanelUv[0], s_pagePanelUv[1], s_pagePanelUv[2], s_pagePanelUv[3], 0.0f, 3);
    m_page.m_panel->m_justify = JT_MIDDLE_CENTER;
    m_page.m_panel->SetPosition(0.5f, 0.5f, 0.0f, 3);
    m_page.m_panel->m_useLayout = false;
    Vector2 panelSize;
    panelSize.x = 0.75f;
    panelSize.y = 0.75f;
    m_page.m_panel->SetExtents(&panelSize);

    m_page.m_heading = static_cast<TextWidget*>(
        m_page.m_layout->AddWidget("pauseMenuHeadingText", WT_TEXT, -1));
    m_page.m_heading->SetPosition(0.5f, 0.5f, 0.0f, 3);
    m_page.m_heading->SetFont("sbtallytitle.fon");
    m_page.m_heading->SetTextId("999-354");
    m_page.m_heading->m_justify = JT_BOTTOM_CENTER;
    m_page.m_heading->m_useLayout = false;
    SetHiddenColor(m_page.m_heading, s_yellow);

    m_page.m_tree = static_cast<MenuTreeWidget*>(m_page.m_layout->AddWidget("Menu", WT_MENU_TREE, -1));
    int screen = GetCurrentLevel();
    if (screen == GetMiniGameIndex("mg_1004") || screen == GetMiniGameIndex("mg_1005") ||
        screen == GetMiniGameIndex("mg_1007")) {
        m_itemSet = ITEMS_BONUS;
    } else {
        switch (g_gameData->m_profileType) {
        case 0:
            m_itemSet = ITEMS_STORY;
            break;
        case 1:
            m_itemSet = ITEMS_TOURNAMENT;
            break;
        case 2:
            m_itemSet = ITEMS_AUDITION;
            break;
        }
    }
    AddItems(m_itemSet);

    int count = m_page.m_items.m_size;
    for (int i = 0; i < count; i++) {
        String number;
        number.Format("%d", i);
        TextWidget* item = static_cast<TextWidget*>(
            m_page.m_layout->AddWidget(String("item_") + number, WT_TEXT, -1));
        item->SetFont("sbpausemenu.fon");
        item->SetTextId(TextIdToString(m_page.GetItem(i).m_textId));
        item->m_justify = JT_MIDDLE_CENTER;
        m_page.m_tree->FindOrAddState(item);
        m_page.m_tree->SetOnEnter(item, MenuCallback(DefaultOnWidgetFocus, item));
        m_page.m_tree->SetOnLeave(item, MenuCallback(DefaultOnWidgetLoseFocus, item));
        if (i > 0) {
            Widget* previous = m_page.GetItem(i - 1).m_widget;
            m_page.m_tree->SetBranch(previous, 3, item);
            m_page.m_tree->SetBranch(item, 2, previous);
        }
        m_page.GetItem(i).m_widget = item;
        if (m_page.GetItem(i).m_onConfirm == 0) {
            m_page.m_tree->SetOnConfirm(m_page.GetItem(i).m_widget,
                                        MenuCallback(m_page.GetItem(i).m_onSelect, GetGameScreen()));
        } else {
            m_page.GetItem(i).m_confirmData.m_menu = this;
            m_page.GetItem(i).m_confirmData.m_item = i;
            m_page.m_tree->SetOnConfirm(m_page.GetItem(i).m_widget,
                                        MenuCallback(m_page.GetItem(i).m_onSelect, &m_page.GetItem(i).m_confirmData));
        }
    }
    m_page.m_tree->SetBranch(m_page.GetItem(0).m_widget, 2, m_page.GetItem(count - 1).m_widget);
    m_page.m_tree->SetBranch(m_page.GetItem(count - 1).m_widget, 3, m_page.GetItem(0).m_widget);
    m_page.m_layout->Init();
    m_page.m_tree->CallAllOnLeave();
    m_page.m_tree->GoTo(m_page.GetItem(0).m_widget);
    CreatePrompt();
    return true;
}

// 0x801FE220
bool SBInGamePauseModule::CreatePrompt() {
    m_prompt.m_layout = new DisplayLayout("PausePrompt");
    if (m_prompt.m_layout == 0) {
        return false;
    }
    m_prompt.m_layout->m_displayModule = m_hud;
    m_prompt.m_layout->m_enterTransition = 1;
    m_prompt.m_layout->m_exitTransition = 2;
    m_prompt.m_layout->m_justify = JT_MIDDLE_CENTER;

    m_prompt.m_fullBackground = m_prompt.m_layout->AddWidget("FullBackground", WT_TEXTURE, -1);
    if (m_prompt.m_fullBackground == 0) {
        return false;
    }
    static_cast<TextureWidget*>(m_prompt.m_fullBackground)->SetTexture(g_blackTextureName);
    static_cast<TextureWidget*>(m_prompt.m_fullBackground)->SetTextureUV(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    m_prompt.m_fullBackground->m_justify = JT_MIDDLE_CENTER;
    m_prompt.m_fullBackground->SetPosition(0.5f, 0.5f, 0.0f, 3);
    Vector2 backgroundSize;
    backgroundSize.x = 1.4f;
    backgroundSize.y = 1.4f;
    m_prompt.m_fullBackground->SetExtents(&backgroundSize);
    m_prompt.m_fullBackground->SetAlpha(0.0f, 0.0f);
    m_prompt.m_fullBackground->m_useLayout = false;
    m_prompt.m_fullBackground->Init();
    m_prompt.m_fullBackground->Update(0.0f);

    m_prompt.m_panel = m_prompt.m_layout->AddWidget("Background", WT_TEXTURE, -1);
    if (m_prompt.m_panel == 0) {
        return false;
    }
    static_cast<TextureWidget*>(m_prompt.m_panel)->SetTexture("tx8_fe_character_square");
    static_cast<TextureWidget*>(m_prompt.m_panel)->SetTextureUV(
        s_promptPanelUv[0], s_promptPanelUv[1], s_promptPanelUv[2], s_promptPanelUv[3], 0.0f, 3);
    m_prompt.m_panel->m_justify = JT_MIDDLE_CENTER;
    m_prompt.m_panel->SetPosition(0.5f, 0.5f, 0.0f, 3);
    m_prompt.m_panel->m_useLayout = false;
    Vector2 panelSize;
    panelSize.x = 0.75f;
    panelSize.y = 0.75f;
    m_prompt.m_panel->SetExtents(&panelSize);

    m_prompt.m_heading = static_cast<TextWidget*>(
        m_prompt.m_layout->AddWidget("pauseMenuHeadingText", WT_TEXT, -1));
    m_prompt.m_heading->SetPosition(0.5f, 0.5f, 0.0f, 3);
    m_prompt.m_heading->SetFont("sbtallytitle.fon");
    m_prompt.m_heading->SetTextId("999-354");
    m_prompt.m_heading->m_justify = JT_BOTTOM_CENTER;
    m_prompt.m_heading->m_useLayout = false;
    SetHiddenColor(m_prompt.m_heading, s_yellow);

    m_prompt.m_question = static_cast<TextWidget*>(m_prompt.m_layout->AddWidget("Text", WT_TEXT, -1));
    if (m_prompt.m_question == 0) {
        return false;
    }
    SetHiddenColor(m_prompt.m_question, s_white);
    m_prompt.m_question->SetFont("sbpausemenu.fon");
    m_prompt.m_question->SetTextId(TextIdToString(m_page.GetItem(0).m_promptId));

    m_prompt.m_yes = static_cast<TextWidget*>(m_prompt.m_layout->AddWidget("Yes", WT_TEXT, -1));
    m_prompt.m_yes->SetFont("sbpausemenu.fon");
    m_prompt.m_no = static_cast<TextWidget*>(m_prompt.m_layout->AddWidget("No", WT_TEXT, -1));
    m_prompt.m_no->SetFont("sbpausemenu.fon");
    m_prompt.m_yes->SetTextId("999-202");
    m_prompt.m_no->SetTextId("999-206");

    m_prompt.m_tree = static_cast<MenuTreeWidget*>(m_prompt.m_layout->AddWidget("Menu", WT_MENU_TREE, -1));
    m_prompt.m_tree->FindOrAddState(m_prompt.m_yes);
    m_prompt.m_tree->FindOrAddState(m_prompt.m_no);
    m_prompt.m_tree->SetBranch(m_prompt.m_yes, 2, m_prompt.m_no);
    m_prompt.m_tree->SetBranch(m_prompt.m_yes, 3, m_prompt.m_no);
    m_prompt.m_tree->SetBranch(m_prompt.m_no, 2, m_prompt.m_yes);
    m_prompt.m_tree->SetBranch(m_prompt.m_no, 3, m_prompt.m_yes);
    m_prompt.m_tree->SetOnEnter(m_prompt.m_yes, MenuCallback(DefaultOnWidgetFocus, m_prompt.m_yes));
    m_prompt.m_tree->SetOnEnter(m_prompt.m_no, MenuCallback(DefaultOnWidgetFocus, m_prompt.m_no));
    m_prompt.m_tree->SetOnLeave(m_prompt.m_yes, MenuCallback(DefaultOnWidgetLoseFocus, m_prompt.m_yes));
    m_prompt.m_tree->SetOnLeave(m_prompt.m_no, MenuCallback(DefaultOnWidgetLoseFocus, m_prompt.m_no));
    m_prompt.m_tree->SetOnConfirm(m_prompt.m_no, MenuCallback(OnPromptNo, this));
    m_prompt.m_tree->CallAllOnLeave();
    m_prompt.m_tree->GoTo(m_prompt.m_no);
    return true;
}

// 0x801FE974
bool SBInGamePauseModule::Update(float a_dt) {
    fn_801FEC14();
    m_input.Read(a_dt, m_port, m_padMask);
    if (m_confirmItem == -1) {
        if (m_input.IsDown(PauseMenuInput::DOWN)) {
            m_page.m_tree->TakeBranch(3);
        } else if (m_input.IsDown(PauseMenuInput::UP)) {
            m_page.m_tree->TakeBranch(2);
        } else if (m_input.IsDown(PauseMenuInput::SELECT)) {
            Gamepad* pad = g_input->GetPad(m_port, m_padMask);
            if (pad != 0) {
                pad->LatchButton(MENU_SELECT, true);
            }
            m_page.m_tree->Confirm();
        } else if (m_input.IsDown(PauseMenuInput::BACK)) {
            Gamepad* pad = g_input->GetPad(m_port, m_padMask);
            if (pad != 0) {
                pad->LatchButton(MENU_BACK, true);
            }
            GetGameScreen()->SetState(3);
        }
        if (!m_isJustOpened && m_input.IsDown(PauseMenuInput::START)) {
            GetGameScreen()->SetState(3);
        }
        m_isJustOpened = false;
    } else {
        if (m_input.IsDown(PauseMenuInput::DOWN)) {
            m_prompt.m_tree->TakeBranch(3);
        } else if (m_input.IsDown(PauseMenuInput::UP)) {
            m_prompt.m_tree->TakeBranch(2);
        } else if (m_input.IsDown(PauseMenuInput::SELECT)) {
            m_prompt.m_tree->Confirm();
        } else if (m_input.IsDown(PauseMenuInput::BACK)) {
            ClosePrompt();
        }
    }
    return true;
}

// 0x801FEB2C
bool SBInGamePauseModule::Draw(float a_dt) {
    return true;
}

// 0x801FEB34
bool SBInGamePauseModule::Stop() {
    if (m_page.m_layout != 0) {
        m_page.m_layout->Release();
        if (m_page.m_layout != 0) {
            delete m_page.m_layout;
            m_page.m_layout = 0;
        }
    }
    if (m_prompt.m_layout != 0) {
        m_prompt.m_layout->Release();
        if (m_prompt.m_layout != 0) {
            delete m_prompt.m_layout;
            m_prompt.m_layout = 0;
        }
    }
    m_page.m_items.Clear();
    return true;
}

// 0x801FEC14
void SBInGamePauseModule::fn_801FEC14() {
}

// 0x801FEC18
void SBInGamePauseModule::Open() {
    if (m_page.m_layout != 0) {
        SetInputLayout(m_page.m_layout);
    }
    m_isJustOpened = true;
    m_page.m_tree->CallAllOnLeave();
    m_page.m_tree->GoTo(m_page.GetItem(0).m_widget);
    m_page.m_fullBackground->SetAlpha(0.0f, 0.0f);
    m_page.m_fullBackground->SetAlpha(g_menuBackgroundAlpha, g_menuBackgroundFadeTime);
    m_prompt.m_fullBackground->SetAlpha(0.7f, 0.0f);
    SetConfirmItem(-1);
    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ACCEPT);
}

// 0x801FECBC
void SBInGamePauseModule::Close() {
    m_hud->m_topLayout = 0;
    GetHUD()->m_overlay->SetOverlayStyle(OT_NONE);
}

// 0x801FECF4
void SBInGamePauseModule::ResetPadMask() {
    m_padMask = INPUT_GAME;
}

// Whether a button bit of the pad went down this frame (IsNewlyPressed changes the code here)
inline bool IsPauseButtonPressed(Gamepad* a_pad, int a_bit) {
    return (a_pad->m_buttons & a_bit) != 0 && (a_pad->m_prevButtons & a_bit) == 0;
}

// 0x801FED00
bool PauseMenuInput::Read(float a_dt, int a_port, int a_mask) {
    m_pressed = 0;
    float moveX = 0.0f;
    float moveY = 0.0f;
    bool confirm = false;
    bool back = false;
    Gamepad* pad = g_input->GetPad(a_port, a_mask);
    if (pad != 0) {
        float stickX = pad->GetAxis(0) / 127.0f;
        float stickY = pad->GetAxis(1) / 127.0f;
        if (stickY >= 0.0) {
            if (stickY > 0.0f) {
                moveY = stickY;
            }
        } else if (stickY < 0.0 && stickY < 0.0f) {
            moveY = stickY;
        }
        if (stickX >= 0.0) {
            if (stickX > 0.0f) {
                moveX = stickX;
            }
        } else if (stickX < 0.0 && stickX < 0.0f) {
            moveX = stickX;
        }
        if (pad->JustPressed(MENU_SELECT)) {
            confirm = true;
        }
        if (pad->JustPressed(MENU_BACK)) {
            back = true;
        }
        if (IsPauseButtonPressed(pad, 1 << GAMEPAD_START)) {
            m_pressed |= START;
        }
    }
    if (!m_isHeld[0] && !m_isHeld[1] && !m_isHeld[2] && !m_isHeld[3]) {
        if (moveY <= -0.2f) {
            m_pressed |= UP;
            m_isHeld[0] = true;
            m_repeatTime = 0.0f;
        } else if (moveY >= 0.2f) {
            m_pressed |= DOWN;
            m_isHeld[1] = true;
            m_repeatTime = 0.0f;
        }
        if (moveX <= -0.2f) {
            m_pressed |= LEFT;
            m_isHeld[2] = true;
            m_repeatTime = 0.0f;
        } else if (moveX >= 0.2f) {
            m_pressed |= RIGHT;
            m_isHeld[3] = true;
            m_repeatTime = 0.0f;
        } else {
            if (confirm) {
                m_pressed |= SELECT;
            } else if (back) {
                m_pressed |= BACK;
            }
        }
    } else if (m_isHeld[0]) {
        if (moveY <= -0.2f) {
#if QUICK_MENU_SCROLLING
            if (IsMenuRepeatDue(m_repeatTime, a_dt)) {
                m_pressed |= UP;
            }
#else
            if ((m_repeatTime += a_dt) >= 0.4f) {
                m_pressed |= UP;
                m_repeatTime = 0.0f;
            }
#endif
        } else {
            m_isHeld[0] = false;
        }
    } else if (m_isHeld[1]) {
        if (moveY >= 0.2f) {
#if QUICK_MENU_SCROLLING
            if (IsMenuRepeatDue(m_repeatTime, a_dt)) {
                m_pressed |= DOWN;
            }
#else
            if ((m_repeatTime += a_dt) >= 0.4f) {
                m_pressed |= DOWN;
                m_repeatTime = 0.0f;
            }
#endif
        } else {
            m_isHeld[1] = false;
        }
    } else if (m_isHeld[2]) {
        if (moveX <= -0.2f) {
#if QUICK_MENU_SCROLLING
            if (IsMenuRepeatDue(m_repeatTime, a_dt)) {
                m_pressed |= LEFT;
            }
#else
            if ((m_repeatTime += a_dt) >= 0.4f) {
                m_pressed |= LEFT;
                m_repeatTime = 0.0f;
            }
#endif
        } else {
            m_isHeld[2] = false;
        }
    } else if (m_isHeld[3]) {
        if (moveX >= 0.2f) {
#if QUICK_MENU_SCROLLING
            if (IsMenuRepeatDue(m_repeatTime, a_dt)) {
                m_pressed |= RIGHT;
            }
#else
            if ((m_repeatTime += a_dt) >= 0.4f) {
                m_pressed |= RIGHT;
                m_repeatTime = 0.0f;
            }
#endif
        } else {
            m_isHeld[3] = false;
        }
    }
    return true;
}

// 0x801FF1E4
void OnConfirmItem(void* a_data) {
    PauseMenuConfirmData* data = (PauseMenuConfirmData*)a_data;
    data->m_menu->AskToConfirm(data->m_item);
}

// 0x801FF210
void SBInGamePauseModule::AskToConfirm(int a_item) {
    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ACCEPT);
    SetInputLayout(m_prompt.m_layout);
    m_prompt.m_question->SetTextId(TextIdToString(m_page.GetItem(a_item).m_promptId));
    m_prompt.m_tree->SetOnConfirm(m_prompt.m_yes, MenuCallback(m_page.GetItem(a_item).m_onConfirm, GetGameScreen()));
    m_prompt.m_tree->CallAllOnLeave();
    m_prompt.m_tree->GoTo(m_prompt.m_no);
    SetConfirmItem(a_item);
    FitPanel();
}

// 0x801FF2F4
void SBInGamePauseModule::ClosePrompt() {
    SetInputLayout(m_page.m_layout);
    SetConfirmItem(-1);
    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ACCEPT);
}

// 0x801FF340
void OnRestart(void* a_screen) {
    SetNextLevel(((LevelScreenBase*)a_screen)->m_sceneIndex);
}

static inline SBProfile* GetCurrentProfile() {
    return &g_gameData->m_profiles[g_gameData->m_profileType];
}

// 0x801FF364
// Clears the profile's scores and goes to the front end (entry point 1)
void OnChooseAnotherAudition(void* a_screen) {
    for (int i = 0; i < 4; i++) {
        ClearScores(GetCurrentProfile()->GetPlayer(i));
    }
    GetCurrentProfile()->RemoveAllGroups();
    g_frontEndEntryPoint = ClampEntryPoint(1, g_pauseMinEntryPoint, g_pauseMaxEntryPoint);
    SetNextLevel(0);
    SaveGame();
}

// 0x801FF570
void OnResume(void* a_screen) {
    ((LevelScreenBase*)a_screen)->SetState(3);
}

// 0x801FF5A0
void OnQuitToFrontEnd(void* a_screen) {
    if (g_gameData->m_profileType == 0) {
        g_frontEndEntryPoint = ClampEntryPoint(0, g_pauseMinEntryPoint, g_pauseMaxEntryPoint);
    } else {
        g_frontEndEntryPoint = ClampEntryPoint(7, g_pauseMinEntryPoint, g_pauseMaxEntryPoint);
    }
    SetNextLevel(0);
}

// 0x801FF628
void OnQuitToRewards(void* a_screen) {
    g_frontEndEntryPoint = ClampEntryPoint(3, g_pauseMinEntryPoint, g_pauseMaxEntryPoint);
    SetNextLevel(0);
}

// 0x801FF674
void OnPromptNo(void* a_menu) {
    SBInGamePauseModule* menu = (SBInGamePauseModule*)a_menu;
    menu->SetInputLayout(menu->m_page.m_layout);
    menu->SetConfirmItem(-1);
    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ACCEPT);
}

// 0x801FF6C0
void SBInGamePauseModule::SetConfirmItem(int a_item) {
    m_confirmItem = a_item;
    FitPanel();
}

// 0x801FF6E4
void SBInGamePauseModule::FitPanel() {
    if (m_confirmItem == -1) {
        float width = 0.0f;
        float height = 0.1f;
        for (unsigned int i = 0; i < m_page.m_items.m_size; i++) {
            Widget* item = m_page.GetItem(i).m_widget;
            if (item != 0) {
                if (width < item->m_extents.x) {
                    width = item->m_extents.x;
                }
                height += item->m_extents.y + m_page.m_layout->m_verticalSpacing;
            }
        }
        Widget* heading = m_page.m_heading;
        heading->SetPosition(heading->m_x, 0.5f - Clamp(height, g_minPageHeight, g_maxPageHeight) / 2.0f, 0.0f, 3);
        Vector2 size;
        size.x = 0.1f + width;
        size.y = height;
        m_page.m_panel->SetExtents(&size);
    } else {
        float height = 0.1f;
        height += m_prompt.m_question->m_extents.y + m_prompt.m_layout->m_verticalSpacing;
        height += m_prompt.m_no->m_extents.y + m_prompt.m_layout->m_verticalSpacing;
        height += m_prompt.m_yes->m_extents.y;
        float width = m_prompt.m_question->m_extents.x;
        Widget* heading = m_prompt.m_heading;
        heading->SetPosition(heading->m_x,
                             0.5f - Clamp(height, g_minPromptHeight, g_maxPromptHeight) / 2.0f, 0.0f, 3);
        Vector2 size;
        size.x = 0.1f + width;
        size.y = height;
        m_prompt.m_panel->SetExtents(&size);
    }
}

// 0x801FF8A4
void SBInGamePauseModule::SetInputLayout(DisplayLayout* a_screen) {
    m_hud->m_topLayout = a_screen;
}
