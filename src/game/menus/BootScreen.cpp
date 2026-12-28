// The file name is made up (the original's isn't known).
// The boot screen: makes the boot module, the memory card menu and the HUD, and runs the menu while
// the boot module waits for it. SBBootModule is a real name; the others are made up.

#include "game/menus/BootScreen.h"
#include "game/menus/SBBootModule.h"
#include "game/system/SBZone.h"
#include "game/system/GameMain.h"
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "game/UnlockIds.h"
#include "engine/rendering/RenderSystem.h"

extern const char* g_fsmModuleName;  // SBBootModule.cpp

extern "C" {
RwRaster* RwRasterClear(int a_value);
RwRaster* RwRasterPopContext();
RwRaster* RwRasterPushContext(RwRaster* a_raster);
}

// 0x802B4950
BootScreen::BootScreen() : m_hud(0), m_isCleared(false), m_bootModule(0), m_fsmDisplay(0)
{
}

// 0x802B49B4
BootScreen::~BootScreen()
{
}

// 0x802B4A24
bool BootScreen::Start()
{
    bool ok = ModuleList::Start();
    if (m_bootModule != 0) {
        m_bootModule->LoadLayouts();
    }
    return ok;
}

// 0x802B4A78
void BootScreen::CreateModules()
{
    m_bootModule = static_cast<SBBootModule*>(MemAlloc(sizeof(SBBootModule), 0));
    new (m_bootModule) SBBootModule;
    AddModule(m_bootModule, "SBBootModule");
    m_bootModule->Module::SetUpdateEnabled(true);
    m_bootModule->Module::SetDrawEnabled(true);
    m_fsmDisplay = static_cast<SBFSMDisplayModule*>(MemAlloc(sizeof(SBFSMDisplayModule), 0));
    new (m_fsmDisplay) SBFSMDisplayModule;
    AddModule(m_fsmDisplay, g_fsmModuleName);
    m_hud = static_cast<SBHUDisplayModule*>(MemAlloc(sizeof(SBHUDisplayModule), 0));
    new (m_hud) SBHUDisplayModule;
    AddModule(m_hud, "HUD");
    SetFSMDisplayGUI(m_hud);
}

// 0x802B4BD0
bool BootScreen::Update(float a_dt)
{
    ModuleList::Update(a_dt);
    if (m_bootModule->m_state == SBBootModule::STATE_MEM_CARD) {
        if (m_fsmDisplay != 0 && !m_fsmDisplay->Module::m_updateEnabled) {
            m_fsmDisplay->Module::SetUpdateEnabled(true);
            m_fsmDisplay->Module::SetDrawEnabled(true);
        }
    } else {
        if (m_fsmDisplay != 0 && m_fsmDisplay->Module::m_updateEnabled) {
            m_fsmDisplay->Module::SetUpdateEnabled(false);
            m_fsmDisplay->Module::SetDrawEnabled(false);
        }
        if (m_bootModule->IsDone()) {
            ResetAndSetBootMode(2);
        }
    }
    return true;
}

// 0x802B4CE0
bool BootScreen::Draw(float a_dt)
{
    if (m_bootModule->HasVisibleWidgets()) {
        RwRasterPushContext(g_renderSystem->m_raster);
        RwRasterClear(0);
        RwRasterPopContext();
        m_isCleared = true;
    } else if (m_isCleared) {
        m_isCleared = false;
    }
    return ModuleList::Draw(a_dt);
}

// 0x802B4D68
bool BootScreen::Stop()
{
    ModuleList::Stop();
    if (m_bootModule != 0) {
        RemoveModule(m_bootModule);
        m_bootModule->~SBBootModule();
        MemFree(m_bootModule);
        m_bootModule = 0;
    }
    if (m_fsmDisplay != 0) {
        RemoveModule(m_fsmDisplay);
        m_fsmDisplay->~SBFSMDisplayModule();
        MemFree(m_fsmDisplay);
        m_fsmDisplay = 0;
    }
    if (m_hud != 0) {
        RemoveModule(m_hud);
        m_hud->~SBHUDisplayModule();
        MemFree(m_hud);
        m_hud = 0;
    }
    return true;
}

// 0x802B4E4C
bool SBBootModule::IsDone()
{
    return m_state >= STATE_DONE;
}

// 0x802B4E68
int BootScreen::GetOwnSlot()
{
    return 3;
}
