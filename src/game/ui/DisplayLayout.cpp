// The file name is made up (the original's isn't known).
// DisplayLayout: it makes, orders, lays out, updates, draws and fades its widgets and holds the
// resources they use. The names are made up; unknown things keep their address names.
#include "game/ui/DisplayLayout.h"
#include "game/minigames/krustykrab/thebouncers/TBTeamManager.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_ObjectManager.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Player.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/widgets/SliderWidget.h"
#include "game/ui/widgets/TextWidget.h"
#include "engine/files/ResourceSystem.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <string.h>
#include "game/ui/DisplayLayoutLib.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/ui/widgets/ToggleWidget.h"
#include "game/ui/widgets/ObjectWidget.h"
#include "game/ui/widgets/SpinnerWidget.h"
#include "game/ui/widgets/AnimatedTextureWidget.h"

// FontCache.cpp
extern char* g_fontCacheMemory;

#pragma explicit_zero_data on
float g_minLayoutFade = 0.0f;
float g_maxLayoutFade = 1.0f;
#pragma explicit_zero_data off

// Inserts at a_index (at the end if that's past it)
static inline void InsertWidgetAt(WidgetArray& a_widgets, Widget* a_widget, unsigned int a_index)
{
    if (a_index >= a_widgets.m_size) {
        a_widgets.Add(a_widget);
    } else {
        if (a_widgets.m_size >= a_widgets.m_capacity) {
            a_widgets.Reserve(a_widgets.m_size + 1, false);
        }
        memmove(&a_widgets.m_data[a_index + 1], &a_widgets.m_data[a_index],
                (a_widgets.m_size - a_index) * sizeof(Widget*));
        a_widgets.m_data[a_index] = a_widget;
        a_widgets.m_size++;
    }
}

// GameLoop.cpp
extern int g_activeScreen;
// WidgetLib.cpp
extern gmType GM_DISPLAYWIDGET;

// 0x801E1008
DisplayLayout::DisplayLayout(const String& a_name)
{
    m_displayModule = 0;
    m_name = a_name;
    m_scriptObject = 0;
    unk34 = -1;
    unk38 = -1;
    m_visible = true;
    unk69 = false;
    m_isLoaded = false;
    m_state = LAYOUT_IDLE;
    m_interactType = IT_NONE;
    m_justify = JT_TOP_LEFT;
    m_verticalSpacing = 0.02f;
    m_fade = 1.0f;
    m_fadeSpeed = 0.0f;
    m_fadeTarget = 0.0f;
    m_exitTransition = 0;
    m_enterTransition = 0;
    m_transition = TT_INSTANT;
}

// 0x801E10F8
bool DisplayLayout::Init()
{
    bool ok = true;
    if ((int)m_widgets.m_size > 0) {
        for (unsigned int i = 0; i < m_widgets.m_size; i++) {
            ok = ok & m_widgets.m_data[i]->Init();
        }
    }
    return true;  // even if a widget failed
}

// 0x801E11A0
DisplayLayout::~DisplayLayout()
{
    Release();
}

// 0x801E1250
bool DisplayLayout::Update(float a_dt)
{
    if (m_state == LAYOUT_TRANSITIONING) {
        UpdateTransition();
    } else if (m_state == LAYOUT_TRANSITION_DONE) {
        SetState(LAYOUT_IDLE);
    }
    UpdateFade(a_dt);
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        if (!m_widgets.m_data[i]->Update(a_dt)) {
            return false;
        }
    }
    return true;
}

// 0x801E132C
// Arranges the widgets and draws the visible ones
bool DisplayLayout::Draw(RwMatrixTag* a_matrix)
{
    bool ok = true;
    unsigned int count = m_widgets.GetCount();
    if (m_visible && count != 0) {
        ArrangeWidgets();
        for (unsigned int i = 0; i < count; i++) {
            Widget* widget = m_widgets.m_data[i];
            if (widget->m_isVisible && !widget->m_disabled) {
                bool drawn;
                if (!m_displayModule->UsesWidgetDepth()) {
                    drawn = widget->Draw(a_matrix, 0);
                } else {
                    drawn = widget->Draw(a_matrix, count - i + 1);  // the first is deepest
                }
                if (!drawn) {
                    ok = false;
                }
            }
        }
    }
    return ok;
}

