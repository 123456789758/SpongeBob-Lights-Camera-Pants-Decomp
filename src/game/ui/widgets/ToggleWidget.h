#ifndef GAME_TOGGLEWIDGET_H
#define GAME_TOGGLEWIDGET_H

#include "engine/util/SharedString.h"
#include "game/ui/widgets/Widget.h"

// A widget that switches other widgets of its layout on and off (ToggleWidget.cpp). Only the front
// end's menus use it; linked among Surf Resc-Goo's files. The file name is made up. The methods
// WidgetLib.cpp binds are named after their script functions; the names are made up.

// Refers to widgets by name. Type 0 shows one widget while off and another while on. Type 1 keeps
// both an "off" and an "on" label up, each a pair of widgets: [0] shown while on, [1] while off.
class ToggleWidget : public Widget {
public:
    ToggleWidget(const String& a_name);
    virtual ~ToggleWidget();
    virtual bool CopyTo(Widget* a_to);
    virtual int GetType();

    // Shows and hides the widgets for the state
    void SetToggleState(bool a_isOn);
    void SetToggleType(int a_type);
    // Sets and gets the name of one of the widgets; a_index is only used by type 1
    void SetWidget(bool a_isOn, bool a_index, const String& a_name);
    String* GetWidget(bool a_isOn, bool a_index);

    /* 0x74 */ int m_toggleType;
    /* 0x78 */ bool m_toggleState;  // whether it's on
    /* 0x7C */ String m_offWidgets[2];
    /* 0x84 */ String m_onWidgets[2];
};

#endif
