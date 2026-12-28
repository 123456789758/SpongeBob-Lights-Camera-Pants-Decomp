#ifndef GAME_SLIDERWIDGET_H
#define GAME_SLIDERWIDGET_H

// The file name is made up (the original's isn't known).
// SliderWidget, a texture that shows a value from 0 to 1 by moving an indicator widget along itself
// (SliderWidget.cpp). The SO_ constants are real (scripts); the other names are made up, and unknown
// things keep their address names.

#include "game/ui/widgets/TextureWidget.h"

// SliderWidget::m_sliderType: the side the value starts at; the names are real (scripts)
enum SliderOrientation {
    SO_HORIZ_LEFT,
    SO_HORIZ_RIGHT,
    SO_VERT_TOP,
    SO_VERT_BOTTOM
};

class SliderWidget : public TextureWidget {
public:
    SliderWidget(const String& a_name);
    virtual ~SliderWidget();
    virtual bool Load(LayoutElement* a_element);
    virtual bool Init();
    virtual bool Update(float a_dt);
    virtual bool CopyTo(Widget* a_dest);
    virtual int GetType();

    void SetSliderType(int a_type);
    void SetIndicatorWidget(const String& a_name);
    // Makes an indicator if there isn't one
    const String& GetIndicatorWidget();
    // Moves to the value over a_time
    void SetSliderValue(float a_value, float a_time);
    // Where the indicator goes for the value shown
    void GetIndicatorPosition(Widget* a_indicator, Vector2* a_pos);

    /* 0xA4 */ String m_indicatorName;
    /* 0xA8 */ float m_startPadding;  // the room left at each end
    /* 0xAC */ float m_endPadding;
    /* 0xB0 */ int m_sliderType;     // SliderOrientation
    /* 0xB4 */ float m_sliderValue;  // the value it's going to
    /* 0xB8 */ float m_shownValue;
    /* 0xBC */ float m_valueSpeed;   // change of the value shown per second
    /* 0xC0 */ bool m_ownsIndicator;  // it made the indicator
};

#endif
