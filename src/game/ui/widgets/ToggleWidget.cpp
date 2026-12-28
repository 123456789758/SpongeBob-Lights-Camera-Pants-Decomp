// A widget that switches other widgets of its layout on and off; only the front end's menus use it.
// The file name is made up. The methods WidgetLib.cpp binds are named after their script functions;
// the names are made up.

#include "game/ui/widgets/ToggleWidget.h"
#include "game/minigames/goolagoon/surfrescgoo/IThink_SR_Manager.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/DisplayLayout.h"

// 0x8021877C
ToggleWidget::ToggleWidget(const String& a_name) : Widget(a_name) {
    m_toggleState = false;
    m_toggleType = 0;
}

// 0x80218804
ToggleWidget::~ToggleWidget() {
    Release();
}

// 0x802188A8
// Shows the widgets for the state and hides the others
void ToggleWidget::SetToggleState(bool a_isOn) {
    m_toggleState = a_isOn;
    if (m_toggleType == 0) {
        Widget* off = m_layout->GetWidget(m_offWidgets[0]);
        Widget* on = m_layout->GetWidget(m_onWidgets[0]);
        if (off != 0) {
            off->SetVisible(!a_isOn);
        }
        if (on != 0) {
            on->SetVisible(a_isOn);
        }
    } else if (m_toggleType == 1) {
        Widget* offLabelWhileOn = m_layout->GetWidget(m_offWidgets[0]);
        Widget* onLabelWhileOn = m_layout->GetWidget(m_onWidgets[0]);
        Widget* offLabelWhileOff = m_layout->GetWidget(m_offWidgets[1]);
        Widget* onLabelWhileOff = m_layout->GetWidget(m_onWidgets[1]);
        if (offLabelWhileOn != 0) {
            offLabelWhileOn->SetVisible(a_isOn);
        }
        if (onLabelWhileOn != 0) {
            onLabelWhileOn->SetVisible(a_isOn);
        }
        if (offLabelWhileOff != 0) {
            offLabelWhileOff->SetVisible(!a_isOn);
        }
        if (onLabelWhileOff != 0) {
            onLabelWhileOff->SetVisible(!a_isOn);
        }
    }
}

// 0x80218A38
void ToggleWidget::SetToggleType(int a_type) {
    m_toggleType = a_type;
}

// 0x80218A40
// Copies it onto another of its type
bool ToggleWidget::CopyTo(Widget* a_to) {
    if (Widget::CopyTo(a_to)) {
        if (a_to != 0 && a_to->GetType() == WT_TOGGLE) {
            ToggleWidget* to = static_cast<ToggleWidget*>(a_to);
            if (to != 0) {
                to->m_toggleState = m_toggleState;
                to->m_toggleType = m_toggleType;
                to->m_offWidgets[0] = m_offWidgets[0];
                to->m_offWidgets[1] = m_offWidgets[1];
                to->m_onWidgets[0] = m_onWidgets[0];
                to->m_onWidgets[1] = m_onWidgets[1];
                return true;
            }
        }
    }
    return false;
}

// 0x80218AF8
void ToggleWidget::SetWidget(bool a_isOn, bool a_index, const String& a_name) {
    if (a_isOn) {
        m_onWidgets[a_index] = a_name;
    } else {
        m_offWidgets[a_index] = a_name;
    }
}

// 0x80218B4C
String* ToggleWidget::GetWidget(bool a_isOn, bool a_index) {
    if (a_isOn) {
        return &m_onWidgets[a_index];
    }
    return &m_offWidgets[a_index];
}

// 0x80218B78
int ToggleWidget::GetType() {
    return WT_TOGGLE;
}
