// The file name is made up (the original's isn't known).
// The script type "displayLayout": making a layout's widgets, showing and hiding it, and its fades
// and transitions. Named after their script functions (real); the gmf prefix and the other names
// are made up.
#include "game/ui/DisplayLayoutLib.h"
#include "game/ui/DisplayLayout.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "gmThread.h"
#include <string.h>
#include "engine/macros.h"

// WidgetLib.cpp
extern gmType GM_DISPLAYWIDGET;

gmType s_displayLayoutType;
gmType GM_DISPLAYLAYOUT;

// 0x801E2EF4
// layout.AddWidget(name, type, [index, or the name of a widget to insert at])
int gmfDisplayLayoutAddWidget(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_STRING_PARAM(name, 0);
        GM_CHECK_INT_PARAM(type, 1);
        int index = -1;
        if (a_thread->GetNumParams() == 3) {
            GM_STRING_PARAM(before, 2, "");
            if (strcmp(before, "") == 0) {
                GM_CHECK_INT_PARAM(position, 2);
                index = position;
            } else {
                Widget* widget = layout->AddWidgetBefore(name, type, before);
                if (widget != 0) {
                    widget->Init();
                    a_thread->PushUser(widget->GetScriptObject());
                    return GM_OK;
                }
            }
        }
        Widget* widget = layout->AddWidget(name, type, index);
        if (widget != 0) {
            widget->Init();
            a_thread->PushUser(widget->GetScriptObject());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E31A0
// layout.RemoveWidget(widget)
int gmfDisplayLayoutRemoveWidget(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Widget*, GM_DISPLAYWIDGET, widget, 0);
        if (widget != 0 && layout->RemoveWidget(widget)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E326C
// layout.RemoveAllWidgets()
int gmfDisplayLayoutRemoveAllWidgets(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (layout->RemoveAllWidgets()) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E3308
// layout.DuplicateWidget(name, newName, [index]): only text, texture, slider, dummy and animated
// texture widgets
int gmfDisplayLayoutDuplicateWidget(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_STRING_PARAM(name, 0);
        GM_CHECK_STRING_PARAM(newName, 1);
        GM_INT_PARAM(index, 2, -1);
        Widget* widget = layout->GetWidget(name);
        Widget* copy;
        if (widget != 0) {
            switch (widget->GetType()) {
            case WT_TEXT:
                copy = layout->AddWidget(newName, WT_TEXT, index);
                if (copy == 0 || !widget->CopyTo(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case WT_TEXTURE:
                copy = layout->AddWidget(newName, WT_TEXTURE, index);
                if (copy == 0 || !widget->CopyTo(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case WT_SLIDER:
                copy = layout->AddWidget(newName, WT_SLIDER, index);
                if (copy == 0 || !widget->CopyTo(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case WT_DUMMY:
                copy = layout->AddWidget(newName, WT_DUMMY, index);
                if (copy == 0 || !widget->CopyTo(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case WT_ANIMATED_TEXTURE:
                copy = layout->AddWidget(newName, WT_ANIMATED_TEXTURE, index);
                if (copy == 0 || !widget->CopyTo(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            default:
                return GM_EXCEPTION;
            }
        } else {
            return GM_EXCEPTION;
        }
        if (copy != 0) {
            a_thread->PushUser(copy->GetScriptObject());
            return GM_OK;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x801E36CC
// layout.GetWidget(name): the widget, or NULL
int gmfDisplayLayoutGetWidget(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        Widget* widget = layout->GetWidget(name);
        if (widget != 0) {
            a_thread->PushUser(widget->GetScriptObject());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E383C
// layout.GetWidgetIndex(name)
int gmfDisplayLayoutGetWidgetIndex(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        a_thread->PushInt(layout->GetWidgetIndex(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E393C
// layout.GetName()
int gmfDisplayLayoutGetName(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(layout->m_name.CStr());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3A10
// layout.SetInteractType(type)
int gmfDisplayLayoutSetInteractType(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(type, 0);
        layout->m_interactType = type;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3AA8
// layout.SetVisible(visible)
int gmfDisplayLayoutSetVisible(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(visible, 0);
        if (visible == 1) {
            layout->m_visible = true;
        } else {
            layout->m_visible = false;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3B58
// layout.SetWidgetsVisible(visible)
int gmfDisplayLayoutSetWidgetsVisible(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(visible, 0);
        if (visible == 1) {
            layout->SetWidgetsVisible(true);
        } else {
            layout->SetWidgetsVisible(false);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3C28
// layout.IsVisible()
int gmfDisplayLayoutIsVisible(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (layout->m_visible) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3D08
// layout.SetVerticalSpacing(spacing)
int gmfDisplayLayoutSetVerticalSpacing(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(spacing, 0);
        layout->m_verticalSpacing = spacing;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3DE0
// layout.GetVerticalSpacing()
int gmfDisplayLayoutGetVerticalSpacing(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(layout->m_verticalSpacing);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3E84
// layout.GetJustify()
int gmfDisplayLayoutGetJustify(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(layout->m_justify);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3F28
// layout.SetJustify(justify)
int gmfDisplayLayoutSetJustify(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(justify, 0);
        layout->m_justify = justify;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3FC0
// layout.SetFade(alpha, [time])
int gmfDisplayLayoutSetFade(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_FLOAT_PARAM(alpha, 0);
            layout->SetFade(alpha, 0.0f);
        } else if (a_thread->GetNumParams() == 2) {
            GM_CHECK_FLOAT_PARAM(alpha, 0);
            GM_CHECK_FLOAT_PARAM(time, 1);
            layout->SetFade(alpha, time);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4178
// layout.GetFade()
int gmfDisplayLayoutGetFade(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(layout->m_fade);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E421C
// layout.SetEnterTransition(type)
int gmfDisplayLayoutSetEnterTransition(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(transition, 0);
        layout->m_enterTransition = transition;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E42B4
// layout.GetEnterTransition()
int gmfDisplayLayoutGetEnterTransition(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(layout->m_enterTransition);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4358
// layout.SetExitTransition(type)
int gmfDisplayLayoutSetExitTransition(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(transition, 0);
        layout->m_exitTransition = transition;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E43F0
// layout.GetExitTransition()
int gmfDisplayLayoutGetExitTransition(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(layout->m_exitTransition);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4494
// layout.GetBackLayoutName()
int gmfDisplayLayoutGetBackLayoutName(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(layout->m_backLayoutName.CStr());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4568
// layout.GetState()
int gmfDisplayLayoutGetState(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(layout->m_state);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E460C
// layout.CacheResource(name, [type])
int gmfDisplayLayoutCacheResource(gmThread* a_thread)
{
    DisplayLayout* layout = (DisplayLayout*)a_thread->ThisUserCheckType(GM_DISPLAYLAYOUT);
    if (layout != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        GM_STRING_PARAM(type, 1, "");
        layout->CacheResource(name, type);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E46FC
// layout.Activate()
int gmfDisplayLayoutActivate(gmThread* a_thread)
{
    return GM_OK;
}

// 0x801E4704
// Nothing to mark
static void GM_CDECL DisplayLayoutGCTrace(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
}

// 0x801E4708
static void GM_CDECL DisplayLayoutGCDestruct(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
    DisplayLayout* layout = (DisplayLayout*)a_object->m_user;
    if (layout != 0) {
        layout->ClearScriptObject();
    }
}

gmFunctionEntry s_displayLayoutLib[] = {
    { "AddWidget", gmfDisplayLayoutAddWidget },
    { "RemoveWidget", gmfDisplayLayoutRemoveWidget },
    { "RemoveAllWidgets", gmfDisplayLayoutRemoveAllWidgets },
    { "DuplicateWidget", gmfDisplayLayoutDuplicateWidget },
    { "GetWidget", gmfDisplayLayoutGetWidget },
    { "GetWidgetIndex", gmfDisplayLayoutGetWidgetIndex },
    { "Activate", gmfDisplayLayoutActivate },
    { "GetName", gmfDisplayLayoutGetName },
    { "SetInteractType", gmfDisplayLayoutSetInteractType },
    { "SetVisible", gmfDisplayLayoutSetVisible },
    { "SetWidgetsVisible", gmfDisplayLayoutSetWidgetsVisible },
    { "IsVisible", gmfDisplayLayoutIsVisible },
    { "SetVerticalSpacing", gmfDisplayLayoutSetVerticalSpacing },
    { "GetVerticalSpacing", gmfDisplayLayoutGetVerticalSpacing },
    { "GetJustify", gmfDisplayLayoutGetJustify },
    { "SetJustify", gmfDisplayLayoutSetJustify },
    { "SetFade", gmfDisplayLayoutSetFade },
    { "GetFade", gmfDisplayLayoutGetFade },
    { "SetEnterTransition", gmfDisplayLayoutSetEnterTransition },
    { "GetEnterTransition", gmfDisplayLayoutGetEnterTransition },
    { "SetExitTransition", gmfDisplayLayoutSetExitTransition },
    { "GetExitTransition", gmfDisplayLayoutGetExitTransition },
    { "GetBackLayoutName", gmfDisplayLayoutGetBackLayoutName },
    { "GetState", gmfDisplayLayoutGetState },
    { "CacheResource", gmfDisplayLayoutCacheResource },
};

// 0x801E4734
void BindDisplayLayoutLib(gmMachine* a_machine)
{
    GM_DISPLAYLAYOUT = a_machine->CreateUserType("displayLayout");
    s_displayLayoutType = GM_DISPLAYLAYOUT;
    a_machine->RegisterTypeLibrary(s_displayLayoutType, s_displayLayoutLib, ARRAY_SIZE(s_displayLayoutLib));
    a_machine->RegisterUserCallbacks(s_displayLayoutType, DisplayLayoutGCTrace, DisplayLayoutGCDestruct, 0);
}
