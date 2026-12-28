// The file name is made up (the original's isn't known).
// The memory card menu's display: each frame reads the page (XML) from the menu FSM, writes the button
// presses back and builds the page's texts and answers on a HUD screen. The names are made up.

#include "game/menus/SBFSMDisplayModule.h"
#include "game/system/SBGame.h"
#include "game/ui/OverlayLayout.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/system/SBLevelModule.h"
#include "game/UnlockIds.h"
#include "engine/input/Input.h"
#include <stdlib.h>
#include <string.h>

extern MenuFSM* g_memCardFSM;
extern Input* g_input;

static const unsigned char s_textColor[3] = {0xFF, 0xF2, 0x00};
static const char* s_textFont = "sbParagraph.fon";
static const char* s_answerFont = "sbHeadings.fon";
// Stand-in for stripped code that used this string
static const char* dummy()
{
    return "FSM";
}

static const char* s_menuTreeName = "InteractableItems";

#pragma push
#pragma explicit_zero_data on
// The screen's name
char g_layoutName[0x100] = {0};
#pragma pop

// The HUD the menu is on; NULL for the game's
SBDisplayModule* g_gui;

static inline SBDisplayModule* GetGUI()
{
    if (g_gui != 0) {
        return g_gui;
    }
    return GetHUD();
}

static DisplayLayout* GetFSMLayout();
static void OnHUDDestroyed();

// 0x802991A4
SBFSMDisplayModule::SBFSMDisplayModule()
{
    m_isOverHUD = false;
    m_previousLayout = "";
    m_state = STATE_NONE;
    m_menuTree = 0;
    m_previousOverlayStyle = 0;
    m_previousVerticalSpacing = 0.0f;
    m_isShown = false;
    m_result = 0;
    m_isInputIgnored = false;
}

// 0x802992CC
SBFSMDisplayModule::~SBFSMDisplayModule()
{
}

// 0x80299388
bool SBFSMDisplayModule::Start()
{
    m_message.m_root->SetName("MenuMemCard");
    m_answers.Clear();
    m_state = STATE_IDLE;
    return true;
}

// 0x802993F4
bool SBFSMDisplayModule::Update(float a_dt)
{
    int mask = g_menuNav.m_inputLock;
    g_menuNav.m_inputLock = INPUT_MEMCARD;
    if (GetFSMLayout() != 0 && g_memCardFSM != 0) {
        m_result = g_memCardFSM->ReadPage(&m_message.m_root);
        switch (m_result) {
        case 0:
            if (!m_isInputIgnored) {
                m_state = STATE_WAIT;
                String command;
                XmlElement* input = 0;
                if (m_message.m_root != 0) {
                    input = m_message.m_root->FindChild("Input");
                }
                if (g_menuNav.IsPressed(MENU_DOWN)) {
                    m_menuTree->TakeBranch(3);
                } else if (g_menuNav.IsPressed(MENU_UP)) {
                    m_menuTree->TakeBranch(2);
                } else if (g_menuNav.IsPressed(MENU_SELECT)) {
                    if (input != 0) {
                        command = "Activate";
                    }
                } else if (g_menuNav.IsPressed(MENU_BACK)) {
                    if (input != 0) {
                        command = "Cancel";
                    }
                }
                if (input != 0 && command.Length() != 0) {
                    XmlElement* element = input->AddChild();
                    if (element != 0) {
                        element->SetName("Command");
                        element->m_attributes.Set("Type", command.CStr());
                    }
                }
                if (m_menuTree != 0) {
                    String widget = m_menuTree->GetStateName();
                    if (widget.Length() != 0) {
                        XmlElement* element = input->AddChild();
                        if (element != 0) {
                            element->SetName("Widget");
                            element->m_attributes.Set("Name", widget.CStr());
                            element->m_attributes.Set("IsInteractable", "1");
                            element->m_attributes.Set("IsPseudoActive", "0");
                        }
                    }
                }
            }
            break;
        case 1:
            m_state = STATE_NEW_PAGE;
            BuildMessage(&m_message);
            break;
        case 2:
        case 3:
            m_state = STATE_DONE;
            break;
        }
    }
    g_menuNav.m_inputLock = mask;
    return true;
}

