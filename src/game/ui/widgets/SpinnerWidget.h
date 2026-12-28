#ifndef GAME_SPINNERWIDGET_H
#define GAME_SPINNERWIDGET_H

// The file name is made up (the original's isn't known).
// SpinnerWidget, a choice between named widgets of which one is shown at a time, between two arrows
// (SpinnerWidget.cpp). The names are made up, and unknown things keep their address names.

#include "game/ui/widgets/Widget.h"
#include "engine/sound/StringArray.h"

class TextureWidget;

// The smallest choice
extern int g_minSpinnerIndex;

class SpinnerWidget : public Widget {
public:
    SpinnerWidget(const String& a_name);
    virtual ~SpinnerWidget();
    virtual bool Init();
    virtual bool Update(float a_dt);
    virtual bool CopyTo(Widget* a_dest);
    virtual void SetVisible(bool a_visible);
    virtual int GetType();

    void SetSpinnerIndex(int a_index, bool a_show);
    // Both add a widget's name and return its index in the list (-1 without a widget)
    int AddWidget(Widget* a_widget);
    int AttachWidget(const String& a_name);
    void RemoveWidget(const String& a_name);
    // -1 if it isn't in the list
    int GetIndexOfWidget(const String& a_name);
    String GetWidgetAtIndex(int a_index);
    String GetCurrentWidget();
    void IncrementSpinner();
    void DecrementSpinner();
    // Shows the chosen entry only
    void ShowSelected();
    void ShowEntry(int a_index);
    void HideEntry(int a_index);

    // Changes the choice (only inlined in its callers)
    void Select(int a_index, bool a_show) {
        if (m_widgetNames.m_size == 0) {
            m_spinnerIndex = 0;
            return;
        }
        HideEntry(m_spinnerIndex);
        m_spinnerIndex = Clamp(a_index, g_minSpinnerIndex, m_widgetNames.m_size - 1);
        if (a_show) {
            ShowEntry(m_spinnerIndex);
        }
    }

    /* 0x74 */ StringArray m_widgetNames;  // the entries' widgets
    /* 0x84 */ TextureWidget* m_leftArrow;
    /* 0x88 */ TextureWidget* m_rightArrow;
    /* 0x8C */ int m_spinnerIndex;    // the chosen entry
    /* 0x90 */ float m_arrowPadding;  // the gap between the arrows and the entry
};

#endif
