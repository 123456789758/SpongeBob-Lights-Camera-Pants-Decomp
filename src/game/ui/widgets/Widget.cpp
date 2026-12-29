// The file name is made up (the original's isn't known).
// The base widget: it sets itself up from its element of a screen's file, steps its effects,
// keeps its children and starts the effects that change it over time. The names are made up, and
// unknown things keep their address names.
#include "game/ui/widgets/Widget.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/widgets/WidgetFadeEffect.h"
#include "game/ui/widgets/WidgetColorEffect.h"
#include "game/ui/widgets/WidgetMoveEffect.h"
#include "game/ui/widgets/WidgetTurnEffect.h"
#include "game/ui/widgets/WidgetScaleEffect.h"
#include "game/movies/WidgetFlashEffect.h"
#include "game/util/SplitString.h"
#include "engine/sound/StringArray.h"
#include <math.h>
#include <stdlib.h>
#include "engine/objects/GameObject.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include <new>

#pragma explicit_zero_data on
// Limits of m_alpha
float g_minAlpha = 0.0f;
float g_maxAlpha = 1.0f;
#pragma explicit_zero_data off

// The widget's effect of a kind: the running one if it's of this type and can be reused, or else
// a new one in its place
template <class T>
static inline T* GetOrAddEffect(Widget* a_widget, int a_kind, int a_type)
{
    WidgetEffect* current = a_widget->GetEffect(a_kind);
    if (current != 0) {
        if (current->GetType() == a_type && current->CanRestart()) {
            return static_cast<T*>(current);
        }
        StopWidgetEffect(current);
    }
    T* effect = new T(a_widget);
    AddWidgetEffect(&a_widget->m_effects, effect);
    return effect;
}

// 0x801E8300
Widget::Widget(const String& a_name) : m_name(a_name)
{
    m_effects.m_next = &m_effects;
    m_effects.m_prev = &m_effects;
    m_layout = 0;
    m_parent = 0;
    m_scriptObject = 0;
    m_x = 0.5f;
    m_y = 0.5f;
    m_drawX = m_x;
    m_drawY = m_y;
    m_parentAnchorX = m_parentAnchorY = 0.0f;
    m_rotation = 0.0f;
    m_extents.x = 0.8f;
    m_extents.y = 0.1f;
    m_scaleX = m_scaleY = 1.0f;
    m_color.m_red = 0xFF;
    m_color.m_green = 0xFF;
    m_color.m_blue = 0xFF;
    m_color.m_alpha = 0;
    m_alpha = 1.0f;
    m_fade = 1.0f;
    m_justify = JT_TOP_LEFT;
    m_state = WIDGET_LOADED;
    m_isInitialised = false;
    m_isVisible = true;
    m_disabled = false;
    m_isLoaded = true;
    m_useLayout = true;
    m_useParentAnchor = false;
    m_posRelativeToParent = false;
    m_rotationRelativeToParent = false;
}

// 0x801E8404
Widget::~Widget()
{
    if (m_isInitialised) {
        Release();
    }
}

// 0x801E849C
bool Widget::Init()
{
    m_isInitialised = true;
    return true;
}

// 0x801E84AC
// Leaves its screen and parent and drops its children and effects
bool Widget::Release()
{
    SetLayout(0);
    ClearScriptObject();
    if (m_parent != 0) {
        m_parent->DetachChild(this);
    }
    DetachChildren();
    DeleteEffects();
    m_isInitialised = false;
    return true;
}

// 0x801E8538
// Deletes it, through its screen if it's on one
void Widget::Destroy(bool a_children)
{
    if (a_children) {
        for (int i = 0; i < m_children.Size(); i++) {
            (*m_children.At(i))->ClearParent();
            (*m_children.At(i))->Destroy(true);
        }
        m_children.Empty();
    }
    if (GetLayout() != 0) {
        GetLayout()->RemoveWidget(this);
    } else {
        delete this;
    }
}

// 0x801E8868
// Steps its effects
bool Widget::Update(float a_dt)
{
    if (!m_disabled) {
        if (m_effects.m_next != &m_effects) {
            ListIterator<ListLink> it(&m_effects);
            while (it.IsValid()) {
                WidgetEffect* effect = static_cast<WidgetEffect*>(it.m_node);
                ++it;
                effect->Update(a_dt);
            }
        }
    }
    return true;
}

