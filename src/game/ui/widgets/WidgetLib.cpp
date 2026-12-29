// The file name is made up (the original's isn't known).
// The widgets' script type ("displayModule") and its script functions, for the base widget and each
// kind of widget. The script functions' names are real, the rest made up, and unknown things keep
// their address names.
#include "game/ui/widgets/Widget.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/widgets/ObjectWidget.h"
#include "game/ui/widgets/ToggleWidget.h"
#include "game/ui/widgets/AnimatedTextureWidget.h"
#include "game/ui/widgets/StopWidgetEffect.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/widgets/SliderWidget.h"
#include "game/ui/widgets/TextWidget.h"
#include "engine/world/World.h"
#include "engine/objects/GameObject.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "game/ui/widgets/SpinnerWidget.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "gmArrayLib.h"
#include "engine/macros.h"
#include <stdio.h>
#include <string.h>
#include <new>

// The widgets' script type, twice: the script functions check against GM_DISPLAYWIDGET
gmType s_widgetType;
gmType GM_DISPLAYWIDGET;

// A parameter as a float, or a_default if it isn't there or isn't a number
static inline float OptionalFloat(gmThread* a_thread, int a_index, float a_default) {
    if (a_index >= a_thread->GetNumParams()) {
        return a_default;
    }
    const gmVariable& value = a_thread->Param(a_index);
    if (value.m_type == GM_FLOAT) {
        return value.m_value.m_float;
    }
    if (value.m_type == GM_INT) {
        return (float)value.m_value.m_int;
    }
    return a_default;
}

// Limits of TextWidget::m_jiggleProperties
#pragma push
#pragma explicit_zero_data on
float g_minJiggleX = 0.0f;
float g_maxJiggleX = 1.0f;
float g_minJiggleY = 0.0f;
float g_maxJiggleY = 1.0f;
#pragma pop

// Named after their script functions (real); the gmf prefix is made up