// 0x801E1420
bool DisplayLayout::Release()
{
    bool ok = true;
    m_displayModule = 0;
    ClearScriptObject();
    for (unsigned int i = 0; i < m_resources.m_size; i++) {
        m_resources.m_data[i]->Release();
    }
    m_resources.Clear();
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        ok = ok & m_widgets.m_data[i]->Release();
    }
    ok = ok & RemoveAllWidgets();
    m_widgets.Clear();
    m_isLoaded = false;
    return ok;
}

// 0x801E155C
// a_type is the scripts' WT_ (from WT_ANIMATED_TEXTURE on they differ)
Widget* DisplayLayout::AddWidget(const String& a_name, int a_type, int a_index)
{
    Widget* widget = 0;
    switch (a_type) {
    case WT_TEXT:
        widget = new TextWidget(a_name);
        break;
    case WT_TEXTURE:
        widget = new TextureWidget(a_name);
        break;
    case WT_SLIDER:
        widget = new SliderWidget(a_name);
        break;
    case WT_OBJECT:
        widget = new ObjectWidget(a_name);
        break;
    case WT_DUMMY:
        widget = new Widget(a_name);
        break;
    case WT_TOGGLE:
        widget = new ToggleWidget(a_name);
        break;
    case WT_SPINNER:
        widget = new SpinnerWidget(a_name);
        break;
    case WT_MENU_TREE:
        widget = new MenuTreeWidget(a_name);
        break;
    case WT_ANIMATED_TEXTURE:
        widget = new AnimatedTextureWidget(a_name);
        break;
    }
    if (widget != 0 && InsertWidget(widget, a_index) && widget->Init()) {
        return widget;
    }
    if (widget != 0) {
        delete widget;
    }
    return 0;
}

// 0x801E1774
// The same, inserting it where the widget named a_before is
Widget* DisplayLayout::AddWidgetBefore(const String& a_name, int a_type, const String& a_before)
{
    Widget* widget = 0;
    switch (a_type) {
    case WT_TEXT:
        widget = new TextWidget(a_name);
        break;
    case WT_TEXTURE:
        widget = new TextureWidget(a_name);
        break;
    case WT_SLIDER:
        widget = new SliderWidget(a_name);
        break;
    case WT_OBJECT:
        widget = new ObjectWidget(a_name);
        break;
    case WT_DUMMY:
        widget = new Widget(a_name);
        break;
    case WT_TOGGLE:
        widget = new ToggleWidget(a_name);
        break;
    case WT_SPINNER:
        widget = new SpinnerWidget(a_name);
        break;
    case WT_MENU_TREE:
        widget = new MenuTreeWidget(a_name);
        break;
    case WT_ANIMATED_TEXTURE:
        widget = new AnimatedTextureWidget(a_name);
        break;
    }
    if (widget != 0 && InsertWidgetBefore(widget, a_before) && widget->Init()) {
        return widget;
    }
    if (widget != 0) {
        delete widget;
    }
    return 0;
}

// 0x801E198C
// Inserts where the widget of that name is (at the end if there's none)
bool DisplayLayout::InsertWidgetBefore(Widget* a_widget, const String& a_name)
{
    if (a_name.Length() != 0) {
        for (unsigned int i = 0; i < m_widgets.m_size; i++) {
            if (strcmp(m_widgets.m_data[i]->m_name.CStr(), a_name.CStr()) == 0) {
                return InsertWidget(a_widget, i);
            }
        }
    }
    return InsertWidget(a_widget, -1);
}

// 0x801E1A2C
bool DisplayLayout::InsertWidget(Widget* a_widget, int a_index)
{
    if (a_index != -1 && a_index <= (int)m_widgets.m_size) {
        InsertWidgetAt(m_widgets, a_widget, a_index);
    } else {
        m_widgets.Add(a_widget);
    }
    a_widget->SetLayout(this);
    m_isLoaded = false;
    return true;
}

