// The file name is made up (the original's isn't known).
// The screens' script type: the functions scripts have for making a screen's widgets, showing and
// hiding it, and setting its fades and transitions. The names are made up.
#include "game/ui/unk_801E2EF4.h"
#include "game/ui/unk_801E1008.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "engine/system/unk_80020014.h"
#include "gmThread.h"
#include <string.h>

// unk_801EB138.cpp
extern gmType lbl_804E6A6C;

gmType lbl_804E6A50;
gmType lbl_804E6A54;

// 0x801E2EF4
// screen.AddWidget(name, type, [index or the widget to put it in front of])
int fn_801E2EF4(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_STRING_PARAM(name, 0);
        GM_CHECK_INT_PARAM(type, 1);
        int index = -1;
        if (a_thread->GetNumParams() == 3) {
            GM_STRING_PARAM(before, 2, "");
            if (strcmp(before, "") == 0) {
                GM_CHECK_INT_PARAM(i, 2);
                index = i;
            } else {
                Struct_801E8300* w = screen->fn_801E1774(name, type, before);
                if (w != 0) {
                    w->fn_vt10();
                    a_thread->PushUser(w->fn_801EAE0C());
                    return GM_OK;
                }
            }
        }
        Struct_801E8300* w = screen->fn_801E155C(name, type, index);
        if (w != 0) {
            w->fn_vt10();
            a_thread->PushUser(w->fn_801EAE0C());
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E31A0
// screen.RemoveWidget(widget)
int fn_801E31A0(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Struct_801E8300*, lbl_804E6A6C, w, 0);
        if (w != 0 && screen->fn_801E1C90(w)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E326C
// screen.RemoveAllWidgets()
int fn_801E326C(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (screen->fn_801E1DAC()) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801E3308
// screen.DuplicateWidget(name, newName, [index])
int fn_801E3308(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_STRING_PARAM(name, 0);
        GM_CHECK_STRING_PARAM(newName, 1);
        GM_INT_PARAM(index, 2, -1);
        Struct_801E8300* w = screen->fn_801E1E7C(name);
        Struct_801E8300* copy;
        if (w != 0) {
            switch (w->fn_vt2C()) {
            case 0:
                copy = screen->fn_801E155C(newName, 0, index);
                if (copy == 0 || !w->fn_vt20(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case 1:
                copy = screen->fn_801E155C(newName, 1, index);
                if (copy == 0 || !w->fn_vt20(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case 2:
                copy = screen->fn_801E155C(newName, 2, index);
                if (copy == 0 || !w->fn_vt20(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case 4:
                copy = screen->fn_801E155C(newName, 4, index);
                if (copy == 0 || !w->fn_vt20(copy)) {
                    return GM_EXCEPTION;
                }
                break;
            case 8:
                copy = screen->fn_801E155C(newName, 8, index);
                if (copy == 0 || !w->fn_vt20(copy)) {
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
            a_thread->PushUser(copy->fn_801EAE0C());
            return GM_OK;
        }
        return GM_EXCEPTION;
    }
    return GM_EXCEPTION;
}

// 0x801E36CC
// screen.GetWidget(name): the widget, or null
int fn_801E36CC(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        Struct_801E8300* w = screen->fn_801E1E7C(name);
        if (w != 0) {
            a_thread->PushUser(w->fn_801EAE0C());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E383C
// screen.GetWidgetIndex(name)
int fn_801E383C(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        a_thread->PushInt(screen->fn_801E1EF4(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E393C
// screen.GetName()
int fn_801E393C(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(screen->unk18.fn_80069074());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3A10
// screen.SetInteractType(type)
int fn_801E3A10(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        screen->unk44 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3AA8
// screen.SetVisible(visible)
int fn_801E3AA8(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        if (v == 1) {
            screen->unk68 = true;
        } else {
            screen->unk68 = false;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3B58
// screen.SetWidgetsVisible(visible)
int fn_801E3B58(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        if (v == 1) {
            screen->fn_801E2030(true);
        } else {
            screen->fn_801E2030(false);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3C28
// screen.IsVisible()
int fn_801E3C28(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        if (screen->unk68) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3D08
// screen.SetVerticalSpacing(spacing)
int fn_801E3D08(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(v, 0);
        screen->unk4C = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3DE0
// screen.GetVerticalSpacing()
int fn_801E3DE0(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(screen->unk4C);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3E84
// screen.GetJustify()
int fn_801E3E84(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(screen->unk48);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3F28
// screen.SetJustify(justify)
int fn_801E3F28(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        screen->unk48 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E3FC0
// screen.SetFade(alpha, [time])
int fn_801E3FC0(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_FLOAT_PARAM(alpha, 0);
            screen->fn_801E1FD8(alpha, 0.0f);
        } else if (a_thread->GetNumParams() == 2) {
            GM_CHECK_FLOAT_PARAM(alpha, 0);
            GM_CHECK_FLOAT_PARAM(time, 1);
            screen->fn_801E1FD8(alpha, time);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4178
// screen.GetFade()
int fn_801E4178(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(screen->unk50);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E421C
// screen.SetEnterTransition(type)
int fn_801E421C(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        screen->unk5C = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E42B4
// screen.GetEnterTransition()
int fn_801E42B4(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(screen->unk5C);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4358
// screen.SetExitTransition(type)
int fn_801E4358(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(v, 0);
        screen->unk60 = v;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E43F0
// screen.GetExitTransition()
int fn_801E43F0(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(screen->unk60);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4494
// screen.GetBackLayoutName()
int fn_801E4494(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(screen->unk30.fn_80069074());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E4568
// screen.GetState()
int fn_801E4568(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(screen->unk3C);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E460C
// screen.CacheResource(name, [type])
int fn_801E460C(gmThread* a_thread)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_thread->ThisUserCheckType(lbl_804E6A54);
    if (screen != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        GM_STRING_PARAM(type, 1, "");
        screen->fn_801E243C(name, type);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801E46FC
// screen.Activate()
int fn_801E46FC(gmThread* a_thread)
{
    return GM_OK;
}

// 0x801E4704
// (the garbage collector's mark callback: nothing to mark)
static void GM_CDECL fn_801E4704(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
}

// 0x801E4708
// The screen's script object is collected
static void GM_CDECL fn_801E4708(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark)
{
    Struct_801E1A2C* screen = (Struct_801E1A2C*)a_object->m_user;
    if (screen != 0) {
        screen->fn_801E2C8C();
    }
}

gmFunctionEntry lbl_8039EA0C[] = {
    { "AddWidget", fn_801E2EF4 },
    { "RemoveWidget", fn_801E31A0 },
    { "RemoveAllWidgets", fn_801E326C },
    { "DuplicateWidget", fn_801E3308 },
    { "GetWidget", fn_801E36CC },
    { "GetWidgetIndex", fn_801E383C },
    { "Activate", fn_801E46FC },
    { "GetName", fn_801E393C },
    { "SetInteractType", fn_801E3A10 },
    { "SetVisible", fn_801E3AA8 },
    { "SetWidgetsVisible", fn_801E3B58 },
    { "IsVisible", fn_801E3C28 },
    { "SetVerticalSpacing", fn_801E3D08 },
    { "GetVerticalSpacing", fn_801E3DE0 },
    { "GetJustify", fn_801E3E84 },
    { "SetJustify", fn_801E3F28 },
    { "SetFade", fn_801E3FC0 },
    { "GetFade", fn_801E4178 },
    { "SetEnterTransition", fn_801E421C },
    { "GetEnterTransition", fn_801E42B4 },
    { "SetExitTransition", fn_801E4358 },
    { "GetExitTransition", fn_801E43F0 },
    { "GetBackLayoutName", fn_801E4494 },
    { "GetState", fn_801E4568 },
    { "CacheResource", fn_801E460C },
};

// 0x801E4734
// Registers the screens' script type and functions
void fn_801E4734(gmMachine* a_machine)
{
    lbl_804E6A50 = a_machine->CreateUserType("displayLayout");
    lbl_804E6A54 = lbl_804E6A50;
    a_machine->RegisterTypeLibrary(lbl_804E6A50, lbl_8039EA0C, 25);
    a_machine->RegisterUserCallbacks(lbl_804E6A50, fn_801E4704, fn_801E4708, 0);
}
