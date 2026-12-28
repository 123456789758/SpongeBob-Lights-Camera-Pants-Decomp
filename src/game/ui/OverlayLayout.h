#ifndef GAME_OVERLAYLAYOUT_H
#define GAME_OVERLAYLAYOUT_H

// The file name is made up (the original's isn't known).
// The HUD's overlay layout (OverlayLayout.cpp): the widescreen bars, the heading with its button
// prompts and the controller error message. The names are made up.

#include "game/ui/DisplayLayout.h"

class TextureWidget;
class TextWidget;

// SetButtonPrompt's prompts, named after their labels
enum ButtonPromptType {
    PROMPT_NONE,
    PROMPT_ACCEPT,
    PROMPT_CONTINUE,
    PROMPT_YES,
    PROMPT_SKIP,
    PROMPT_CANCEL,
    PROMPT_BACK,
    PROMPT_NO,
    PROMPT_BROWSE,
    PROMPT_ZOOM_IN,
    PROMPT_ZOOM_OUT,
    PROMPT_ROTATE,
    PROMPT_CLEAR,
    PROMPT_HUMAN,
    PROMPT_COM
};

struct ButtonPrompt {
    // 0x802623FC
    ButtonPrompt() : m_button(0), m_parent(0), m_icon(0), m_label(0) {
    }

    /* 0x00 */ int m_button;  // ButtonPromptType
    /* 0x04 */ Widget* m_parent;  // the icon's and label's parent
    /* 0x08 */ TextureWidget* m_icon;
    /* 0x0C */ TextWidget* m_label;
};

// The button prompts shown (SetOverlayStyle). The names are real (scripts).
enum OverlayType {
    OT_NONE, OT_CUSTOM, OT_ACCEPT, OT_CONTINUE, OT_SKIP, OT_BACK, OT_CANCEL, OT_BACK_ACCEPT,
    OT_BACK_CONTINUE, OT_CANCEL_ACCEPT, OT_BROWSE_ACCEPT, OT_BROWSE_BACK_ACCEPT, OT_BROWSE_BACK,
    OT_BROWSE_BACK_ZOOMIN, OT_ROTATE_ZOOMOUT, OT_ZOOMOUT, OT_BROWSE_CLEAR_ACCEPT, OT_CLEAR,
    OT_CLEAR_ACCEPT, OT_PLAYER_RECONFIG, OT_PLAYER_RECONFIG_NO_BACK, OT_PLAYER_RECONFIG_NO_HUMAN
};

class OverlayLayout : public DisplayLayout {
public:
    OverlayLayout(const String& a_name);
    virtual ~OverlayLayout();
    virtual bool Init();

    // a_place: 0 left, 1 middle, 2 right
    void SetButtonPrompt(int a_place, int a_prompt);
    // a_style is the scripts' OT_
    void SetOverlayStyle(int a_style);
    // Shows or hides the controller error message
    void SetOverLayPadErrorMessage(bool a_show, int a_message);
    bool IsOverLayPadErrorMessageVisible();
    void SetWidescreenBarsVisible(bool a_show, float a_time);
    // Fades the heading in or out
    void SetHeadingVisible(bool a_show, float a_time);

    // Makes a sprite, adds it to the layout and sets it up
    TextureWidget* AddSprite(const String& a_name);
    TextWidget* AddText(const String& a_name);

    /* 0x6C */ Widget* m_headingParent;
    /* 0x70 */ TextWidget* m_headingText;  // the heading
    /* 0x74 */ ButtonPrompt m_prompts[3];
    /* 0xA4 */ int m_overlayStyle;  // the style, the scripts' OT_
    /* 0xA8 */ TextureWidget* m_topBar;  // widescreen bars
    /* 0xAC */ TextureWidget* m_bottomBar;
    /* 0xB0 */ TextWidget* m_padErrorText;
    /* 0xB4 */ TextureWidget* m_padErrorBackground;
    /* 0xB8 */ bool m_isHeadingVisible;  // whether the heading's shown
    /* 0xB9 */ bool m_areBarsVisible;
};

#endif
