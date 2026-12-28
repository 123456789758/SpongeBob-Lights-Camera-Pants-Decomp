// The file name is made up (the original's isn't known).
// The boot module: loads the boot strings and font, shows the boot layout and then the memory card's,
// and ends when the memory card menu is done. SBBootModule is a real name; the others are made up.

#include "game/menus/SBBootModule.h"
#include "game/menus/BootScreen.h"
#include "game/system/SBZone.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "game/system/SBLevelModule.h"
#include "game/UnlockIds.h"
#include "engine/text/FontCache.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/text/StringTable.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include <new>

struct RwRaster;
extern "C" {
RwRaster* RwRasterPushContext(RwRaster* a_raster);
RwRaster* RwRasterPopContext();
RwRaster* RwRasterClear(int a_value);
}

extern MenuFSM* g_memCardFSM;
// What g_secondMoviePlayer points at, as this unit calls it: the calls pass no arguments, and nothing
// ever sets it (GameLoop.h types it as the movie screen, MoviePlayer)
class SBBootModuleMovie {
public:
    virtual void fn_vt08();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    virtual void fn_vt14();
};
extern const char* g_fsmModuleName;
const char* g_fsmModuleName = "BootModeFSM";  // the memory card menu's module name

static const char s_stringFile[] = "boot.str";
static const char s_fontName[] = "sbhud.fon";
static const char s_layoutName[] = "BootModuleLayout";
static const char s_memCardLayoutName[] = "BootModuleLayoutMemCard";

// 0x802B4E70
SBBootModule::SBBootModule()
    : m_state(0), m_idleTime(0.0f), m_isFontLoaded(false), unk21(true), m_bootWidget(0), m_memCardState(0)
{
}

// 0x802B4F08
SBBootModule::~SBBootModule()
{
}

// 0x802B4F8C
bool SBBootModule::Start()
{
    SetState(m_state, true);
    if (g_secondMoviePlayer != 0) {
        reinterpret_cast<SBBootModuleMovie*>(g_secondMoviePlayer)->fn_vt14();
    }
    m_memCardDocument.m_root->SetName("MenuMemCard");
    m_isFontLoaded = LoadFont(s_fontName);
    LoadStringTable(s_stringFile);
    return true;
}

// 0x802B5010
bool SBBootModule::LoadLayouts()
{
    SBHUDisplayModule* hud = GetHUD();
    hud->AddLayout(s_layoutName, String::EmptyString());
    hud->SetActiveLayout(s_layoutName);
    DisplayLayout* screen = hud->AddLayout(s_memCardLayoutName, String::EmptyString());
    if (GetFSMDisplay() != 0) {
        GetFSMDisplay();
        SetFSMDisplayLayout(screen);
    }
    return true;
}

// 0x802B511C
bool SBBootModule::Stop()
{
    SBHUDisplayModule* hud = GetHUD();
    hud->RemoveLayout(s_layoutName);
    hud->RemoveLayout(s_memCardLayoutName);
    m_bootWidget = 0;
    if (m_isFontLoaded) {
        UnloadFont(s_fontName);
        m_isFontLoaded = false;
    }
    UnloadStringTable(s_stringFile);
    return true;
}

// 0x802B51F8
bool SBBootModule::Update(float a_dt)
{
    if (IsDone()) {
        return true;
    }
    if (g_secondMoviePlayer != 0) {
        reinterpret_cast<SBBootModuleMovie*>(g_secondMoviePlayer)->fn_vt0C();
    }
    switch (m_state) {
    case STATE_BOOT_LAYOUT:
        if (UpdateBootLayout(a_dt)) {
            SetState(m_state + 1, false);
        }
        break;
    case STATE_MEM_CARD:
        if (UpdateMemCard(a_dt)) {
            SetState(m_state + 1, false);
        }
        break;
    }
    return true;
}

// 0x802B52DC
bool SBBootModule::HasVisibleWidgets()
{
    SBHUDisplayModule* hud = GetHUD();
    if (hud != 0 && hud->m_activeLayout != 0) {
        return hud->m_activeLayout->GetVisibleWidgetCount() > 0;
    }
    return false;
}

// 0x802B5328
bool SBBootModule::Draw(float a_dt)
{
    return true;
}

// 0x802B5330
SBHUDisplayModule* SBBootModule::GetHUD() const
{
    return static_cast<SBHUDisplayModule*>(m_list->GetModule("HUD"));
}

// 0x802B5360
SBFSMDisplayModule* SBBootModule::GetFSMDisplay() const
{
    return static_cast<SBFSMDisplayModule*>(m_list->GetModule(g_fsmModuleName));
}

// 0x802B5388
void SBBootModule::SetState(int a_state, bool a_force)
{
    if (m_state != a_state || a_force) {
        SBHUDisplayModule* hud = static_cast<SBHUDisplayModule*>(m_list->GetModule("HUD"));
        switch (m_state) {
        case STATE_BOOT_LAYOUT:
            if (m_bootWidget != 0) {
                m_bootWidget->SetVisible(false);
            }
            break;
        case STATE_MEM_CARD:
            hud->SetActiveLayout(s_layoutName);
            break;
        }
        switch (a_state) {
        case STATE_MEM_CARD:
            if (g_memCardFSM != 0) {
                g_memCardFSM->SetState("S_BOOTSCAN");
            }
            hud->SetActiveLayout(s_memCardLayoutName);
            break;
        }
        m_state = a_state;
        m_idleTime = 0.0f;
        unk21 = true;
    }
}

// 0x802B54E0
bool SBBootModule::UpdateBootLayout(float a_dt)
{
    return true;
}

// 0x802B54E8
bool SBBootModule::UpdateMemCard(float a_dt)
{
    bool done = false;
    Gamepad* pad = g_input->GetPad(0, INPUT_MEMCARD);
    if (pad != 0) {
        if (IsNewlyPressed(pad, 1 << GAMEPAD_UP) || pad->m_axes[5] < -45) {
            m_idleTime = 0.0f;
        } else if (IsNewlyPressed(pad, 1 << GAMEPAD_DOWN) || pad->m_axes[5] > 45) {
            m_idleTime = 0.0f;
        }
    }
    if (m_list->GetModule(g_fsmModuleName) != 0) {
        m_memCardState = static_cast<SBFSMDisplayModule*>(m_list->GetModule(g_fsmModuleName))->m_state;
    }
    switch (m_memCardState) {
    case SBFSMDisplayModule::STATE_NEW_PAGE:
        m_idleTime = 0.0f;
        break;
    case SBFSMDisplayModule::STATE_WAIT:
        break;
    case SBFSMDisplayModule::STATE_DONE:
        done = true;
        break;
    }
    return done;
}