// 0x801E8904
bool Widget::Draw(RwMatrixTag* a_matrix, unsigned int a_depth)
{
    return true;
}

// 0x801E890C
// Reads its position and justification
bool Widget::Load(LayoutElement* a_element)
{
    XmlAttributes* attributes = &a_element->m_attributes;
    NumberArray<float> position;
    if (!ReadNumberList(attributes, "position", &position)) {
        return false;
    }
    if (position.m_size == 2) {
        SetPosition(position.m_data[0], position.m_data[1], 0.0f, EASE_LINEAR);
    } else {
        return false;
    }

    NumberArray<float> justify;
    if (!ReadNumberList(attributes, "justify", &justify)) {
        return false;
    }
    if (justify.m_size == 2) {
        int column = justify.m_data[0];
        int row = justify.m_data[1];
        if (column == 0 && row == 0) {
            m_justify = JT_TOP_LEFT;
        } else if (column == 0 && row == 1) {
            m_justify = JT_MIDDLE_LEFT;
        } else if (column == 0 && row == 2) {
            m_justify = JT_BOTTOM_LEFT;
        } else if (column == 1 && row == 0) {
            m_justify = JT_TOP_CENTER;
        } else if (column == 1 && row == 1) {
            m_justify = JT_MIDDLE_CENTER;
        } else if (column == 1 && row == 2) {
            m_justify = JT_BOTTOM_CENTER;
        } else if (column == 2 && row == 0) {
            m_justify = JT_TOP_RIGHT;
        } else if (column == 2 && row == 1) {
            m_justify = JT_MIDDLE_RIGHT;
        } else if (column == 2 && row == 2) {
            m_justify = JT_BOTTOM_RIGHT;
        }
    } else {
        return false;
    }
    return true;
}

// 0x801E8BAC
// Reads an attribute that's a list of numbers
bool Widget::ReadNumberList(XmlAttributes* a_attributes, const String& a_name, NumberArray<float>* a_out)
{
    StringArray parts;
    parts.Clear();
    SplitString(a_attributes->Get(a_name.CStr()), &parts, ",");
    a_out->Clear();
    for (unsigned int i = 0; i < parts.m_size; i++) {
        float value = atof(parts.m_data[i].CStr());
        a_out->Add(value);
    }
    return true;
}

// 0x801E8CDC
void Widget::SetAlpha(float a_alpha, float a_time)
{
    if (a_time > 0.000001f) {
        GetOrAddEffect<WidgetFadeEffect>(this, EFFECT_KIND_ALPHA, EFFECT_FADE)->Start(a_alpha, a_time);
    } else {
        StopEffect(EFFECT_KIND_ALPHA);
        m_alpha = Clamp(a_alpha, g_minAlpha, g_maxAlpha);
    }
}

// 0x801E8E20
void Widget::SetRGB(const WidgetColor* a_color, float a_time)
{
    if (a_time > 0.000001f) {
        GetOrAddEffect<WidgetColorEffect>(this, EFFECT_KIND_COLOR, EFFECT_COLOR)->Start(a_color, a_time);
    } else {
        StopEffect(EFFECT_KIND_COLOR);
        m_color = *a_color;
    }
}

// 0x801E8F3C
void Widget::SetPosition(float a_posX, float a_posY, float a_time, int a_ease)
{
    if (a_time > 0.000001f) {
        GetOrAddEffect<WidgetMoveEffect>(this, EFFECT_KIND_POSITION, EFFECT_MOVE)
            ->Start(a_posX, a_posY, a_time, a_ease);
    } else {
        StopEffect(EFFECT_KIND_POSITION);
        m_x = a_posX;
        m_y = a_posY;
        m_drawX = a_posX;
        m_drawY = a_posY;
    }
}

// 0x801E9090
void Widget::SetRotation(float a_angle, float a_time, int a_ease)
{
    if (a_time > 0.000001f) {
        GetOrAddEffect<WidgetTurnEffect>(this, EFFECT_KIND_ROTATION, EFFECT_TURN)->Start(a_angle, a_time, a_ease);
    } else {
        StopEffect(EFFECT_KIND_ROTATION);
        m_rotation = a_angle;
    }
}

