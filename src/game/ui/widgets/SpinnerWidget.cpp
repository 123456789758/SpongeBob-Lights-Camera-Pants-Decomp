// The file name is made up (the original's isn't known).
// The spinner widget: a list of other widgets' names of which one is shown at a time, with an arrow
// on each side of it (a menu's left and right choice). The names are made up, and unknown things
// keep their address names.

#include "game/ui/widgets/SpinnerWidget.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/widgets/TextureWidget.h"
#pragma explicit_zero_data on
int g_minSpinnerIndex = 0;
#pragma explicit_zero_data off

// The arrows' place in their texture (u0, v0, u1, v1)
static const float s_arrowUV[4] = {0.0f, 0.0f, 1.0f, 1.0f};

// 0x80262414
SpinnerWidget::SpinnerWidget(const String& a_name) : Widget(a_name)
{
    m_spinnerIndex = 0;
    m_leftArrow = 0;
    m_rightArrow = 0;
    m_isInitialised = false;
    m_arrowPadding = 0.0f;
}

// 0x8026247C
SpinnerWidget::~SpinnerWidget()
{
}

// 0x802624F0
// Makes the two arrows
bool SpinnerWidget::Init()
{
    m_leftArrow = (TextureWidget*)m_layout->AddWidget(m_name + String("_leftArrow"), WT_TEXTURE, -1);
    m_leftArrow->m_flipType = FLIP_HORIZONTAL;
    m_leftArrow->SetTexture("tx8_hud_arrow");
    m_leftArrow->SetTextureUV(s_arrowUV[0], s_arrowUV[1], s_arrowUV[2], s_arrowUV[3], 0.0f, EASE_LINEAR);
    m_leftArrow->SetDimensions(32.0f, 32.0f);
    m_leftArrow->m_addressMode = AM_CLAMP;
    m_leftArrow->SetPosition(0.0f, 0.0f, 0.0f, EASE_LINEAR);
    m_leftArrow->m_useLayout = false;
    m_leftArrow->SetPosRelativeToParent(true, true);
    m_leftArrow->SetParentAnchor(0.0f, 0.5f);
    m_leftArrow->m_justify = JT_MIDDLE_LEFT;

    m_rightArrow = (TextureWidget*)m_layout->AddWidget(m_name + String("_rightArrow"), WT_TEXTURE, -1);
    m_rightArrow->SetTexture("tx8_hud_arrow");
    m_rightArrow->SetTextureUV(s_arrowUV[0], s_arrowUV[1], s_arrowUV[2], s_arrowUV[3], 0.0f, EASE_LINEAR);
    m_rightArrow->SetDimensions(32.0f, 32.0f);
    m_rightArrow->m_addressMode = AM_CLAMP;
    m_rightArrow->SetPosition(0.0f, 0.0f, 0.0f, EASE_LINEAR);
    m_rightArrow->m_useLayout = false;
    m_rightArrow->SetPosRelativeToParent(true, true);
    m_rightArrow->SetParentAnchor(1.0f, 0.5f);
    m_rightArrow->m_justify = JT_MIDDLE_RIGHT;

    AttachChild(m_leftArrow);
    AttachChild(m_rightArrow);
    return Widget::Init();
}

// 0x8026278C
// Sizes itself round the chosen entry and its arrows
bool SpinnerWidget::Update(float a_dt)
{
    if (!m_isInitialised) {
        Init();
    }
    if (m_widgetNames.m_size != 0) {
        m_leftArrow->SetDimensions(32.0f, 32.0f);
        m_rightArrow->SetDimensions(32.0f, 32.0f);
        Widget* widget = m_layout->GetWidget(m_widgetNames.m_data[m_spinnerIndex]);
        if (widget != 0) {
            float height = widget->m_extents.y;
            float width = widget->m_extents.x;
            if (m_leftArrow != 0) {
                width = 2.0f * (m_arrowPadding + m_leftArrow->m_extents.x) + width;
                if (m_leftArrow->m_extents.y > height) {
                    height = m_leftArrow->m_extents.y;
                }
            }
            Vector2 size;
            size.x = width;
            size.y = height;
            SetExtents(&size);
        }
    } else {
        float width = 0.0f;
        float height = 0.0f;
        if (m_leftArrow != 0) {
            width = 2.1f * m_leftArrow->m_extents.x;
            height = m_leftArrow->m_extents.y;
        }
        Vector2 size;
        size.x = width;
        size.y = height;
        SetExtents(&size);
    }
    return Widget::Update(a_dt);
}

// 0x802628DC
bool SpinnerWidget::CopyTo(Widget* a_dest)
{
    return true;
}

// 0x802628E4
void SpinnerWidget::SetSpinnerIndex(int a_index, bool a_show)
{
    Select(a_index, a_show);
}

// 0x80262988
int SpinnerWidget::AddWidget(Widget* a_widget)
{
    if (a_widget != 0) {
        return AttachWidget(a_widget->m_name);
    }
    return -1;
}

