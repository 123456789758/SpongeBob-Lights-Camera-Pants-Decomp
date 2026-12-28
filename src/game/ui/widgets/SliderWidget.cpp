// The file name is made up (the original's isn't known).
// The slider widget: a texture with an indicator widget that it moves along itself to show a value
// from 0 to 1, changing it over time if asked. The SO_ constants are real (scripts); the other names
// are made up, and unknown things keep their address names.
#include "game/ui/widgets/SliderWidget.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/widgets/TextWidget.h"
#include <stdlib.h>
#include <string.h>

// The value's limits, as drawn and as set
#pragma push
#pragma explicit_zero_data on
float g_minShownValue = 0.0f;
float g_maxShownValue = 1.0f;
float g_minSliderValue = 0.0f;
float g_maxSliderValue = 1.0f;
#pragma pop

// Anchors the indicator to the middle of the slider's left side (its top side if vertical)
static inline void AnchorIndicator(SliderWidget* a_slider) {
    Widget* indicator = a_slider->m_layout->GetWidget(a_slider->m_indicatorName);
    if (indicator != 0) {
        if (a_slider->m_sliderType == SO_HORIZ_LEFT || a_slider->m_sliderType == SO_HORIZ_RIGHT) {
            SetWidgetAnchor(indicator, 0.0f, 0.5f);
        } else {
            SetWidgetAnchor(indicator, 0.5f, 0.0f);
        }
        indicator->SetPosition(0.0f, 0.0f, 0.0f, EASE_LINEAR);
    }
}

// 0x801F2C78
SliderWidget::SliderWidget(const String& a_name) : TextureWidget(a_name) {
    m_sliderValue = 0.0f;
    m_sliderType = SO_HORIZ_LEFT;
    m_ownsIndicator = false;
    m_indicatorName = "";
    m_startPadding = 0.0f;
    m_endPadding = 0.0f;
    m_valueSpeed = 0.0f;
    m_shownValue = 0.0f;
}

// 0x801F2D04
SliderWidget::~SliderWidget() {
    Release();
}

// 0x801F2D84
bool SliderWidget::Init() {
    return true;
}

// 0x801F2D8C
// Moves the value shown towards the value it's going to
bool SliderWidget::Update(float a_dt) {
    if (m_valueSpeed != 0.0f) {
        m_shownValue += m_valueSpeed * a_dt;
        m_shownValue = Clamp(m_shownValue, g_minShownValue, g_maxShownValue);
        Widget* indicator = m_layout->GetWidget(m_indicatorName);
        if (indicator != 0) {
            Vector2 pos;
            GetIndicatorPosition(indicator, &pos);
            indicator->SetPosition(pos.x, pos.y, 0.0f, EASE_LINEAR);
            if (m_valueSpeed < 0.0f) {
                if (m_shownValue <= m_sliderValue) {
                    SetSliderValue(m_sliderValue, 0.0f);
                }
            } else {
                if (m_shownValue >= m_sliderValue) {
                    SetSliderValue(m_sliderValue, 0.0f);
                }
            }
        }
    }
    return TextureWidget::Update(a_dt);
}

// 0x801F2EAC
void SliderWidget::SetSliderType(int a_type) {
    m_sliderType = a_type;
    AnchorIndicator(this);
    SetSliderValue(m_sliderValue, 0.0f);
}

// 0x801F2F48
// Makes the named widget the indicator, removing one it made before
void SliderWidget::SetIndicatorWidget(const String& a_name) {
    if (m_ownsIndicator && strcmp(m_indicatorName.CStr(), a_name.CStr()) != 0) {
        m_layout->RemoveWidgetByName(m_indicatorName);
    }
    m_indicatorName = a_name;
    Widget* indicator = m_layout->GetWidget(a_name);
    if (indicator != 0) {
        if (indicator->m_parent != 0) {
            indicator->m_parent->DetachChild(indicator);
        }
        indicator->SetPosRelativeToParent(true, true);
        AttachChild(indicator);
    }
    AnchorIndicator(this);
    SetSliderValue(m_sliderValue, 0.0f);
}