// 0x801E91C0
void Widget::SetSpin(float a_speed, float a_time)
{
    if (fabsf(a_speed) > 0.000001f || a_time > 0.000001f) {
        GetOrAddEffect<WidgetSpinEffect>(this, EFFECT_KIND_ROTATION, EFFECT_SPIN)->SetSpeed(a_speed, a_time);
    } else {
        StopEffect(EFFECT_KIND_ROTATION);
    }
}

// 0x801E930C
void Widget::StopSpin(float a_time)
{
    if (HasEffect(EFFECT_SPIN)) {
        GetOrAddEffect<WidgetSpinEffect>(this, EFFECT_KIND_ROTATION, EFFECT_SPIN)->Stop(a_time);
    }
}

// 0x801E9428
void Widget::SetRock(float a_angle, float a_period, float a_time)
{
    if (fabsf(a_angle) > 0.000001f || a_time > 0.000001f) {
        GetOrAddEffect<WidgetRockEffect>(this, EFFECT_KIND_ROTATION, EFFECT_ROCK)->SetRock(a_angle, a_period, a_time);
    } else {
        StopEffect(EFFECT_KIND_ROTATION);
    }
}

// 0x801E9594
void Widget::StopRock(float a_time)
{
    if (HasEffect(EFFECT_ROCK)) {
        GetOrAddEffect<WidgetRockEffect>(this, EFFECT_KIND_ROTATION, EFFECT_ROCK)->Stop(a_time);
    }
}

// 0x801E96B8
void Widget::SetScale(float a_scaleX, float a_scaleY, float a_time, int a_ease)
{
    if (a_time > 0.000001f) {
        GetOrAddEffect<WidgetScaleEffect>(this, EFFECT_KIND_SCALE, EFFECT_SCALE)
            ->Start(a_scaleX, a_scaleY, a_time, a_ease);
    } else {
        StopEffect(EFFECT_KIND_SCALE);
        m_scaleX = a_scaleX;
        m_scaleY = a_scaleY;
    }
}

// 0x801E9830
void Widget::SetScaleX(float a_scaleX, float a_time, int a_ease)
{
    if (a_time > 0.000001f || HasEffect(EFFECT_SCALE)) {
        GetOrAddEffect<WidgetScaleEffect>(this, EFFECT_KIND_SCALE, EFFECT_SCALE)->StartX(a_scaleX, a_time, a_ease);
    } else {
        StopEffect(EFFECT_KIND_SCALE);
        m_scaleX = a_scaleX;
    }
}

// 0x801E99A4
void Widget::SetScaleY(float a_scaleY, float a_time, int a_ease)
{
    if (a_time > 0.000001f || HasEffect(EFFECT_SCALE)) {
        GetOrAddEffect<WidgetScaleEffect>(this, EFFECT_KIND_SCALE, EFFECT_SCALE)->StartY(a_scaleY, a_time, a_ease);
    } else {
        StopEffect(EFFECT_KIND_SCALE);
        m_scaleY = a_scaleY;
    }
}

// 0x801E9B18
void Widget::SetThrob(float a_min, float a_max, float a_period, float a_time)
{
    GetOrAddEffect<WidgetThrobEffect>(this, EFFECT_KIND_SCALE, EFFECT_THROB)->SetThrob(a_min, a_max, a_period, a_time);
}

// 0x801E9C80
void Widget::StopThrob(float a_time)
{
    if (HasEffect(EFFECT_THROB)) {
        GetOrAddEffect<WidgetThrobEffect>(this, EFFECT_KIND_SCALE, EFFECT_THROB)->Stop(a_time);
    }
}

// 0x801E9DB4
// A throb that widens it as it flattens it, and back
void Widget::SetWobble(float a_min, float a_max, float a_period, float a_time)
{
    GetOrAddEffect<WidgetWobbleEffect>(this, EFFECT_KIND_SCALE, EFFECT_WOBBLE)
        ->SetWobble(a_min, a_max, a_period, a_time);
}