// 0x802629BC
int SpinnerWidget::AttachWidget(const String& a_name)
{
    m_widgetNames.Add(a_name);
    ShowSelected();
    return m_widgetNames.m_size - 1;
}

// Takes a name out of a list, keeping the rest in order; nothing if a_index is past the end
static inline void RemoveName(StringArray& a_names, unsigned int a_index)
{
    if (a_index < a_names.m_size) {
        for (unsigned int i = a_index + 1; i < a_names.m_size; i++) {
            a_names.m_data[i - 1] = a_names.m_data[i];
        }
        a_names.m_size--;
        a_names.m_data[a_names.m_size].~String();
    }
}

// 0x80262A48
// Keeps the choice on the same entry; removing the chosen one chooses the first
void SpinnerWidget::RemoveWidget(const String& a_name)
{
    int index = GetIndexOfWidget(a_name);
#if FIX_BUGS
    if (index == -1) {
        return;
    }
#endif
    if (index == m_spinnerIndex) {
        m_spinnerIndex = 0;
    } else if (index < m_spinnerIndex) {
        //! @bug: a name that isn't in the list has index -1 and comes here too: the choice moves
        //! back one (from the first entry to -1, which the next update then reads). The menu script
        //! only removes names it attached, so nothing does this.
        m_spinnerIndex--;
#if AVOID_UB
        if (m_spinnerIndex < 0) {
            m_spinnerIndex = 0;
        }
#endif
    }
    RemoveName(m_widgetNames, index);
}

// The last entry with a name (only inlined in the caller)
static inline unsigned int FindName(const StringArray& a_names, const String& a_name)
{
    if (a_names.m_size == 0) {
        return -1;
    }
    unsigned int index = a_names.m_size - 1;
    do {
        if (strcmp(a_names.m_data[index].m_chars, a_name.m_chars) == 0) {
            return index;
        }
    } while (index-- != 0);
    return -1;
}

// 0x80262B0C
int SpinnerWidget::GetIndexOfWidget(const String& a_name)
{
    int index = FindName(m_widgetNames, a_name);
    if (index != -1) {
        return index;
    }
    return -1;
}

// 0x80262BAC
String SpinnerWidget::GetWidgetAtIndex(int a_index)
{
    //! @bug: index == m_size passes this check and reads past the last name (GetCurrentWidget
    //! does so on an empty spinner). The one script call is on the player number spinner, which is
    //! never empty, so nothing does this.
#if AVOID_UB || FIX_BUGS
    if (a_index < 0 || a_index >= (int)m_widgetNames.m_size)
#else
    if (a_index < 0 || a_index > (int)m_widgetNames.m_size)
#endif
    {
        return "";
    }
    return m_widgetNames.m_data[a_index];
}

// 0x80262C00
String SpinnerWidget::GetCurrentWidget()
{
    return GetWidgetAtIndex(m_spinnerIndex);
}

// 0x80262C30
// Wraps to the first after the last
void SpinnerWidget::IncrementSpinner()
{
    int index = m_spinnerIndex + 1;
    if (index == m_widgetNames.m_size) {
        index = 0;
    }
    Select(index, true);
}

// 0x80262CD0
// Wraps to the last before the first
void SpinnerWidget::DecrementSpinner()
{
    int index = m_spinnerIndex - 1;
    if (index < 0) {
        index = m_widgetNames.m_size - 1;
    }
    Select(index, true);
}

// 0x80262D70
// Shows or hides the arrows and the chosen entry
void SpinnerWidget::SetVisible(bool a_visible)
{
    for (int i = 0; i < (int)m_widgetNames.m_size; i++) {
        HideEntry(i);
    }
    if (m_leftArrow != 0 && m_rightArrow != 0) {
        m_leftArrow->SetVisible(a_visible);
        m_rightArrow->SetVisible(a_visible);
    }
    if (a_visible && m_widgetNames.m_size != 0) {
        ShowEntry(m_spinnerIndex);
    }
    m_isVisible = a_visible;
}

// 0x80262E38
void SpinnerWidget::ShowSelected()
{
    for (int i = 0; i < (int)m_widgetNames.m_size; i++) {
        HideEntry(i);
    }
    if (m_widgetNames.m_size != 0) {
        ShowEntry(m_spinnerIndex);
    }
}

// 0x80262EA0
void SpinnerWidget::ShowEntry(int a_index)
{
    Widget* widget = m_layout->GetWidget(m_widgetNames.m_data[a_index]);
    if (widget != 0) {
        widget->SetVisible(true);
    }
}

// 0x80262EEC
void SpinnerWidget::HideEntry(int a_index)
{
    Widget* widget = m_layout->GetWidget(m_widgetNames.m_data[a_index]);
    if (widget != 0) {
        widget->SetVisible(false);
    }
}

// 0x80262F38
int SpinnerWidget::GetType()
{
    return WT_SPINNER;
}
