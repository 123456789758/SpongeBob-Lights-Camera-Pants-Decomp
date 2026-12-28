#ifndef GAME_FRONTENDSCREEN_H
#define GAME_FRONTENDSCREEN_H

// The file name is made up (the original's isn't known).
// The front end's screen. The names are made up, and unknown things keep their address names.

#include "game/rendering/PrimitivePasses.h"

class SoundInstance;
class SBScreenFxModule;
class SBHUDisplayModule;
class SBLevelSelectModule;
class SBCharSelectModule;
class SBTitleModule;
class SBTrailerModule;

// Runs the title, level and character select, trailers and the levels started from them
class FrontEndScreen : public LevelScreenBase {
public:
    FrontEndScreen(SBHUDisplayModule* a_hud);
    virtual ~FrontEndScreen();
    virtual void CreateModules();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Stop();
    virtual int GetOwnSlot();
    virtual bool SetState(int a_state);

    // Start and stop the title music
    void StartMusic(float a_fade);
    void StopMusic(float a_fade);

    /* 0x28 */ float m_musicRestartTimer;  // until the music starts again; off if < 0
    /* 0x2C */ SBScreenFxModule* m_screenFx;
    /* 0x30 */ SBHUDisplayModule* m_hud;
    /* 0x34 */ SBLevelSelectModule* m_levelSelect;
    /* 0x38 */ SBCharSelectModule* m_charSelect;
    /* 0x3C */ SBTitleModule* m_title;
    /* 0x40 */ SBTrailerModule* m_trailers;
    /* 0x44 */ SoundInstance* m_music;
};

#endif
