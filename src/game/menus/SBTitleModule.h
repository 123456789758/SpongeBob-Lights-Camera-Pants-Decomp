#ifndef GAME_SBTITLEMODULE_H
#define GAME_SBTITLEMODULE_H

// The file name is made up (the original's isn't known).
// The title screen's module. The names are made up, and unknown things keep their address names.

#include "engine/sound/StringArray.h"
#include "game/movies/FMVModule.h"

// Plays the title movie, waits for a button, and now and then shows a demonstration
class SBTitleModule : public FMVModule {
public:
    enum { STATE_IDLE, STATE_START, STATE_WAIT, STATE_CHOOSE_DEMO, STATE_DEMO };

    SBTitleModule();
    virtual ~SBTitleModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual void OnSetUpdateEnabled(bool a_fromMenu);
    virtual bool SetState(int a_state);

    void PlayDemoMovie(unsigned int a_index);
    void StopMovie();
    void LeaveTitle();  // to the menus
    void SetMusicPlaying(bool a_play);

    /* 0x18 */ float m_time;  // since the title movie started
    /* 0x1C */ int m_state;    // the state (STATE_...)
    /* 0x20 */ StringArray m_demoMovies;  // nothing adds to it
};

#endif