// 0x801E9F1C
void Widget::StopWobble(float a_time)
{
    if (HasEffect(EFFECT_WOBBLE)) {
        GetOrAddEffect<WidgetWobbleEffect>(this, EFFECT_KIND_SCALE, EFFECT_WOBBLE)->Stop(a_time);
    }
}

// 0x801EA050
void Widget::SetFlash(float a_period)
{
    GetOrAddEffect<WidgetFlashEffect>(this, EFFECT_KIND_VISIBILITY, EFFECT_FLASH)->Start(a_period);
}

// 0x801EA134
// Shows or hides it (telling the flash, if it's flashing)
void Widget::StopFlash(bool a_visible)
{
    if (HasEffect(EFFECT_FLASH)) {
        GetOrAddEffect<WidgetFlashEffect>(this, EFFECT_KIND_VISIBILITY, EFFECT_FLASH)->Stop(a_visible);
    } else {
        SetVisible(a_visible);
    }
}

// 0x801EA248
// Changes its justification, keeping it where it is
void Widget::ChangeJustify(int a_justify)
{
    StopEffect(EFFECT_KIND_POSITION);
    if (a_justify != m_justify) {
        Vector2 position(m_x, m_y);
        if (m_justify / 3 != a_justify / 3) {
            position.x -= m_scaleX * (m_extents.x * (0.5f * (m_justify / 3)));
            position.x += m_scaleX * (m_extents.x * (0.5f * (a_justify / 3)));
        }
        if (m_justify % 3 != a_justify % 3) {
            position.y -= m_scaleY * (m_extents.y * (0.5f * (m_justify % 3)));
            position.y += m_scaleY * (m_extents.y * (0.5f * (a_justify % 3)));
        }
        m_x = position.x;
        m_y = position.y;
        m_justify = a_justify;
    }
}

inline void Widget::SetAlphaNow(float a_alpha) {
    StopEffect(EFFECT_KIND_ALPHA);
    m_alpha = Clamp(a_alpha, g_minAlpha, g_maxAlpha);
}

// 0x801EA3AC
float Widget::GetHierachyFade() {
    if (m_parent != 0) {
        return m_fade * m_parent->GetHierachyFade();
    }
    return m_fade * m_layout->GetFade();
}

// 0x801EA540
// Copies it onto a_dest
bool Widget::CopyTo(Widget* a_dest) {
    if (a_dest == 0) {
        return false;
    }
    a_dest->m_state = m_state;
    a_dest->SetPositionNow(m_x, m_y);
    a_dest->SetExtents(&m_extents);
    a_dest->SetColorNow(GetColor());
    a_dest->SetAlphaNow(m_alpha);
    a_dest->m_fade = m_fade;
    a_dest->SetScaleNow(m_scaleX, m_scaleY);
    a_dest->SetVisible(m_isVisible);
    a_dest->m_disabled = m_disabled;
    a_dest->SetLayout(m_layout);
    a_dest->m_justify = m_justify;
    a_dest->m_useLayout = m_useLayout;
    if (a_dest->m_parent != 0) {
        a_dest->m_parent->DetachChild(a_dest);
    }
    if (m_parent != 0) {
        m_parent->AttachChild(a_dest);
    }
    a_dest->SetPosRelativeToParent(m_posRelativeToParent, m_useParentAnchor);
    a_dest->m_parentAnchorX = m_parentAnchorX;
    a_dest->m_parentAnchorY = m_parentAnchorY;
    return true;
}

// 0x801EA708
// Draws it after its screen's other widgets
void Widget::BringToFront() {
    if (m_layout != 0) {
        m_layout->BringWidgetToFront(this);
    }
}

// 0x801EA738
// Draws it before its screen's other widgets
void Widget::SendToBack() {
    if (m_layout != 0) {
        m_layout->SendWidgetToBack(this);
    }
}

// 0x801EA768
// Adds a child (taking it from its old parent)
bool Widget::AttachChild(Widget* a_child) {
    if (a_child->HasParent()) {
        if (a_child->m_parent == this) {
            return true;
        }
        a_child->m_parent->DetachChild(a_child);
    }
    m_children.Add(a_child);
    a_child->SetParent(this);
    return true;
}