// 0x801E1B80
bool DisplayLayout::RemoveWidgetByName(const String& a_name)
{
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        if (strcmp(m_widgets.m_data[i]->m_name.CStr(), a_name.CStr()) == 0) {
            Widget* widget = m_widgets.m_data[i];
            if (widget != 0) {
                delete widget;
                m_widgets.m_data[i] = 0;
            }
            m_widgets.EraseOrdered(i);
            if (i == unk34) {
                unk34--;
            }
            return true;
        }
    }
    return false;
}

// 0x801E1C90
bool DisplayLayout::RemoveWidget(Widget* a_widget)
{
    if (a_widget != 0) {
        if (unk34 >= 0 && m_widgets.m_data[unk34] == a_widget) {
            unk34--;
        }
        m_widgets.Remove(a_widget);
        if (a_widget != 0) {
            delete a_widget;
        }
        return true;
    }
    return false;
}

// 0x801E1DAC
bool DisplayLayout::RemoveAllWidgets()
{
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        Widget* widget = m_widgets.m_data[i];
        if (widget != 0) {
            delete widget;
            m_widgets.m_data[i] = 0;
        }
    }
    m_widgets.Clear();
    unk38 = -1;
    unk34 = -1;
    return true;
}

// 0x801E1E74
void DisplayLayout::fn_vt14(bool a_flag, bool a_unused)
{
    unk69 = a_flag;
}

// 0x801E1E7C
// NULL if there's none
Widget* DisplayLayout::GetWidget(const String& a_name) const
{
    Widget** cursor = m_widgets.m_data;
    for (unsigned int i = 0; i < m_widgets.m_size; cursor++, i++) {
        if (strcmp((*cursor)->m_name.CStr(), a_name.CStr()) == 0) {
            return m_widgets.m_data[i];
        }
    }
    return 0;
}