// 0x80299700
bool SBFSMDisplayModule::Draw(float a_dt)
{
    return true;
}

// 0x80299708
bool SBFSMDisplayModule::Stop()
{
    DisplayLayout* screen = GetFSMLayout();
    if (screen != 0) {
        screen->RemoveAllWidgets();
    }
    m_answers.Clear();
    m_message.Clear();
    return true;
}

// 0x80299770
// The HUD is forgotten when it's destroyed
void SetFSMDisplayGUI(SBDisplayModule* a_gui)
{
    g_gui = a_gui;
    if (a_gui != 0) {
        a_gui->m_destroyCallbacks.Add(OnHUDDestroyed);
    }
}

// 0x802997E8
static DisplayLayout* GetFSMLayout()
{
    SBDisplayModule* gui = GetGUI();
    return gui != 0 ? gui->GetLayout(g_layoutName) : 0;
}

// 0x80299888
void SetFSMDisplayLayout(DisplayLayout* a_screen)
{
    if (a_screen == 0) {
        strcpy(g_layoutName, "");
    } else {
        strncpy(g_layoutName, a_screen->m_name.CStr(), 0xFF);
        g_layoutName[0xFF] = 0;
    }
}

// 0x802998EC
void SBFSMDisplayModule::BuildMessage(XmlDocument* a_document)
{
    DisplayLayout* screen = GetFSMLayout();
    if (screen != 0) {
        screen->RemoveAllWidgets();
        screen->m_justify = JT_MIDDLE_CENTER;
    }
    m_answers.Clear();
    m_menuTree = 0;
    m_menuTree = static_cast<MenuTreeWidget*>(screen->AddWidget(s_menuTreeName, WT_MENU_TREE, -1));
    if (m_menuTree != 0) {
        m_answers.Clear();
        XmlElement* root = a_document->m_root;
        if (root != 0) {
            m_message = *root->m_document;
            XmlElement* output = root->FindChild("Output");
            if (output != 0) {
                CreateWidgets(output);
            }
        }
    }
}

// 0x80299AA4
// Makes a text widget for each Widget element (the interactable ones linked as answers); the Page
// element sets the overlay
bool SBFSMDisplayModule::CreateWidgets(XmlElement* a_output)
{
    DisplayLayout* screen = GetFSMLayout();
    int count = 0;
    String active;
    for (XmlElement* element = a_output->FirstChild(); element != 0; element = element->NextSibling()) {
        if (strcmp(element->m_name.m_chars, "Widget") == 0) {
            String name(element->m_attributes.Get("Name"));
            String type(element->m_attributes.Get("Type"));
            if (type.Length() == 0 || name.Length() == 0) {
                return false;
            }
            if (strcmp(type.CStr(), "Text") == 0) {
                String text;
                String stringType(element->m_attributes.Get("StringType"));
                text = element->m_attributes.Get("String");
                if (text.Length() != 0 && screen != 0) {
                    TextWidget* textWidget = static_cast<TextWidget*>(screen->AddWidget(name, WT_TEXT, -1));
                    if (textWidget == 0) {
                        return false;
                    }
                    textWidget->SetFont(s_textFont);
                    SetHiddenColor(textWidget, s_textColor);
                    textWidget->m_style = 4;
                    textWidget->m_justify = JT_MIDDLE_CENTER;
                    if (strcmp(stringType.CStr(), "raw") == 0) {
                        textWidget->SetText(text);
                    } else {
                        textWidget->SetTextId(text);
                    }
                    String interactable(element->m_attributes.Get("IsInteractable"));
                    if (strcmp(interactable.CStr(), "0") != 0) {
                        textWidget->SetFont(s_answerFont);
                        textWidget->SetCharSpacing(1);
                        m_menuTree->FindOrAddState(textWidget);
                        m_menuTree->SetOnEnter(textWidget, MenuCallback(DefaultOnWidgetFocus, textWidget));
                        m_menuTree->SetOnLeave(textWidget, MenuCallback(DefaultOnWidgetLoseFocus, textWidget));
                        if (count > 0) {
                            Widget* previous = m_answers[count - 1];
                            m_menuTree->SetBranch(previous, 3, textWidget);
                            m_menuTree->SetBranch(textWidget, 2, previous);
                        }
                        m_answers.Add(textWidget);
                        count++;
                    }
                }
            }
        } else if (strcmp(element->m_name.m_chars, "Page") == 0) {
            active = element->m_attributes.Get("ActiveWidget");
            String interactType(element->m_attributes.Get("InteractType"));
            if (interactType.Length() != 0) {
                int style = atoi(interactType.CStr());
                SBHUDisplayModule* hud = GetHUD();
                if (hud != 0) {
                    switch (style) {
                    case 0:
                    default:
                        hud->m_overlay->SetOverlayStyle(OT_NONE);  // OT_NONE
                        break;
                    case 1:
                        hud->m_overlay->SetOverlayStyle(OT_CONTINUE);  // OT_CONTINUE
                        break;
                    case 2:
                        hud->m_overlay->SetOverlayStyle(OT_CANCEL);  // OT_CANCEL
                        break;
                    case 3:
                        hud->m_overlay->SetOverlayStyle(OT_ACCEPT);  // OT_ACCEPT
                        break;
                    case 4:
                        hud->m_overlay->SetOverlayStyle(OT_BACK);  // OT_BACK
                        break;
                    case 5:
                        hud->m_overlay->SetOverlayStyle(OT_BACK_CONTINUE);  // OT_BACK_CONTINUE
                        break;
                    case 6:
                        hud->m_overlay->SetOverlayStyle(OT_CANCEL_ACCEPT);  // OT_CANCEL_ACCEPT
                        break;
                    }
                }
            }
        }
    }
    if (screen != 0) {
        screen->Init();
    }
    if (m_answers.m_size != 0) {
        m_menuTree->SetBranch(m_answers[0], 2, m_answers[m_answers.m_size - 1]);
        m_menuTree->SetBranch(m_answers[m_answers.m_size - 1], 3, m_answers[0]);
        m_menuTree->CallAllOnLeave();
        if (active.Length() != 0) {
            m_menuTree->GoTo(active);
        }
    }
    return true;
}