// 0x801EA834
// Takes out the child with this name
bool Widget::DetachChild(const String& a_name) {
    for (unsigned int i = 0; i < m_children.m_size; i++) {
        if (strcmp(m_children.m_data[i]->m_name.m_chars, a_name.m_chars) == 0) {
            m_children.m_data[i]->ClearParent();
            m_children.EraseOrdered(i);
            return true;
        }
    }
    return false;
}

// 0x801EA914
// Takes out a child
bool Widget::DetachChild(Widget* a_child) {
    if (a_child->m_parent == this) {
        if (m_children.Remove(a_child)) {
            a_child->ClearParent();
            return true;
        }
    }
    return false;
}

// 0x801EAA14
bool Widget::DetachChildren() {
    for (unsigned int i = 0; i < m_children.m_size; i++) {
        m_children.m_data[i]->ClearParent();
    }
    m_children.Clear();
    return true;
}

// 0x801EAAAC
void Widget::ClearParent() {
    if (m_parent != 0) {
        m_parent = 0;
    }
}

// 0x801EAAC4
void Widget::SetParent(Widget* a_parent) {
    m_parent = a_parent;
}

// 0x801EAACC
void Widget::SetPosRelativeToParent(bool a_relative, bool a_fromAnchor) {
    m_posRelativeToParent = a_relative;
    m_useParentAnchor = a_fromAnchor;
}

// 0x801EAAD8
// The child with this name, or NULL
Widget* Widget::GetChildByName(const String& a_name) {
    for (unsigned int i = 0; i < m_children.m_size; i++) {
        if (strcmp(m_children.m_data[i]->m_name.m_chars, a_name.m_chars) == 0) {
            return m_children.m_data[i];
        }
    }
    return 0;
}

// 0x801EAB6C
// The child at a_index, or NULL
Widget* Widget::GetChildByIndex(int a_index) {
    //! @bug: lets a_index equal the number of children through, which reads past the last one. No
    //! script or caller passes it.
#if AVOID_UB || FIX_BUGS
    if (a_index >= 0 && a_index < (int)m_children.m_size)
#else
    if (a_index >= 0 && a_index <= (int)m_children.m_size)
#endif
    {
        return m_children.m_data[a_index];
    }
    return 0;
}

// 0x801EAB98
// The running effect of a kind, or NULL
WidgetEffect* Widget::GetEffect(int a_kind) {
    ListIterator<ListLink> it(&m_effects);
    for (it.Begin(&m_effects); it.IsValid(); ++it) {
        if (static_cast<WidgetEffect*>(it.m_node)->GetKind() == a_kind) {
            return static_cast<WidgetEffect*>(it.m_node);
        }
    }
    return 0;
}

// 0x801EAC38
// Whether an effect of a type is running
bool Widget::HasEffect(int a_type) {
    ListIterator<ListLink> it(&m_effects);
    for (it.Begin(&m_effects); it.IsValid(); ++it) {
        if (static_cast<WidgetEffect*>(it.m_node)->GetType() == a_type) {
            return true;
        }
    }
    return false;
}

// 0x801EACD8
// Stops the running effect of a kind
void Widget::StopEffect(int a_kind) {
    WidgetEffect* effect = GetEffect(a_kind);
    if (effect != 0) {
        StopWidgetEffect(effect);
    }
}

// 0x801EAD84
void Widget::DeleteEffects() {
    while (m_effects.m_next != &m_effects) {
        ListLink* first = m_effects.m_next;
        if (first == &m_effects) {
            first = 0;
        } else {
            first->m_next->m_prev = first->m_prev;
            first->m_prev->m_next = first->m_next;
        }
        delete static_cast<WidgetEffect*>(first);
    }
}

// 0x801EAE0C
// Its script object, made the first time
gmUserObject* Widget::GetScriptObject() {
    if (m_scriptObject != 0) {
        return m_scriptObject;
    }
    m_scriptObject = g_scriptMachine->AllocUserObject(this, s_widgetType);
    return m_scriptObject;
}

// 0x801EAE5C
// Cuts its script object loose
void Widget::ClearScriptObject() {
    if (m_scriptObject != 0) {
        m_scriptObject->m_user = 0;
        m_scriptObject = 0;
    }
}
