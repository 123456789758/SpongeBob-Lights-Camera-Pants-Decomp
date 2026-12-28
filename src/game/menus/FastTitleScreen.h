#ifndef GAME_FASTTITLESCREEN_H
#define GAME_FASTTITLESCREEN_H

// The file name is made up (the original's isn't known).
// The title movie screen (some of its functions are in PackedKeyFrames.cpp). The names are made up.

#include "game/menus/BootScreen.h"
#include "game/movies/SBTrailerModule.h"
#include "engine/sound/SoundManager.h"
#include "engine/sound/StringArray.h"

// Plays the title movie with music, then a level's demo unless a button is pressed
class FastTitleScreen : public Screen {
public:
    FastTitleScreen();
    virtual ~FastTitleScreen();
    virtual void CreateModules();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Stop();
    virtual int GetOwnSlot();
    // Sets the state (2 about to play a movie, 4 playing it)
    virtual bool SetState(int a_state);

    void AddMovies();
    inline bool PlayMovie(unsigned int a_index);  // false if it can't
    inline void StopMusic();
    void StopPlayback();  // the music and the movie

    /* 0x10 */ FMVModule* m_movie;  // the movie module
    /* 0x14 */ int m_state;  // the state
    /* 0x18 */ StringArray m_movies;  // file names
    /* 0x28 */ int m_movieIndex;
    /* 0x2C */ unsigned int m_nextMovie;
    /* 0x30 */ SoundInstance* m_music;
    /* 0x34 */ SoundManager* m_sounds;
};

extern int g_fastTitleMinEntryPoint;
extern int g_fastTitleMaxEntryPoint;

#endif
