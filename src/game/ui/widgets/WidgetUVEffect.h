#ifndef GAME_WIDGETUVEFFECT_H
#define GAME_WIDGETUVEFFECT_H

// The file name is made up (the original's isn't known).
// WidgetUVEffect, the effect on a texture widget's texture coordinates (WidgetUVEffect.cpp). The
// names are made up, and unknown things keep their address names.

#include "engine/animation/AnimBlender.h"
#include "game/ui/widgets/TextureWidget.h"

// Moves a texture widget's texture coordinates to new ones over time (u and v each have their own
// speed and easing)
class WidgetUVEffect : public WidgetEffect {
public:
    // Starts from the coordinates the widget has
    WidgetUVEffect(TextureWidget* a_widget) : WidgetEffect(a_widget) {
        float uv[4];
        static_cast<TextureWidget*>(m_widget)->GetTextureUV(uv);
        m_uv[0].x = uv[0];
        m_uv[0].y = uv[1];
        m_uv[1].x = uv[2];
        m_uv[1].y = uv[3];
        m_progressU = m_progressV = 1.0f;
        m_rateU = m_rateV = 0.0f;
    }
    virtual ~WidgetUVEffect();
    virtual int GetKind();
    virtual int GetType();
    virtual bool CanRestart();
    virtual void Update(float a_dt);

    // All four coordinates over a_time
    void Start(float a_u0, float a_v0, float a_u1, float a_v1, float a_time, int a_ease);
    // The two u coordinates (at once if a_time is 0)
    void StartU(float a_u0, float a_u1, float a_time, int a_ease);

    /* 0x10 */ Vector2 m_uv[2];  // the coordinates now
    /* 0x20 */ Vector2 m_fromUV[2];
    /* 0x30 */ Vector2 m_toUV[2];
    /* 0x40 */ float m_progressU;  // 0 to 1
    /* 0x44 */ float m_progressV;
    /* 0x48 */ float m_rateU;  // one over the time it takes
    /* 0x4C */ float m_rateV;
    /* 0x50 */ int m_easeU;  // WidgetEase
    /* 0x54 */ int m_easeV;
};

#endif