// 0x801EB138
int gmfWidgetGetLayoutName(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        const String& name = widget->m_layout != 0 ? widget->m_layout->m_name : String::EmptyString();
        a_thread->PushNewString(name.m_chars);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB224
int gmfWidgetGetName(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(widget->m_name.m_chars);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB2F8
int gmfWidgetSetExtents(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        GM_CHECK_FLOAT_PARAM(width, 0);
        GM_CHECK_FLOAT_PARAM(height, 1);
        Vector2 size;
        size.x = width;
        size.y = height;
        widget->SetExtents(&size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB454
int gmfWidgetGetExtents(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        float width = widget->m_extents.x;
        float height = widget->m_extents.y;
        array->SetAt(0, gmVariable(width));
        array->SetAt(1, gmVariable(height));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB5A0
int gmfWidgetSetAlpha(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(alpha, 0);
        widget->SetAlpha(alpha, OptionalFloat(a_thread, 1, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB6D4
int gmfWidgetStopAlpha(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->StopEffect(EFFECT_KIND_ALPHA);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB76C
int gmfWidgetGetAlpha(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(widget->m_alpha);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB810
int gmfWidgetSetFade(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(fade, 0);
        widget->m_fade = fade;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB8E8
int gmfWidgetGetFade(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(widget->m_fade);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EB98C
int gmfWidgetGetHierachyFade(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(widget->GetHierachyFade());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBA58
int gmfWidgetSetRGB(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_INT_PARAM(red, 0);
        GM_CHECK_INT_PARAM(green, 1);
        GM_CHECK_INT_PARAM(blue, 2);
        float time = OptionalFloat(a_thread, 3, 0.0f);
        WidgetColor color;
        color.m_red = red;
        color.m_green = green;
        color.m_blue = blue;
        color.m_alpha = 0;
        widget->SetRGB(&color, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBBAC
int gmfWidgetStopRGB(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->StopEffect(EFFECT_KIND_COLOR);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBC44
int gmfWidgetSetScale(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(scale, 0);
        float time = OptionalFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, EASE_LINEAR);
        widget->SetScale(scale, scale, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBDB4
int gmfWidgetSetScaleX(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(scaleX, 0);
        float time = OptionalFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, EASE_LINEAR);
        widget->SetScaleX(scaleX, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EBF20
int gmfWidgetSetScaleY(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(scaleY, 0);
        float time = OptionalFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, EASE_LINEAR);
        widget->SetScaleY(scaleY, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC08C
int gmfWidgetSetScaleXY(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(scaleX, 0);
        GM_CHECK_FLOAT_PARAM(scaleY, 1);
        float time = OptionalFloat(a_thread, 2, 0.0f);
        int mode = a_thread->ParamInt(3, EASE_LINEAR);
        widget->SetScale(scaleX, scaleY, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC24C
int gmfWidgetStopScale(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->StopEffect(EFFECT_KIND_SCALE);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC2E4
int gmfWidgetGetScale(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        array->SetAt(0, gmVariable(widget->m_scaleX));
        array->SetAt(1, gmVariable(widget->m_scaleY));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC430
int gmfWidgetSetThrob(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(min, 0);
        GM_CHECK_FLOAT_PARAM(max, 1);
        GM_CHECK_FLOAT_PARAM(period, 2);
        float time = OptionalFloat(a_thread, 3, 0.0f);
        if (period > 0.000001f) {
            widget->SetThrob(min, max, period, time);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801EC618
int gmfWidgetStopThrob(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        widget->StopThrob(OptionalFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC6FC
int gmfWidgetSetWobble(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(min, 0);
        GM_CHECK_FLOAT_PARAM(max, 1);
        GM_CHECK_FLOAT_PARAM(period, 2);
        float time = OptionalFloat(a_thread, 3, 0.0f);
        if (period > 0.000001f) {
            widget->SetWobble(min, max, period, time);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801EC8E4
int gmfWidgetStopWobble(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        widget->StopWobble(OptionalFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EC9C8
int gmfWidgetSetFlash(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(period, 0);
        if (period > 0.000001f) {
            widget->SetFlash(period);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801ECAAC
int gmfWidgetStopFlash(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        widget->StopFlash(a_thread->ParamInt(0, 0) != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECB70
int gmfWidgetGetState(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_state);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECC14
int gmfWidgetGetType(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->GetType());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECCEC
int gmfWidgetGetPosition(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        array->SetAt(0, gmVariable(widget->m_x));
        array->SetAt(1, gmVariable(widget->m_y));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECE38
int gmfWidgetSetPosition(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(posX, 0);
        GM_CHECK_FLOAT_PARAM(posY, 1);
        float time = OptionalFloat(a_thread, 2, 0.0f);
        int mode = a_thread->ParamInt(3, EASE_LINEAR);
        widget->SetPosition(posX, posY, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ECFF8
int gmfWidgetStopPosition(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->StopEffect(EFFECT_KIND_POSITION);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED090
// The second argument also does its children
int gmfWidgetSetVisible(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(visible, 0);
        widget->SetVisible(visible != 0);
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(children, 1);
            if (children != 0) {
                for (int i = 0; i < (int)widget->m_children.m_size; i++) {
                    widget->GetChildByIndex(i)->SetVisible(visible != 0);
                }
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED1FC
int gmfWidgetIsVisible(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_isVisible);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED2A0
int gmfWidgetSetDisabled(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(disabled, 0);
        if (disabled == 1) {
            widget->m_disabled = true;
        } else {
            widget->m_disabled = false;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED350
int gmfWidgetIsDisabled(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_disabled);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED3F4
int gmfWidgetSetUseLayout(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(useLayout, 0);
        if (useLayout == 1) {
            widget->m_useLayout = true;
        } else {
            widget->m_useLayout = false;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED4A4
int gmfWidgetGetUseLayout(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_useLayout);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED548
int gmfWidgetSetJustify(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(justify, 0);
        widget->m_justify = justify;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED5E0
int gmfWidgetChangeJustify(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(justify, 0);
        widget->ChangeJustify(justify);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED694
int gmfWidgetGetJustify(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_justify);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED738
int gmfWidgetBringToFront(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->BringToFront();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED7CC
int gmfWidgetSendToBack(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->SendToBack();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED860
int gmfWidgetAttachChild(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Widget*, GM_DISPLAYWIDGET, child, 0);
        widget->AttachChild(child);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801ED924
int gmfWidgetDetachChild(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        widget->DetachChild(String(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDA08
int gmfWidgetDetachChildren(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->DetachChildren();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDAA8
int gmfWidgetSetPosRelativeToParent(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        int count = a_thread->GetNumParams();
        if (count > 2) {
            return GM_EXCEPTION;
        }
        bool relative = false;
        if (count == 1 || count == 2) {
            GM_CHECK_INT_PARAM(value, 0);
            if (value == 1) {
                relative = true;
            }
        }
        bool fromAnchor = false;
        if (count == 2) {
            GM_CHECK_INT_PARAM(value, 1);
            if (value == 1) {
                fromAnchor = true;
            }
        }
        widget->SetPosRelativeToParent(relative, fromAnchor);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDBB8
int gmfWidgetGetPosRelativeToParent(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_posRelativeToParent);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDC5C
int gmfWidgetSetRotationRelativeToParent(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        if (a_thread->GetNumParams() > 1) {
            return GM_EXCEPTION;
        }
        GM_CHECK_INT_PARAM(relative, 0);
        widget->m_rotationRelativeToParent = relative != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDD00
int gmfWidgetGetRotationRelativeToParent(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_rotationRelativeToParent);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDDA4
int gmfWidgetSetParentAnchorPoint(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(anchorX, 0);
        GM_CHECK_FLOAT_PARAM(anchorY, 1);
        widget->m_parentAnchorX = anchorX;
        widget->m_parentAnchorY = anchorY;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EDED4
int gmfWidgetGetParentAnchorPoint(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        array->SetAt(0, gmVariable(widget->m_parentAnchorX));
        array->SetAt(1, gmVariable(widget->m_parentAnchorY));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE020
int gmfWidgetGetChildByName(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        Widget* child = widget->GetChildByName(String(name));
        if (child != 0) {
            a_thread->PushUser(child->GetScriptObject());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE190
int gmfWidgetGetChildByIndex(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(index, 0);
        Widget* child = widget->GetChildByIndex(index);
        if (child != 0) {
            a_thread->PushUser(child->GetScriptObject());
        } else {
            a_thread->PushNull();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE2D4
int gmfWidgetGetChildCount(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_children.m_size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE378
int gmfWidgetDestroy(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        widget->Destroy(a_thread->ParamInt(0, 1) != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE43C
// Not written: it always fails
int gmfWidgetDuplicate(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
    }
    return GM_EXCEPTION;
}

// 0x801EE4AC
int gmfWidgetDefaultOnWidgetFocus(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        DefaultOnWidgetFocus(widget);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE528
int gmfWidgetDefaultOnWidgetLoseFocus(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        DefaultOnWidgetLoseFocus(widget);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE5A4
// Sets its text, or with two numbers the id of its string
int gmfTextWidgetSetText(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        if (a_thread->GetNumParams() == 2) {
            String id;
            GM_CHECK_INT_PARAM(first, 0);
            GM_CHECK_INT_PARAM(second, 1);
            id.Format("%i-%i", first, second);
            widget->SetTextId(id);
        } else {
            GM_CHECK_STRING_PARAM(text, 0);
            widget->SetText(String(text));
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE728
int gmfTextWidgetGetText(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(widget->GetText()->m_chars);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE810
int gmfTextWidgetSetFont(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(font, 0);
        widget->SetFont(String(font));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE8E8
int gmfTextWidgetGetFont(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(widget->m_font.m_chars);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EE9BC
int gmfTextWidgetSetStyle(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(style, 0);
        widget->m_style = style;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEA54
int gmfTextWidgetGetStyle(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_style);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEAF8
int gmfTextWidgetSetJiggleProperties(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(jiggleX, 0);
        GM_CHECK_FLOAT_PARAM(jiggleY, 1);
        jiggleX = Clamp(jiggleX, g_minJiggleX, g_maxJiggleX);
        jiggleY = Clamp(jiggleY, g_minJiggleY, g_maxJiggleY);
        Vector2 jiggle(jiggleX, jiggleY);
        widget->SetJiggle(jiggle);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEC90
int gmfTextWidgetGetJiggleProperties(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        TextWidgetJiggle jiggle = widget->m_jiggleProperties;
        gmVariable jiggleX;
        jiggleX.SetFloat(jiggle.m_x);
        array->SetAt(0, jiggleX);
        gmVariable jiggleY;
        jiggleY.SetFloat(jiggle.m_y);
        array->SetAt(1, jiggleY);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEDEC
int gmfTextWidgetSetTextWrapMultiplier(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(multiplier, 0);
        widget->m_textWrapMultiplier = multiplier;
        widget->m_needsWrap = true;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEECC
int gmfTextWidgetGetTextWrapMultiplier(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(widget->m_textWrapMultiplier);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EEF70
int gmfTextWidgetSetShadowOffset(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(offsetX, 0);
        GM_CHECK_FLOAT_PARAM(offsetY, 1);
        widget->m_shadowOffsetX = offsetX;
        widget->m_shadowOffsetY = offsetY;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF0A0
int gmfTextWidgetSetShadowColor(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(red, 0);
        GM_CHECK_INT_PARAM(green, 1);
        GM_CHECK_INT_PARAM(blue, 2);
        if (a_thread->GetNumParams() == 4) {
            GM_CHECK_INT_PARAM(alpha, 3);
        }
        widget->m_shadowColor.m_alpha = 0xFF;
        widget->m_shadowColor.m_red = red;
        widget->m_shadowColor.m_green = green;
        widget->m_shadowColor.m_blue = blue;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF194
int gmfTextWidgetSetCharSpacing(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(spacing, 0);
        widget->SetCharSpacing(spacing);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF248
int gmfTextWidgetGetLineSpacing(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(widget->m_lineSpacing);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF2EC
int gmfTextWidgetSetLineSpacing(gmThread* a_thread) {
    TextWidget* widget = (TextWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(spacing, 0);
        widget->m_lineSpacing = spacing;
        widget->m_needsWrap = true;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF3CC
int gmfTextureWidgetSetTexture(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(texture, 0);
        widget->SetTexture(String(texture));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF4A4
int gmfTextureWidgetGetTexture(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(widget->m_textureName.m_chars);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF578
// Takes four numbers, or a string holding them
int gmfTextureWidgetSetTextureUV(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_STRING_PARAM(text, 0);
            float u0;
            float v0;
            float u1;
            float v1;
#if AVOID_UB || FIX_BUGS
            // start as the whole texture
            u0 = 0.0f;
            v0 = 0.0f;
            u1 = 1.0f;
            v1 = 1.0f;
#endif
            //! @bug: a string with fewer than four numbers leaves the others uninitialized. The
            //! scripts' strings all have four.
            sscanf(text, "%f,%f,%f,%f", &u0, &v0, &u1, &v1);
            widget->SetTextureUV(u0, v0, u1, v1, 0.0f, EASE_LINEAR);
        } else {
            GM_CHECK_FLOAT_PARAM(u0, 0);
            GM_CHECK_FLOAT_PARAM(v0, 1);
            GM_CHECK_FLOAT_PARAM(u1, 2);
            GM_CHECK_FLOAT_PARAM(v1, 3);
            widget->SetTextureUV(u0, v0, u1, v1, 0.0f, EASE_LINEAR);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF7E4
int gmfTextureWidgetGetTextureUV(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 4);
        a_thread->PushNewUser(array, GM_ARRAY);
        float uv[4];
        widget->GetTextureUV(uv);
        array->SetAt(0, gmVariable(uv[0]));
        array->SetAt(1, gmVariable(uv[1]));
        array->SetAt(2, gmVariable(uv[2]));
        array->SetAt(3, gmVariable(uv[3]));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EF994
int gmfTextureWidgetSetDimensions(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(width, 0);
        GM_CHECK_FLOAT_PARAM(height, 1);
        widget->SetDimensions(width, height);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFAD8
int gmfTextureWidgetGetDimensions(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        array->SetAt(0, gmVariable(widget->m_dimensions.x));
        array->SetAt(1, gmVariable(widget->m_dimensions.y));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFC24
int gmfTextureWidgetSetAddressMode(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(mode, 0);
        widget->m_addressMode = mode;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFCBC
int gmfTextureWidgetGetAddressMode(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_addressMode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFD60
int gmfTextureWidgetSetFlipType(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(flipType, 0);
        widget->m_flipType = flipType;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFDF8
int gmfTextureWidgetGetFlipType(gmThread* a_thread) {
    TextureWidget* widget = (TextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_flipType);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801EFE9C
// In degrees
int gmfTextureWidgetSetRotation(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(angle, 0);
        float time = OptionalFloat(a_thread, 1, 0.0f);
        int mode = a_thread->ParamInt(2, EASE_LINEAR);
        widget->SetRotation(0.017453292f * angle, time, mode);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0000
int gmfTextureWidgetStopRotation(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->StopEffect(EFFECT_KIND_ROTATION);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0098
// In degrees
int gmfTextureWidgetGetRotation(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(57.295776f * widget->m_rotation);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0144
int gmfTextureWidgetSetSpin(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(speed, 0);
        float time = OptionalFloat(a_thread, 1, 0.0f);
        widget->SetSpin(0.017453292f * speed, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0280
int gmfTextureWidgetStopSpin(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        widget->StopSpin(OptionalFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0364
int gmfTextureWidgetSetRock(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(angle, 0);
        GM_CHECK_FLOAT_PARAM(period, 1);
        float time = OptionalFloat(a_thread, 2, 0.0f);
        if (period > 0.000001f) {
            widget->SetRock(0.017453292f * angle, period, time);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801F0500
int gmfTextureWidgetStopRock(gmThread* a_thread) {
    Widget* widget = (Widget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        widget->StopRock(OptionalFloat(a_thread, 0, 0.0f));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F05E4
int gmfObjectWidgetSetObject(gmThread* a_thread) {
    ObjectWidget* widget = (ObjectWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        GameObject* object = g_world->FindObject(name);
        widget->SetObject(object != 0 ? object->m_handle : GameObjectHandle());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F06B8
int gmfObjectWidgetSetObjectOffset(gmThread* a_thread) {
    ObjectWidget* widget = (ObjectWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(offsetX, 0);
        GM_CHECK_FLOAT_PARAM(offsetY, 1);
        GM_CHECK_FLOAT_PARAM(offsetZ, 2);
        widget->SetObjectOffset(offsetX, offsetY, offsetZ);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0838
int gmfObjectWidgetSetObjectRot(gmThread* a_thread) {
    ObjectWidget* widget = (ObjectWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(rotX, 0);
        GM_CHECK_FLOAT_PARAM(rotY, 1);
        GM_CHECK_FLOAT_PARAM(rotZ, 2);
        widget->SetObjectRot(0.017453292f * rotX, 0.017453292f * rotY, 0.017453292f * rotZ);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F09C8
int gmfObjectWidgetSetObjectRotSpeed(gmThread* a_thread) {
    ObjectWidget* widget = (ObjectWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_FLOAT_PARAM(speedX, 0);
        GM_CHECK_FLOAT_PARAM(speedY, 1);
        GM_CHECK_FLOAT_PARAM(speedZ, 2);
        widget->SetObjectRotSpeed(0.017453292f * speedX, 0.017453292f * speedY, 0.017453292f * speedZ);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0B58
int gmfSliderWidgetSetSliderValue(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_FLOAT_PARAM(value, 0);
            widget->SetSliderValue(value, 0.0f);
        } else {
            GM_CHECK_FLOAT_PARAM(value, 0);
            GM_CHECK_FLOAT_PARAM(time, 1);
            widget->SetSliderValue(value, time);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0D08
int gmfSliderWidgetGetSliderValue(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushFloat(widget->m_sliderValue);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0DAC
int gmfSliderWidgetSetIndicatorWidget(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        widget->SetIndicatorWidget(String(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0E84
int gmfSliderWidgetGetIndicatorWidget(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(widget->GetIndicatorWidget().m_chars);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F0F60
int gmfSliderWidgetSetSliderType(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(type, 0);
        widget->SetSliderType(type);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1014
int gmfSliderWidgetGetSliderType(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_sliderType);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F10B8
int gmfSliderWidgetGetSliderPadding(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        float startPadding = widget->m_startPadding;
        float endPadding = widget->m_endPadding;
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 2);
        a_thread->PushNewUser(array, GM_ARRAY);
        array->SetAt(0, gmVariable(startPadding));
        array->SetAt(1, gmVariable(endPadding));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F121C
int gmfSliderWidgetSetSliderPadding(gmThread* a_thread) {
    SliderWidget* widget = (SliderWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(startPadding, 0);
        GM_CHECK_FLOAT_PARAM(endPadding, 1);
        widget->m_startPadding = startPadding;
        widget->m_endPadding = endPadding;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F134C
int gmfToggleWidgetSetToggleState(gmThread* a_thread) {
    ToggleWidget* widget = (ToggleWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(state, 0);
        widget->SetToggleState(state >= 1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1414
int gmfToggleWidgetGetToggleState(gmThread* a_thread) {
    ToggleWidget* widget = (ToggleWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_toggleState);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F14B8
int gmfToggleWidgetSetToggleType(gmThread* a_thread) {
    ToggleWidget* widget = (ToggleWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(type, 0);
        widget->SetToggleType(type);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F156C
int gmfToggleWidgetGetToggleType(gmThread* a_thread) {
    ToggleWidget* widget = (ToggleWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_toggleType);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1610
int gmfToggleWidgetSetWidget(gmThread* a_thread) {
    ToggleWidget* widget = (ToggleWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        if (a_thread->GetNumParams() == 2) {
            GM_CHECK_INT_PARAM(state, 0);
            GM_CHECK_STRING_PARAM(name, 1);
            widget->SetWidget(state >= 1, false, String(name));
        } else if (a_thread->GetNumParams() == 3) {
            GM_CHECK_INT_PARAM(state, 0);
            GM_CHECK_INT_PARAM(second, 1);
            GM_CHECK_STRING_PARAM(name, 2);
            widget->SetWidget(state >= 1, second >= 1, String(name));
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F17C0
int gmfToggleWidgetGetWidget(gmThread* a_thread) {
    ToggleWidget* widget = (ToggleWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_INT_PARAM(state, 0);
            a_thread->PushNewString(widget->GetWidget(state >= 1, false)->m_chars);
        } else if (a_thread->GetNumParams() == 2) {
            GM_CHECK_INT_PARAM(state, 0);
            GM_CHECK_INT_PARAM(second, 1);
            a_thread->PushNewString(widget->GetWidget(state >= 1, second >= 1)->m_chars);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1974
int gmfSpinnerWidgetSetSpinnerIndex(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(index, 0);
        widget->SetSpinnerIndex(index, true);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1A2C
int gmfSpinnerWidgetGetSpinnerIndex(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_spinnerIndex);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1AD0
int gmfSpinnerWidgetGetSpinnerCount(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushInt(widget->m_widgetNames.m_size);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1B74
int gmfSpinnerWidgetAttachWidget(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        a_thread->PushInt(widget->AttachWidget(String(name)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1C88
int gmfSpinnerWidgetRemoveWidget(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        widget->RemoveWidget(String(name));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1D60
int gmfSpinnerWidgetGetIndexOfWidget(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        a_thread->PushInt(widget->GetIndexOfWidget(String(name)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1E74
int gmfSpinnerWidgetGetWidgetAtIndex(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(index, 0);
        a_thread->PushNewString(widget->GetWidgetAtIndex(index).CStr());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F1F80
int gmfSpinnerWidgetGetCurrentWidget(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        a_thread->PushNewString(widget->GetCurrentWidget().CStr());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F206C
int gmfSpinnerWidgetSetArrowPadding(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(padding, 0);
        widget->m_arrowPadding = padding;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2144
int gmfSpinnerWidgetGetArrowPadding(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        //! @bug: pushes the current widget's name, not the arrow padding. No script calls
        //! GetArrowPadding, so nothing uses this.
#if FIX_BUGS
        a_thread->PushFloat(widget->m_arrowPadding);
#else
        a_thread->PushNewString(widget->GetCurrentWidget().CStr());
#endif
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2230
int gmfSpinnerWidgetIncrementSpinner(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->IncrementSpinner();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F22C4
int gmfSpinnerWidgetDecrementSpinner(gmThread* a_thread) {
    SpinnerWidget* widget = (SpinnerWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->DecrementSpinner();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2358
int gmfAnimatedTextureWidgetSetCellSize(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(size, 0);
        widget->m_cellSize = size;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2430
int gmfAnimatedTextureWidgetSetDefaultCycleTime(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_FLOAT_PARAM(time, 0);
        widget->m_defaultCycleTime = time;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2508
int gmfAnimatedTextureWidgetAddRenderListElement(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_INT_PARAM(frame, 0);
        GM_CHECK_FLOAT_PARAM(time, 1);
        widget->AddRenderListElement(frame, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F2610
int gmfAnimatedTextureWidgetRemoveRenderListElement(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(frame, 0);
        widget->RemoveRenderListElement(frame);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F26C4
int gmfAnimatedTextureWidgetSetEnabledState(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(enabled, 0);
        widget->m_enabledState = enabled;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F275C
int gmfAnimatedTextureWidgetSetPausedState(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(paused, 0);
        widget->SetPausedState(paused != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F281C
int gmfAnimatedTextureWidgetResetCycle(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(0);
        widget->ResetCycle();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801F28B0
int gmfAnimatedTextureWidgetScaleCellSize(gmThread* a_thread) {
    AnimatedTextureWidget* widget = (AnimatedTextureWidget*)a_thread->ThisUserCheckType(GM_DISPLAYWIDGET);
    if (widget != 0) {
        GM_CHECK_NUM_PARAMS(1);
        Vector2 scaleXY;
        Vector2 scale;
        if (a_thread->GetNumParams() == 1) {
            GM_CHECK_FLOAT_PARAM(value, 0);
            scale.x = scale.y = value;
            widget->ScaleCellSize(&scale);
        }
        if (a_thread->GetNumParams() == 2) {
            GM_CHECK_FLOAT_PARAM(scaleX, 0);
            GM_CHECK_FLOAT_PARAM(scaleY, 1);
            scaleXY.x = scaleX;
            scaleXY.y = scaleY;
            widget->ScaleCellSize(&scaleXY);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_widgetLib[] = {
    {"GetLayoutName", gmfWidgetGetLayoutName},
    {"GetName", gmfWidgetGetName},
    {"SetExtents", gmfWidgetSetExtents},
    {"GetExtents", gmfWidgetGetExtents},
    {"SetAlpha", gmfWidgetSetAlpha},
    {"StopAlpha", gmfWidgetStopAlpha},
    {"GetAlpha", gmfWidgetGetAlpha},
    {"SetFade", gmfWidgetSetFade},
    {"GetFade", gmfWidgetGetFade},
    {"GetHierachyFade", gmfWidgetGetHierachyFade},
    {"SetRGB", gmfWidgetSetRGB},
    {"StopRGB", gmfWidgetStopRGB},
    {"SetScale", gmfWidgetSetScale},
    {"SetScaleX", gmfWidgetSetScaleX},
    {"SetScaleY", gmfWidgetSetScaleY},
    {"SetScaleXY", gmfWidgetSetScaleXY},
    {"StopScale", gmfWidgetStopScale},
    {"GetScale", gmfWidgetGetScale},
    {"SetThrob", gmfWidgetSetThrob},
    {"StopThrob", gmfWidgetStopThrob},
    {"SetWobble", gmfWidgetSetWobble},
    {"StopWobble", gmfWidgetStopWobble},
    {"SetFlash", gmfWidgetSetFlash},
    {"StopFlash", gmfWidgetStopFlash},
    {"GetState", gmfWidgetGetState},
    {"GetType", gmfWidgetGetType},
    {"GetPosition", gmfWidgetGetPosition},
    {"SetPosition", gmfWidgetSetPosition},
    {"StopPosition", gmfWidgetStopPosition},
    {"SetVisible", gmfWidgetSetVisible},
    {"IsVisible", gmfWidgetIsVisible},
    {"SetDisabled", gmfWidgetSetDisabled},
    {"IsDisabled", gmfWidgetIsDisabled},
    {"SetUseLayout", gmfWidgetSetUseLayout},
    {"GetUseLayout", gmfWidgetGetUseLayout},
    {"GetJustify", gmfWidgetGetJustify},
    {"SetJustify", gmfWidgetSetJustify},
    {"ChangeJustify", gmfWidgetChangeJustify},
    {"BringToFront", gmfWidgetBringToFront},
    {"SendToBack", gmfWidgetSendToBack},
    {"AttachChild", gmfWidgetAttachChild},
    {"DetachChild", gmfWidgetDetachChild},
    {"DetachChildren", gmfWidgetDetachChildren},
    {"SetPosRelativeToParent", gmfWidgetSetPosRelativeToParent},
    {"GetPosRelativeToParent", gmfWidgetGetPosRelativeToParent},
    {"SetRotationRelativeToParent", gmfWidgetSetRotationRelativeToParent},
    {"GetRotationRelativeToParent", gmfWidgetGetRotationRelativeToParent},
    {"SetParentAnchorPoint", gmfWidgetSetParentAnchorPoint},
    {"GetParentAnchorPoint", gmfWidgetGetParentAnchorPoint},
    {"GetChildByName", gmfWidgetGetChildByName},
    {"GetChildByIndex", gmfWidgetGetChildByIndex},
    {"GetChildCount", gmfWidgetGetChildCount},
    {"Destroy", gmfWidgetDestroy},
    {"Duplicate", gmfWidgetDuplicate},
    {"DefaultOnWidgetFocus", gmfWidgetDefaultOnWidgetFocus},
    {"DefaultOnWidgetLoseFocus", gmfWidgetDefaultOnWidgetLoseFocus},
};

gmFunctionEntry s_textWidgetLib[] = {
    {"SetText", gmfTextWidgetSetText},
    {"GetText", gmfTextWidgetGetText},
    {"SetFont", gmfTextWidgetSetFont},
    {"GetFont", gmfTextWidgetGetFont},
    {"SetStyle", gmfTextWidgetSetStyle},
    {"GetStyle", gmfTextWidgetGetStyle},
    {"SetJiggleProperties", gmfTextWidgetSetJiggleProperties},
    {"GetJiggleProperties", gmfTextWidgetGetJiggleProperties},
    {"SetTextWrapMultiplier", gmfTextWidgetSetTextWrapMultiplier},
    {"GetTextWrapMultiplier", gmfTextWidgetGetTextWrapMultiplier},
    {"SetShadowOffset", gmfTextWidgetSetShadowOffset},
    {"SetShadowColor", gmfTextWidgetSetShadowColor},
    {"SetCharSpacing", gmfTextWidgetSetCharSpacing},
    {"GetLineSpacing", gmfTextWidgetGetLineSpacing},
    {"SetLineSpacing", gmfTextWidgetSetLineSpacing},
};

gmFunctionEntry s_textureWidgetLib[] = {
    {"SetTexture", gmfTextureWidgetSetTexture},
    {"GetTexture", gmfTextureWidgetGetTexture},
    {"SetTextureUV", gmfTextureWidgetSetTextureUV},
    {"GetTextureUV", gmfTextureWidgetGetTextureUV},
    {"SetDimensions", gmfTextureWidgetSetDimensions},
    {"GetDimensions", gmfTextureWidgetGetDimensions},
    {"SetAddressMode", gmfTextureWidgetSetAddressMode},
    {"GetAddressMode", gmfTextureWidgetGetAddressMode},
    {"SetFlipType", gmfTextureWidgetSetFlipType},
    {"GetFlipType", gmfTextureWidgetGetFlipType},
    {"SetRotation", gmfTextureWidgetSetRotation},
    {"StopRotation", gmfTextureWidgetStopRotation},
    {"GetRotation", gmfTextureWidgetGetRotation},
    {"SetSpin", gmfTextureWidgetSetSpin},
    {"StopSpin", gmfTextureWidgetStopSpin},
    {"SetRock", gmfTextureWidgetSetRock},
    {"StopRock", gmfTextureWidgetStopRock},
};

gmFunctionEntry s_sliderWidgetLib[] = {
    {"SetSliderValue", gmfSliderWidgetSetSliderValue},
    {"GetSliderValue", gmfSliderWidgetGetSliderValue},
    {"SetIndicatorWidget", gmfSliderWidgetSetIndicatorWidget},
    {"GetIndicatorWidget", gmfSliderWidgetGetIndicatorWidget},
    {"SetSliderType", gmfSliderWidgetSetSliderType},
    {"GetSliderType", gmfSliderWidgetGetSliderType},
    {"GetSliderPadding", gmfSliderWidgetGetSliderPadding},
    {"SetSliderPadding", gmfSliderWidgetSetSliderPadding},
};

gmFunctionEntry s_objectWidgetLib[] = {
    {"SetObject", gmfObjectWidgetSetObject},
    {"SetObjectOffset", gmfObjectWidgetSetObjectOffset},
    {"SetObjectRot", gmfObjectWidgetSetObjectRot},
    {"SetObjectRotSpeed", gmfObjectWidgetSetObjectRotSpeed},
};

gmFunctionEntry s_toggleWidgetLib[] = {
    {"SetToggleState", gmfToggleWidgetSetToggleState},
    {"GetToggleState", gmfToggleWidgetGetToggleState},
    {"SetToggleType", gmfToggleWidgetSetToggleType},
    {"GetToggleType", gmfToggleWidgetGetToggleType},
    {"SetWidget", gmfToggleWidgetSetWidget},
    {"GetWidget", gmfToggleWidgetGetWidget},
};

gmFunctionEntry s_spinnerWidgetLib[] = {
    {"SetSpinnerIndex", gmfSpinnerWidgetSetSpinnerIndex},
    {"GetSpinnerIndex", gmfSpinnerWidgetGetSpinnerIndex},
    {"GetSpinnerCount", gmfSpinnerWidgetGetSpinnerCount},
    {"AttachWidget", gmfSpinnerWidgetAttachWidget},
    {"RemoveWidget", gmfSpinnerWidgetRemoveWidget},
    {"GetIndexOfWidget", gmfSpinnerWidgetGetIndexOfWidget},
    {"GetWidgetAtIndex", gmfSpinnerWidgetGetWidgetAtIndex},
    {"GetCurrentWidget", gmfSpinnerWidgetGetCurrentWidget},
    {"IncrementSpinner", gmfSpinnerWidgetIncrementSpinner},
    {"DecrementSpinner", gmfSpinnerWidgetDecrementSpinner},
    {"SetArrowPadding", gmfSpinnerWidgetSetArrowPadding},
    {"GetArrowPadding", gmfSpinnerWidgetGetArrowPadding},
};

gmFunctionEntry s_animatedTextureWidgetLib[] = {
    {"SetCellSize", gmfAnimatedTextureWidgetSetCellSize},
    {"SetDefaultCycleTime", gmfAnimatedTextureWidgetSetDefaultCycleTime},
    {"AddRenderListElement", gmfAnimatedTextureWidgetAddRenderListElement},
    {"RemoveRenderListElement", gmfAnimatedTextureWidgetRemoveRenderListElement},
    {"SetEnabledState", gmfAnimatedTextureWidgetSetEnabledState},
    {"SetPausedState", gmfAnimatedTextureWidgetSetPausedState},
    {"ResetCycle", gmfAnimatedTextureWidgetResetCycle},
    {"ScaleCellSize", gmfAnimatedTextureWidgetScaleCellSize},
};

// 0x801F2A98
void WidgetGCTrace(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
}

// 0x801F2A9C
// Its script object is being freed: the widget lets go of it
void WidgetGCDestruct(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user != 0) {
        ((Widget*)a_object->m_user)->ClearScriptObject();
    }
}

// 0x801F2AC8
void BindWidgetLib(gmMachine* a_machine) {
    GM_DISPLAYWIDGET = a_machine->CreateUserType("displayModule");
    s_widgetType = GM_DISPLAYWIDGET;
    a_machine->RegisterTypeLibrary(s_widgetType, s_widgetLib, ARRAY_SIZE(s_widgetLib));
    a_machine->RegisterTypeLibrary(s_widgetType, s_textWidgetLib, ARRAY_SIZE(s_textWidgetLib));
    a_machine->RegisterTypeLibrary(s_widgetType, s_textureWidgetLib, ARRAY_SIZE(s_textureWidgetLib));
    a_machine->RegisterTypeLibrary(s_widgetType, s_sliderWidgetLib, ARRAY_SIZE(s_sliderWidgetLib));
    a_machine->RegisterTypeLibrary(s_widgetType, s_objectWidgetLib, ARRAY_SIZE(s_objectWidgetLib));
    a_machine->RegisterTypeLibrary(s_widgetType, s_toggleWidgetLib, ARRAY_SIZE(s_toggleWidgetLib));
    a_machine->RegisterTypeLibrary(s_widgetType, s_spinnerWidgetLib, ARRAY_SIZE(s_spinnerWidgetLib));
    a_machine->RegisterTypeLibrary(s_widgetType, s_animatedTextureWidgetLib, ARRAY_SIZE(s_animatedTextureWidgetLib));
    a_machine->RegisterUserCallbacks(s_widgetType, WidgetGCTrace, WidgetGCDestruct, 0);
}