// 0x801E1EF4
// -1 if there's none
int DisplayLayout::GetWidgetIndex(const String& a_name) const
{
    unsigned int count = m_widgets.m_size;
    Widget** cursor = m_widgets.m_data;
    for (unsigned int i = 0; i < count; cursor++, i++) {
        if (strcmp((*cursor)->m_name.CStr(), a_name.CStr()) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x801E1F78
void DisplayLayout::UpdateFade(float a_dt)
{
    if (!m_fadeSpeed) {
        return;
    }
    m_fade += m_fadeSpeed * a_dt;
    if (m_fadeSpeed > 0.0f) {
        if (m_fade > m_fadeTarget) {
            m_fade = m_fadeTarget;
            m_fadeSpeed = 0.0f;
        }
    } else {
        if (m_fade < m_fadeTarget) {
            m_fade = m_fadeTarget;
            m_fadeSpeed = 0.0f;
        }
    }
}

// 0x801E1FD8
// Changes the alpha to a_alpha over a_time seconds
void DisplayLayout::SetFade(float a_alpha, float a_time)
{
    if (a_time < 0.01f) {
        m_fade = a_alpha;
        m_fadeSpeed = 0.0f;
        return;
    }
    float target =
        a_alpha < g_minLayoutFade ? g_minLayoutFade : (a_alpha > g_maxLayoutFade ? g_maxLayoutFade : a_alpha);
    m_fadeTarget = target;
    m_fadeSpeed = (target - m_fade) / a_time;
}

// 0x801E2030
void DisplayLayout::SetWidgetsVisible(bool a_visible)
{
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        m_widgets.m_data[i]->SetVisible(a_visible);
    }
}

// 0x801E20B0
int DisplayLayout::GetVisibleWidgetCount()
{
    int count = 0;
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        if (m_widgets.m_data[i]->m_isVisible) {
            count++;
        }
    }
    return count;
}

// 0x801E20F0
// To the front: drawn last
void DisplayLayout::BringWidgetToFront(Widget* a_widget)
{
    if (a_widget != 0 && a_widget->m_layout == this) {
        if (m_widgets.Remove(a_widget)) {
            m_widgets.Add(a_widget);
        }
    }
}

// 0x801E220C
// To the back: drawn first
void DisplayLayout::SendWidgetToBack(Widget* a_widget)
{
    if (a_widget != 0 && a_widget->m_layout == this) {
        if (m_widgets.Remove(a_widget)) {
            InsertWidgetAt(m_widgets, a_widget, 0);
        }
    }
}

// 0x801E2378
bool DisplayLayout::CheckLoaded()
{
    if (m_state != LAYOUT_LOADING) {
        m_previousState = m_state;
        SetState(LAYOUT_LOADING);
    }
    for (int i = 0; i < (int)m_widgets.m_size; i++) {
        Widget* widget = m_widgets[i];
        if (!widget->m_isLoaded && !widget->CheckLoaded()) {
            m_isLoaded = false;
            return false;
        }
    }
    m_isLoaded = true;
    SetState(m_previousState);
    return true;
}

// 0x801E243C
// Loads a resource and holds it. a_type: its resource type, "" to take it from the extension.
bool DisplayLayout::CacheResource(const char* a_name, const char* a_type)
{
    String file(a_name);
    String ext(file.GetExtension());
    if (strcmp(ext.CStr(), "fon") == 0) {
        if (g_fontCacheMemory != 0) {
            return true;
        }
        SetPriorityLoading(true);
    }
    ResourceFile* resource;
    if (strlen(a_type) != 0) {
        resource = LoadResourceOfType(a_name, FindResourceType(a_type), 0);
    } else {
        resource = LoadResource(a_name, 0);
    }
    //! @bug: when a font fails to load, these returns leave priority loading on (set above), and
    //! the resource that was taken isn't given back. Nothing uses this: every font asked for is on
    //! the disc
#if FIX_BUGS
    if (resource != 0) {
        resource->WaitForLoad();
        if (resource->GetState() != 0) {
            resource->Release();
            resource = 0;
        }
    }
    if (resource == 0) {
        if (strcmp(ext.CStr(), "fon") == 0) {
            SetPriorityLoading(false);
        }
        return false;
    }
#else
    if (resource != 0) {
        resource->WaitForLoad();
        if (resource->GetState() != 0) {
            return false;
        }
    } else {
        return false;
    }
#endif
    if (strcmp(ext.CStr(), "fon") == 0) {
        SetPriorityLoading(false);
    }
    m_resources.Add(resource);
    return true;
}

// Moves an offset from a widget's justification point to one from its top left corner. JT_ is
// column * 3 + row.
static inline void SubtractJustifyOffset(const Widget* a_widget, float& a_offsetX, float& a_offsetY)
{
    int column = a_widget->m_justify / 3;
    if (column == 2) {
        a_offsetX -= a_widget->m_extents.x;
    } else if (column == 1) {
        a_offsetX -= a_widget->m_extents.x / 2.0f;
    }
    int row = a_widget->m_justify % 3;
    if (row == 2) {
        a_offsetY -= a_widget->m_extents.y;
    } else if (row == 1) {
        a_offsetY -= a_widget->m_extents.y / 2.0f;
    }
}

// The position of a widget placed relative to its parent
static inline void PlaceFromParent(const Widget* a_widget, float& a_x, float& a_y, float a_aspect,
                                   float a_invAspect)
{
    Vector2 corner(0.0f, 0.0f);
    Vector2 anchor(0.0f, 0.0f);
    Widget* parent = a_widget->m_parent;
    if (a_widget->m_useParentAnchor) {
        SubtractJustifyOffset(parent, corner.x, corner.y);
        anchor.x = parent->m_extents.x * a_widget->m_parentAnchorX;
        anchor.y = parent->m_extents.y * a_widget->m_parentAnchorY;
    }
    a_x = a_widget->m_x + (corner.x + anchor.x);
    a_y = a_widget->m_y + (corner.y + anchor.y);
    if (a_widget->m_rotationRelativeToParent) {
        float sine;
        float cosine;
        float angle = parent->m_rotation;
        sine = sin(angle);
        cosine = cos(angle);
        float offsetX = a_x;
        a_x = parent->m_drawX + (offsetX * cosine - a_invAspect * (a_y * sine));
        a_y = parent->m_drawY + (a_aspect * (offsetX * sine) + a_y * cosine);
    } else {
        a_x = parent->m_drawX + a_x;
        a_y = parent->m_drawY + a_y;
    }
}

// 0x801E2608
// Widgets that use the layout go one under another, justified as the layout is; the others stay
// where they are, or follow their parent.
void DisplayLayout::ArrangeWidgets()
{
    float height = 0.0f;
    int count = 0;
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        Widget* widget = m_widgets.m_data[i];
        if (widget->m_useLayout && widget->m_isVisible && !widget->m_disabled) {
            count++;
            height += widget->m_extents.y;
        }
    }
    if (count > 1) {
        height += (count - 1) * m_verticalSpacing;
    }

    float posY;
    float posX;
    switch (m_justify) {
    case JT_MIDDLE_LEFT:
    case JT_MIDDLE_CENTER:
    case JT_MIDDLE_RIGHT:
        posX = 0.5f;
        posY = 0.5f - 0.5f * height;
        break;
    case JT_BOTTOM_LEFT:
    case JT_BOTTOM_CENTER:
    case JT_BOTTOM_RIGHT: {
        float alignX = 0.5f;
        if (m_justify == JT_BOTTOM_LEFT) {
            alignX = 0.0f;
        } else if (m_justify == JT_BOTTOM_RIGHT) {
            alignX = 1.0f;
        }
        posX = alignX;
        posY = 1.0f - height;
        break;
    }
    default:
        posX = 0.5f;
        if (m_justify == JT_TOP_LEFT) {
            posX = 0.0f;
        } else if (m_justify == JT_TOP_RIGHT) {
            posX = 1.0f;
        }
        posY = 0.0f;
        break;
    }

    float aspect = m_displayModule->GetScreenAspect();
    float invAspect = 1.0f / aspect;
    for (unsigned int i = 0; i < m_widgets.m_size; i++) {
        Widget* widget = m_widgets.m_data[i];
        if (widget->m_useLayout) {
            widget->m_justify = m_justify;
            if (widget->m_isVisible && !widget->m_disabled) {
                float widgetHeight = widget->m_extents.y;
                int row = m_justify % 3;
                if (row == 1) {
                    widget->m_drawX = posX;
                    widget->m_drawY = 0.5f * widgetHeight + posY;
                } else if (row == 2) {
                    widget->m_drawX = posX;
                    widget->m_drawY = posY + widgetHeight;
                } else {
                    widget->m_drawX = posX;
                    widget->m_drawY = posY;
                }
                posY += widgetHeight + m_verticalSpacing;
            }
        } else if (widget->HasParent() && widget->m_posRelativeToParent) {
            float widgetX;
            float widgetY;
            PlaceFromParent(widget, widgetX, widgetY, aspect, invAspect);
            widget->m_drawX = widgetX;
            widget->m_drawY = widgetY;
        } else {
            widget->m_drawX = widget->m_x;
            widget->m_drawY = widget->m_y;
        }
    }
}

