#ifndef GAME_DISPLAYLAYOUT_H
#define GAME_DISPLAYLAYOUT_H

// The file name is made up (the original's isn't known).
// DisplayLayout (DisplayLayout.cpp): a page of the display, the "layout" of the scripts. It holds
// widgets in drawing order and the resources they use, and fades in and out. The names are made up;
// unknown things keep their address names.

#include "game/ui/widgets/Widget.h"

class gmMachine;
class gmThread;
class gmUserObject;
struct ResourceFile;
class SBDisplayModule;

// A growable array of the resources a layout holds
struct ResourceFileArray {
    ResourceFileArray() {
        m_data = 0;
        m_size = 0;
        m_capacity = 0;
        m_growStep = 0;
    }
    ~ResourceFileArray() {
        if (m_data != 0) {
            operator delete[](m_data);
        }
    }

    void Add(ResourceFile* a_resource) {
        if (m_size >= m_capacity) {
            Reserve(m_size + 1, false);
        }
        m_data[m_size++] = a_resource;
    }
    void Clear() {
        if (m_data != 0) {
            operator delete[](m_data);
            m_data = 0;
        }
        m_capacity = 0;
        m_size = 0;
    }
    // Grows the capacity to at least a_size
    void Reserve(unsigned int a_size, bool);

    /* 0x00 */ ResourceFile** m_data;
    /* 0x04 */ unsigned int m_size;
    /* 0x08 */ unsigned int m_capacity;
    /* 0x0C */ unsigned int m_growStep;  // 0: powers of two
};

// DisplayLayout::m_state
enum LayoutState {
    LAYOUT_IDLE,
    LAYOUT_LOADING,
    LAYOUT_TRANSITIONING,
    LAYOUT_TRANSITION_DONE
};

// How a layout comes and goes (StartTransition). The names are real (scripts).
enum TransitionType {
    TT_INSTANT, TT_FADEIN, TT_FADEOUT, TT_SLIDEIN, TT_SLIDEOUT, TT_EXPLODE, TT_IMPLODE
};

// DisplayLayout::m_interactType. The names are real (scripts).
enum InteractType {
    IT_NONE = 0,
    IT_CONTINUE_GOBACK = 5
};

class DisplayLayout {  // named after the script type "displayLayout"
public:
    DisplayLayout(const String& a_name);
    virtual ~DisplayLayout();
    virtual void StartTransition(int a_transition);
    virtual bool EndTransition();
    // Sets unk69, which nothing reads
    virtual void fn_vt14(bool a_flag, bool a_unused = false);
    // Sets the widgets up
    virtual bool Init();
    virtual bool Update(float a_dt);
    virtual bool Draw(RwMatrixTag* a_matrix);
    // Releases the resources and deletes the widgets
    virtual bool Release();
    // Whether everything it needs has loaded
    virtual bool CheckLoaded();
    // False unless a transition is running
    virtual bool UpdateTransition();
    virtual void UpdateFade(float a_dt);

    // Makes a widget of a type and inserts it (NULL if it can't)
    Widget* AddWidget(const String& a_name, int a_type, int a_index);
    Widget* AddWidgetBefore(const String& a_name, int a_type, const String& a_before);
    bool InsertWidgetBefore(Widget* a_widget, const String& a_name);
    // At the end if a_index is -1
    bool InsertWidget(Widget* a_widget, int a_index);
    // Deletes the widget of that name
    bool RemoveWidgetByName(const String& a_name);
    bool RemoveWidget(Widget* a_widget);
    bool RemoveAllWidgets();
    Widget* GetWidget(const String& a_name) const;
    int GetWidgetIndex(const String& a_name) const;
    void SetFade(float a_alpha, float a_time);
    void SetWidgetsVisible(bool a_visible);
    // How many widgets are visible
    int GetVisibleWidgetCount();
    // Moves a widget to the front, or the back, of the drawing order
    void BringWidgetToFront(Widget* a_widget);
    void SendWidgetToBack(Widget* a_widget);
    bool CacheResource(const char* a_name, const char* a_type);
    void ArrangeWidgets();

    void SetState(int a_state);
    // Its script object, made the first time
    gmUserObject* GetScriptObject();
    void ClearScriptObject();

    // 0x801EB130
    // Its alpha
    float GetFade() const {
        return m_fade;
    }

    /* 0x04 */ WidgetArray m_widgets;  // its widgets, back to front
    /* 0x14 */ gmUserObject* m_scriptObject;
    /* 0x18 */ String m_name;  // its name
    /* 0x1C */ SBDisplayModule* m_displayModule;  // the display module it's in
    /* 0x20 */ ResourceFileArray m_resources;
    /* 0x30 */ String m_backLayoutName;
    /* 0x34 */ int unk34;  // a widget's index (-1: none), kept through removals; never set
    /* 0x38 */ int unk38;  // set to -1, never read
    /* 0x3C */ int m_state;          // LayoutState
    /* 0x40 */ int m_previousState;  // to go back to once loaded
    /* 0x44 */ int m_interactType;   // the scripts' IT_
    /* 0x48 */ int m_justify;        // the scripts' JT_
    /* 0x4C */ float m_verticalSpacing;
    /* 0x50 */ float m_fade;  // alpha
    /* 0x54 */ float m_fadeTarget;
    /* 0x58 */ float m_fadeSpeed;
    /* 0x5C */ int m_enterTransition;  // the scripts' TT_
    /* 0x60 */ int m_exitTransition;
    /* 0x64 */ int m_transition;  // the one running
    /* 0x68 */ bool m_visible;
    /* 0x69 */ bool unk69;  // set by fn_vt14, never read
    /* 0x6A */ bool m_isLoaded;
};

// Makes a widget, adds it to the layout and sets it up
template <class T>
inline T* AddNewWidget(DisplayLayout* a_layout, const String& a_name) {
    T* widget = new T(a_name);
    a_layout->InsertWidget(widget, -1);
    widget->Init();
    return widget;
}

#endif
