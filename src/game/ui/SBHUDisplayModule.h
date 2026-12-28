#ifndef GAME_SBHUDISPLAYMODULE_H
#define GAME_SBHUDISPLAYMODULE_H

#include "game/rendering/LightManager.h"
#include "game/ui/SBDisplayModule.h"
#include "engine/rendering/RenderSystem.h"

// The file name is made up (the original's isn't known).
// SBHUDisplayModule (SBHUDisplayModule.cpp): the HUD, a display module of its own drawn over the game
// with its own camera and lights. SBHUDisplayModule is real (a script global); the other names are
// made up. Unknown things keep their address names.

struct RpLight;
class OverlayLayout;

class SBHUDisplayModule : public SBDisplayModule {  // real (script)
public:
    OverlayLayout* GetOverlay() const { return m_overlay; }

    SBHUDisplayModule();
    virtual ~SBHUDisplayModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual bool IsHUD();
    // With an SBLoadingModule that isn't done yet (IsFadedOut), only queues the name there
    virtual bool SetActiveLayout(const String& a_name);
    virtual float GetScreenAspect();
    virtual bool UsesWidgetDepth();
    // If a_direct, shows it now; if not, as SetActiveLayout
    virtual bool SwitchLayout(const String& a_name, bool a_direct);

    void DrawLayout(DisplayLayout* a_layout, RwMatrixTag* a_matrix);
    bool CreateCamera();
    void DestroyCamera();
    // The part of the screen in use, as fractions of it
    void SetViewArea(float a_width, float a_height);
    void GetViewArea(float* a_x, float* a_y, float* a_width, float* a_height);
    // The screen's size
    void GetScreenSize(float* a_width, float* a_height);
    void CreateDemoMessage();

    /* 0xC0 */ float m_screenWidth;
    /* 0xC4 */ float m_screenHeight;
    /* 0xC8 */ float m_viewX;  // the part in use
    /* 0xCC */ float m_viewY;
    /* 0xD0 */ float m_viewWidth;
    /* 0xD4 */ float m_viewHeight;
    /* 0xD8 */ bool m_isStarted;  // whether it's started
    /* 0xDC */ RwCamera* m_camera;
    /* 0xE0 */ OverlayLayout* m_overlay;  // the overlay
    /* 0xE4 */ DisplayLayout* m_demoLayout;  // the demo's message
    /* 0xE8 */ float m_demoFlashTime;
    /* 0xEC */ DisplayLayout* m_topLayout;  // drawn over the active layout
    /* 0xF0 */ DisplayLayout* m_splitsLayout;
    /* 0xF4 */ LightSet m_lightSet;
    /* 0xF8 */ RpLight* m_fillLight;
    /* 0xFC */ RpLight* m_keyLight;
    /* 0x100 */ RpLight* m_ambientLight;
    /* 0x104 */ unsigned char m_fillLightSlot;  // the lights' slots
    /* 0x105 */ unsigned char m_keyLightSlot;
    /* 0x106 */ unsigned char m_ambientLightSlot;
};

// The HUD to use while a game screen is being made (NULL to have it make its own)
extern SBHUDisplayModule* g_pendingHUD;
// The HUD (NULL if there isn't one)
SBHUDisplayModule* GetHUD();
// Pulls a point of the view in towards its middle if it's outside the margin
void ClampToScreenSafe(float a_margin, float* a_x, float* a_y);

#endif
