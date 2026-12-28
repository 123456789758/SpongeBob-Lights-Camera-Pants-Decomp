// The file name is made up (the original's isn't known).
// The menu tree widget, which keeps the states of a set of menus with the functions to call as the
// player moves between them, and the menus' looks for a widget with and without the focus. The names
// are made up, and unknown things keep their address names.

#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/DisplayLayout.h"
#include <string.h>
#include <new>

// The colours of a widget with and without the focus (red, green, blue)
static const int s_focusColor[3] = {255, 255, 255};
static const int s_unfocusColor[3] = {255, 119, 10};

// 0x80262F40
MenuTreeWidget::MenuTreeWidget(const String& a_name) : Widget(a_name)
{
    m_root = 0;
    m_current = 0;
    SetVisible(false);
}

// 0x80262FB0
MenuTreeWidget::~MenuTreeWidget()
{
    Release();
}

// 0x8026303C
bool MenuTreeWidget::Init()
{
    if (!m_isInitialised) {
        return Widget::Init();
    }
    return true;
}

// 0x80263070
bool MenuTreeWidget::Release()
{
    DeleteStates();
    return true;
}

// 0x80263094
bool MenuTreeWidget::Update(float a_dt)
{
    return true;
}

// 0x8026309C
MenuTreeState* MenuTreeWidget::FindOrAddState(Widget* a_widget)
{
    return FindOrAddState(a_widget->m_name);
}

// 0x802630C0
// The first state made is the root
MenuTreeState* MenuTreeWidget::FindOrAddState(const String& a_name)
{
    if (m_root == 0) {
        m_root = AddState(a_name);
        m_current = m_root;
        return m_root;
    }
    MenuTreeState* state = FindState(a_name);
    if (state != 0) {
        return state;
    }
    return AddState(a_name);
}

// 0x80263134
void MenuTreeWidget::SetBranch(Widget* a_widget, int a_branch, Widget* a_child)
{
    SetBranch(a_widget->m_name, a_branch, a_child->m_name);
}

// 0x8026315C
void MenuTreeWidget::SetBranch(const String& a_name, int a_branch, const String& a_child)
{
    MenuTreeState* state = FindState(a_name);
    if (state != 0) {
        state->m_branches[a_branch] = FindOrAddState(a_child);
    }
}

// 0x8026320C
void MenuTreeWidget::GoTo(Widget* a_widget)
{
    GoTo(a_widget->m_name);
}

// 0x80263230
// Nothing happens if there's no state with that name
void MenuTreeWidget::GoTo(const String& a_name)
{
    MenuTreeState* state = FindState(a_name);
    if (state != 0) {
        if (m_current != 0) {
            m_current->m_onLeave.Call();
        }
        m_current = state;
        m_current->m_onEnter.Call();
    }
}

// 0x802632B0
String MenuTreeWidget::GetStateName()
{
    if (m_current != 0) {
        return m_current->m_name;
    }
    return "";
}

// 0x802632EC
void MenuTreeWidget::CallAllOnLeave()
{
    for (int i = 0; i < (int)m_states.m_size; i++) {
        MenuTreeState* state = m_states[i];
        if (state != 0) {
            state->m_onLeave.Call();
        }
    }
}

// 0x8026336C
void MenuTreeWidget::DeleteStates()
{
    for (int i = 0; i < (int)m_states.m_size; i++) {
        if (m_states[i] != 0) {
            delete m_states[i];
            m_states[i] = 0;
        }
    }
    m_states.Clear();
    m_root = 0;
    m_current = 0;
}

// 0x80263414
void MenuTreeWidget::TakeBranch(int a_branch)
{
    if (m_current != 0 && m_current->m_branches[a_branch] != 0) {
        m_current->m_onLeave.Call();
        m_current = m_current->m_branches[a_branch];
        m_current->m_onEnter.Call();
    }
}

// 0x802634A8
void MenuTreeWidget::Confirm()
{
    if (m_current != 0) {
        m_current->m_onConfirm.Call();
    }
}

// 0x802634E8
void MenuTreeWidget::SetOnEnter(Widget* a_widget, const MenuCallback& a_callback)
{
    SetOnEnter(a_widget->m_name, a_callback);
}

// 0x8026350C
void MenuTreeWidget::SetOnEnter(const String& a_name, const MenuCallback& a_callback)
{
    MenuTreeState* state = FindState(a_name);
    if (state != 0) {
        state->m_onEnter = a_callback;
    }
}

// 0x80263550
void MenuTreeWidget::SetOnLeave(Widget* a_widget, const MenuCallback& a_callback)
{
    SetOnLeave(a_widget->m_name, a_callback);
}

// 0x80263574
void MenuTreeWidget::SetOnLeave(const String& a_name, const MenuCallback& a_callback)
{
    MenuTreeState* state = FindState(a_name);
    if (state != 0) {
        state->m_onLeave = a_callback;
    }
}

// 0x802635B8
void MenuTreeWidget::SetOnConfirm(Widget* a_widget, const MenuCallback& a_callback)
{
    SetOnConfirm(a_widget->m_name, a_callback);
}

// 0x802635DC
void MenuTreeWidget::SetOnConfirm(const String& a_name, const MenuCallback& a_callback)
{
    MenuTreeState* state = FindState(a_name);
    if (state != 0) {
        state->m_onConfirm = a_callback;
    }
}

// 0x80263620
MenuTreeState* MenuTreeWidget::AddState(const String& a_name)
{
    MenuTreeState* state = new MenuTreeState(m_states.m_size);
    state->m_name = a_name;
    m_states.Add(state);
    return state;
}

// 0x80263700
MenuTreeState* MenuTreeWidget::FindState(const String& a_name)
{
    for (int i = 0; i < (int)m_states.m_size; i++) {
        MenuTreeState* state = m_states[i];
        if (state != 0 && strcmp(state->m_name.m_chars, a_name.m_chars) == 0) {
            return state;
        }
    }
    return 0;
}

// 0x8026377C
// Turns it white, at its own size, and throbbing
void DefaultOnWidgetFocus(void* a_widget)
{
    Widget* widget = (Widget*)a_widget;
    WidgetColor color;
    color.m_red = s_focusColor[0];
    color.m_green = s_focusColor[1];
    color.m_blue = s_focusColor[2];
    color.m_alpha = 0;
    widget->SetRGB(&color, 0.0f);
    widget->SetScale(1.0f, 1.0f, 0.125f, EASE_LINEAR);
    widget->SetThrob(1.0f, 1.2f, 0.3f, 0.125f);
}

// 0x80263808
// Turns it orange and stops it throbbing
void DefaultOnWidgetLoseFocus(void* a_widget)
{
    Widget* widget = (Widget*)a_widget;
    WidgetColor color;
    color.m_red = s_unfocusColor[0];
    color.m_green = s_unfocusColor[1];
    color.m_blue = s_unfocusColor[2];
    color.m_alpha = 0;
    widget->SetRGB(&color, 0.0f);
    widget->StopThrob(0.0f);
}