// 0x801E2A20
// Takes a TT_ constant. Only the two fades do something.
void DisplayLayout::StartTransition(int a_transition)
{
    SetState(LAYOUT_TRANSITIONING);
    m_transition = a_transition;
    switch (m_transition) {
    case TT_FADEIN:
        m_fade = 0.0f;
        m_fadeSpeed = 0.0f;
        SetFade(1.0f, 0.2f);
        break;
    case TT_FADEOUT:
        m_fade = 1.0f;
        m_fadeSpeed = 0.0f;
        SetFade(0.0f, 0.2f);
        break;
    case TT_SLIDEIN:
        break;
    }
}

// 0x801E2B1C
// A fade is done once the alpha gets there, everything else at once
bool DisplayLayout::UpdateTransition()
{
    if (m_state == LAYOUT_TRANSITIONING) {
        switch (m_transition) {
        case TT_FADEIN:
            if (m_fade == 1.0) {
                SetState(LAYOUT_TRANSITION_DONE);
            }
            break;
        case TT_FADEOUT:
            if (m_fade == 0.0) {
                SetState(LAYOUT_TRANSITION_DONE);
            }
            break;
        case TT_INSTANT:
        case TT_SLIDEIN:
        default:
            SetState(LAYOUT_TRANSITION_DONE);
            break;
        }
        return true;
    }
    return false;
}