// 0x801F3080
const String& SliderWidget::GetIndicatorWidget() {
    Widget* indicator = m_layout->GetWidget(m_indicatorName);
    if (indicator == 0) {
        indicator = m_layout->AddWidget(m_name + "_indicator", WT_TEXTURE, -1);
        indicator->m_useLayout = false;
        indicator->SetPosition(0.0f, 0.0f, 0.0f, EASE_LINEAR);
        indicator->m_justify = JT_MIDDLE_CENTER;
        m_ownsIndicator = true;
        const String& name = indicator->m_name;
        SetIndicatorWidget(name);
        return m_indicatorName;
    }
    return m_indicatorName;
}

// 0x801F3244
void SliderWidget::SetSliderValue(float a_value, float a_time) {
    m_sliderValue = Clamp(a_value, g_minSliderValue, g_maxSliderValue);
    Widget* indicator = m_layout->GetWidget(m_indicatorName);
    if (a_time < 0.000001f) {
        m_shownValue = m_sliderValue;
        m_valueSpeed = 0.0f;
        if (indicator != 0) {
            Vector2 pos;
            GetIndicatorPosition(indicator, &pos);
            indicator->SetPosition(pos.x, pos.y, 0.0f, EASE_LINEAR);
        }
    } else {
        m_valueSpeed = (m_sliderValue - m_shownValue) / a_time;
    }
}

// 0x801F3324
void SliderWidget::GetIndicatorPosition(Widget* a_indicator, Vector2* a_pos) {
    float padding = m_startPadding + m_endPadding;
    a_pos->x = a_indicator->m_x;
    a_pos->y = a_indicator->m_y;
    if (m_sliderType == SO_HORIZ_LEFT) {
        a_pos->x = m_shownValue * (m_extents.x - padding) + m_startPadding;
    } else if (m_sliderType == SO_HORIZ_RIGHT) {
        a_pos->x = (1.0f - m_shownValue) * (m_extents.x - padding) + m_startPadding;
    } else if (m_sliderType == SO_VERT_TOP) {
        a_pos->y = m_shownValue * (m_extents.y - padding) + m_startPadding;
    } else if (m_sliderType == SO_VERT_BOTTOM) {
        a_pos->y = (1.0f - m_shownValue) * (m_extents.y - padding) + m_startPadding;
    }
}

// 0x801F33E4
// Reads the indicator ("slider") and the value
bool SliderWidget::Load(LayoutElement* a_element) {
    if (TextureWidget::Load(a_element)) {
        XmlAttributes& attributes = a_element->m_attributes;
        String slider(attributes.Get("slider"));
        String vertical(attributes.Get("vertical"));  // not used
        String value(attributes.Get("value"));
        if (strcmp(slider.CStr(), "") != 0) {
            SetIndicatorWidget(slider);
        }
        if (strcmp(value.CStr(), "") != 0) {
            SetSliderValue(atof(value.CStr()), 0.0f);
        }
        return true;
    }
    return false;
}

// 0x801F35EC
// The copy gets an indicator of its own
bool SliderWidget::CopyTo(Widget* a_dest) {
    if (TextureWidget::CopyTo(a_dest) && a_dest != 0 && a_dest->GetType() == WT_SLIDER && a_dest != 0) {
        SliderWidget* dest = (SliderWidget*)a_dest;
        Widget* copy;
        dest->m_ownsIndicator = false;
        dest->m_sliderType = m_sliderType;
        dest->m_sliderValue = m_sliderValue;
        dest->m_shownValue = m_shownValue;
        dest->m_valueSpeed = m_valueSpeed;
        Widget* indicator = m_layout->GetWidget(m_indicatorName);
        if (indicator != 0) {
            dest->m_indicatorName = dest->m_name + "_indicator";
            DisplayLayout* screen = dest->m_layout;
            copy = screen->AddWidget(dest->m_indicatorName, indicator->GetType(), -1);
            if (copy == 0 || !indicator->CopyTo(copy)) {
                return false;
            }
            DetachChild(copy);
            dest->AttachChild(copy);
            dest->m_ownsIndicator = true;
        }
        return true;
    }
    return false;
}

// 0x801F3774
int SliderWidget::GetType() {
    return WT_SLIDER;
}