// 0x8029A0F4
static void OnHUDDestroyed()
{
    g_gui = 0;
    strcpy(g_layoutName, "");
}

// 0x8029A130
void SBFSMDisplayModule::OnSetUpdateEnabled(bool a_show)
{
    if (a_show) {
        SBDisplayModule* gui = GetGUI();
        DisplayLayout* screen = GetFSMLayout();
        if (screen != 0) {
            screen->m_enterTransition = 1;
            screen->m_exitTransition = 2;
            screen->m_justify = JT_MIDDLE_CENTER;
            if (gui != 0) {
                SBHUDisplayModule* hud = GetHUD();
                m_previousOverlayStyle = hud->m_overlay->m_overlayStyle;
                m_previousVerticalSpacing = screen->m_verticalSpacing;
                screen->m_verticalSpacing = 0.05f;
                if (m_isOverHUD) {
                    DisplayLayout* shown = hud->m_topLayout;
                    m_previousLayout = shown != 0 ? shown->m_name : String::EmptyString();
                    hud->m_topLayout = screen;
                } else {
                    m_previousLayout = gui->m_activeLayout->m_name;
                    gui->SetActiveLayout(screen->m_name);
                }
            }
            g_input->PushMask(INPUT_MEMCARD);
            m_isShown = true;
        }
    } else if (m_isShown) {
        SBDisplayModule* gui = GetGUI();
        DisplayLayout* screen = GetFSMLayout();
        if (gui != 0) {
            SBHUDisplayModule* hud = GetHUD();
            hud->m_overlay->SetOverlayStyle(m_previousOverlayStyle);
            if (screen != 0) {
                screen->RemoveAllWidgets();
                screen->m_verticalSpacing = m_previousVerticalSpacing;
            }
            m_answers.Clear();
            m_menuTree = 0;
            if (m_isOverHUD) {
                if (m_previousLayout.Length() != 0) {
                    hud->m_topLayout = gui->GetLayout(m_previousLayout);
                } else {
                    hud->m_topLayout = 0;
                }
            }
        }
        g_input->PopMask(INPUT_MEMCARD);
        m_isShown = false;
        if (m_state == STATE_DONE && m_result == 3) {
            Send("success");
        } else {
            Send("fail");
        }
        m_state = STATE_IDLE;
    }
}
