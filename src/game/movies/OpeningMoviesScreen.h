#ifndef GAME_OPENINGMOVIESSCREEN_H
#define GAME_OPENINGMOVIESSCREEN_H

// The file name is made up (the original's isn't known).
// The screen that plays the movies the game starts with and loads the fonts
// (OpeningMoviesScreen.cpp). The names are made up; unknown ones keep their addresses.

#include "engine/EngineTypes.h"
#include "engine/sound/StringArray.h"
#include "engine/util/SharedString.h"
#include "game/system/SBGame.h"
#include "game/movies/FMVModule.h"

// What the screen's doing: 1 and 3 are only asked of SetState, which turns them into 2 and 4
enum OpeningMoviesState {
    OPENING_REQUEST_NEXT = 1,
    OPENING_NEXT = 2,
    OPENING_REQUEST_PLAYING = 3,
    OPENING_PLAYING = 4
};

// Plays each of its movies in turn
class OpeningMoviesScreen : public Screen {
public:
    OpeningMoviesScreen();
    virtual ~OpeningMoviesScreen();
    virtual void CreateModules();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Stop();
    // 0x8028B900
    virtual int GetOwnSlot() { return 4; }
    void AddMovies();
    void PlayMovie(unsigned int a_index) {
        if (a_index < m_movies.m_size) {
            m_playing = a_index;
            m_fmv->PlayMovie(String(m_movies.m_data[a_index]).m_chars, false, 0);
        }
    }
    virtual bool SetState(int a_state);

    /* 0x10 */ FMVModule* m_fmv;
    /* 0x14 */ int m_state;                 // an OpeningMoviesState (0 at first)
    /* 0x18 */ StringArray m_movies;        // their file names
    /* 0x28 */ Array<bool> m_canSkip;       // one for each movie
    /* 0x38 */ unsigned int m_playing;      // index of the movie playing
    /* 0x3C */ unsigned int m_next;
};

#endif
