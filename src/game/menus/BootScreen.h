#ifndef GAME_BOOTSCREEN_H
#define GAME_BOOTSCREEN_H

// The file name is made up (the original's isn't known).
// The boot screen (some of its functions are in SBBootModule.cpp). The names are made up.

#include "engine/util/SharedString.h"
#include "game/system/SBGame.h"

class SBBootModule;
class SBFSMDisplayModule;
class SBHUDisplayModule;

// Runs the boot module, the memory card menu and the HUD
class BootScreen : public Screen {
public:
    BootScreen();
    virtual ~BootScreen();
    virtual void CreateModules();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual int GetOwnSlot();

    /* 0x10 */ SBHUDisplayModule* m_hud;
    /* 0x14 */ bool m_isCleared;  // the screen was cleared last frame
    /* 0x18 */ SBBootModule* m_bootModule;
    /* 0x1C */ SBFSMDisplayModule* m_fsmDisplay;  // the memory card menu
};

#endif