// 0x801E2BB4
// After a fade the alpha goes back to 1; other transitions stay done
bool DisplayLayout::EndTransition()
{
    if (m_state == LAYOUT_TRANSITION_DONE) {
        SetState(LAYOUT_IDLE);
        switch (m_transition) {
        case TT_FADEIN:
        case TT_FADEOUT:
            m_fade = 1.0f;
            break;
        case TT_INSTANT:
        case TT_SLIDEIN:
        case TT_SLIDEOUT:
        default:
            SetState(LAYOUT_TRANSITION_DONE);
            break;
        }
        return true;
    }
    return false;
}

// The smallest capacities of the two arrays
unsigned int g_minResourceCapacity = 4;
unsigned int g_minWidgetCapacity = 4;

// 0x801E2C34
void DisplayLayout::SetState(int a_state)
{
    m_state = a_state;
}

// 0x801E2C3C
gmUserObject* DisplayLayout::GetScriptObject()
{
    if (m_scriptObject != 0) {
        return m_scriptObject;
    }
    m_scriptObject = g_scriptMachine->AllocUserObject(this, s_displayLayoutType);
    return m_scriptObject;
}

// 0x801E2C8C
void DisplayLayout::ClearScriptObject()
{
    if (m_scriptObject != 0) {
        m_scriptObject->m_user = 0;
        m_scriptObject = 0;
    }
}

// 0x801E2CA8
// Grows the capacity to at least a_size
void WidgetArray::Reserve(unsigned int a_size, bool)
{
    if (m_capacity < a_size) {
        unsigned int capacity;
        if (m_growStep != 0) {
            capacity = m_growStep * (a_size / m_growStep + 1);
        } else {
            unsigned int value = a_size + 1;
            if (g_minWidgetCapacity > value) {
                value = g_minWidgetCapacity;
            }
            value--;
            value |= value >> 16;
            value |= value >> 8;
            value |= value >> 4;
            value |= value >> 2;
            value |= value >> 1;
            capacity = value + 1;
        }
        Widget** data = (Widget**)operator new[](capacity * sizeof(Widget*));
        if (m_data != 0) {
            memcpy(data, m_data, m_size * sizeof(Widget*));
            operator delete[](m_data);
        }
        m_data = data;
        m_capacity = capacity;
    }
}

// 0x801E2D80
void ResourceFileArray::Reserve(unsigned int a_size, bool)
{
    if (m_capacity < a_size) {
        unsigned int capacity;
        if (m_growStep != 0) {
            capacity = m_growStep * (a_size / m_growStep + 1);
        } else {
            unsigned int value = a_size + 1;
            if (g_minResourceCapacity > value) {
                value = g_minResourceCapacity;
            }
            value--;
            value |= value >> 16;
            value |= value >> 8;
            value |= value >> 4;
            value |= value >> 2;
            value |= value >> 1;
            capacity = value + 1;
        }
        ResourceFile** data = (ResourceFile**)operator new[](capacity * sizeof(ResourceFile*));
        if (m_data != 0) {
            memcpy(data, m_data, m_size * sizeof(ResourceFile*));
            operator delete[](m_data);
        }
        m_data = data;
        m_capacity = capacity;
    }
}

// 0x801E2E58
bool SBDisplayModule::UsesWidgetDepth()
{
    return false;
}

// 0x801E2E60
float SBDisplayModule::GetScreenAspect()
{
    return GetAspectRatio();
}

// 0x801E2E8C
// Width over height
float SBDisplayModule::GetAspectRatio()
{
    Vector2 size;
    GetResolution(&size);
    return size.x / size.y;
}

// 0x801E2EC8
// Widget's virtual functions, emitted here
void Widget::SetLayout(DisplayLayout* a_layout)
{
    m_layout = a_layout;
}

// 0x801E2ED0
bool Widget::CheckLoaded()
{
    m_isLoaded = true;
    return true;
}

// 0x801E2EE0
bool Widget::HasParent()
{
    return m_parent != 0;
}
