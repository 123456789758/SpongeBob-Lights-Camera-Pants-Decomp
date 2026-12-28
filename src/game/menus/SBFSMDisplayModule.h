#ifndef GAME_SBFSMDISPLAYMODULE_H
#define GAME_SBFSMDISPLAYMODULE_H

// The file name is made up (the original's isn't known).
// The module that shows the memory card menu's pages. Its name follows the module name
// "FSMDisplayModule"; the names are made up, and unknown things keep their address names.

#include "game/ui/SBHUDisplayModule.h"
#include "engine/files/XmlDocument.h"

class MenuTreeWidget;

// Makes each page's text widgets and answers on a screen, and sends the button presses back
class SBFSMDisplayModule : public Module, public Signal {
public:
    enum { STATE_NONE, STATE_IDLE, STATE_NEW_PAGE, STATE_WAIT, STATE_DONE };

    SBFSMDisplayModule();
    virtual ~SBFSMDisplayModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual void OnSetUpdateEnabled(bool a_show);

    void BuildMessage(XmlDocument* a_document);
    bool CreateWidgets(XmlElement* a_output);  // from the page's Output element
    int GetState() const { return m_state; }

    /* 0x28 */ Array<Widget*> m_answers;
    /* 0x38 */ MenuTreeWidget* m_menuTree;
    /* 0x3C */ XmlDocument m_message;  // the page's XML
    /* 0xB4 */ String m_previousLayout;
    /* 0xB8 */ bool m_isInputIgnored;
    /* 0xB9 */ bool m_isShown;
    /* 0xBA */ bool m_isOverHUD;  // shown as the HUD's second screen (its m_topLayout)
    /* 0xBB */ unsigned char m_previousOverlayStyle;
    /* 0xBC */ float m_previousVerticalSpacing;
    /* 0xC0 */ unsigned char m_state;   // STATE_...
    /* 0xC1 */ unsigned char m_result;  // of reading the page: 0 same, 1 new, 2 no memory, 3 left
};

// The HUD the menu is shown on, and its screen
void SetFSMDisplayGUI(SBDisplayModule* a_gui);
void SetFSMDisplayLayout(DisplayLayout* a_screen);

#endif
