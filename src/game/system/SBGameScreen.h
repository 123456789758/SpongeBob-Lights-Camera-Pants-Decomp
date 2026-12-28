#ifndef GAME_SBGAMESCREEN_H
#define GAME_SBGAMESCREEN_H

// The file name is made up (the original's isn't known).
// The level screen (SBGameScreen.cpp): the level and the menus on top of it. The names are made up.

#include "game/rendering/PrimitivePasses.h"

class SBHUDisplayModule;
class SBInGamePauseModule;
class SBTallyModule;

// The level screen. States: 0 nothing, 1 menus, 2 loading, 3 playing, 5, 6 paused, 7 the tally
class SBGameScreen : public LevelScreenBase {
public:
    SBGameScreen(SBHUDisplayModule* a_hud);
    virtual ~SBGameScreen();
    virtual void CreateModules();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Stop();
    virtual int GetOwnSlot();
    virtual bool SetState(int a_state);
    virtual void SetHUD(Module* a_hud);
    // Resets the pause menu's pad mask
    void ResetPauseMenuPadMask();

    /* 0x28 */ Module* m_screenFx;
    /* 0x2C */ SBHUDisplayModule* m_hud;
    /* 0x30 */ SBInGamePauseModule* m_pauseMenu;
    /* 0x34 */ SBTallyModule* m_tally;
    /* 0x38 */ bool m_isLevelHidden;
    /* 0x39 */ bool m_wasGivenHud;
};

#endif
