#ifndef GAME_MENUTREEWIDGET_H
#define GAME_MENUTREEWIDGET_H

// The file name is made up (the original's isn't known).
// MenuTreeWidget, which keeps track of where in a tree of menus the player is (MenuTreeWidget.cpp):
// named states, each with up to four branches and the functions to call on entering, leaving and
// confirming it. The names are made up, and unknown things keep their address names.

#include "game/ui/widgets/Widget.h"
#include "engine/macros.h"

// A function to call with an argument
struct MenuCallback {
    MenuCallback() : m_function(0), m_arg(0) {}
    MenuCallback(void (*a_function)(void*), void* a_arg) : m_function(a_function), m_arg(a_arg) {}
    void Call() const {
        if (m_function != 0) {
            m_function(m_arg);
        }
    }

    /* 0x00 */ void (*m_function)(void*);
    /* 0x04 */ void* m_arg;
};

// The menus' highlight and unhighlight callbacks; a_widget is the Widget
void DefaultOnWidgetFocus(void* a_widget);
void DefaultOnWidgetLoseFocus(void* a_widget);

// A state of the tree
struct MenuTreeState {
    MenuTreeState(int a_index) : m_index(a_index) {
        for (int i = 0; i < ARRAY_SIZE(m_branches); i++) {
            m_branches[i] = 0;
        }
    }

    /* 0x00 */ String m_name;
    /* 0x04 */ MenuCallback m_onEnter;
    /* 0x0C */ MenuCallback m_onLeave;
    /* 0x14 */ MenuCallback m_onConfirm;
    /* 0x1C */ int m_index;  // in MenuTreeWidget::m_states
    /* 0x20 */ MenuTreeState* m_branches[4];  // the states it leads to
};

class MenuTreeWidget : public Widget {
public:
    MenuTreeWidget(const String& a_name);
    virtual ~MenuTreeWidget();
    virtual bool Init();
    virtual bool Update(float a_dt);
    virtual bool Release();
    // 0x80263948
    virtual int GetType() {
        return WT_MENU_TREE;
    }

    // Finds the state named after a widget, or with a name, making it if there's none
    MenuTreeState* FindOrAddState(Widget* a_widget);
    MenuTreeState* FindOrAddState(const String& a_name);
    // Makes one state a branch of another
    void SetBranch(Widget* a_widget, int a_branch, Widget* a_child);
    void SetBranch(const String& a_name, int a_branch, const String& a_child);
    // Goes to a state
    void GoTo(Widget* a_widget);
    void GoTo(const String& a_name);
    // The current state's name
    String GetStateName();
    // Calls every state's leaving function
    void CallAllOnLeave();
    void DeleteStates();
    // Takes a branch from the current state
    void TakeBranch(int a_branch);
    // Confirms the current state
    void Confirm();
    // Set the functions of a state: entering, leaving, confirming
    void SetOnEnter(Widget* a_widget, const MenuCallback& a_callback);
    void SetOnEnter(const String& a_name, const MenuCallback& a_callback);
    void SetOnLeave(Widget* a_widget, const MenuCallback& a_callback);
    void SetOnLeave(const String& a_name, const MenuCallback& a_callback);
    void SetOnConfirm(Widget* a_widget, const MenuCallback& a_callback);
    void SetOnConfirm(const String& a_name, const MenuCallback& a_callback);
    MenuTreeState* AddState(const String& a_name);
    MenuTreeState* FindState(const String& a_name);

    /* 0x74 */ MenuTreeState* m_root;
    /* 0x78 */ MenuTreeState* m_current;
    /* 0x7C */ Array<MenuTreeState*> m_states;  // every state
};

// 0x802609D4
// Links a menu's items in a ring: branch 3 leads to the next item, branch 2 to the previous one
template <class T>
void LinkMenuItems(MenuTreeWidget* a_menu, T** a_items, unsigned int a_count) {
    for (unsigned int i = 1; i <= a_count; i++) {
        T* item = a_items[i - 1];
        T* next = i >= a_count ? a_items[0] : a_items[i];
        a_menu->SetBranch(item, 3, next);
        a_menu->SetBranch(next, 2, item);
    }
}

#endif
