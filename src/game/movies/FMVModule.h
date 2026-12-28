#ifndef GAME_FMVMODULE_H
#define GAME_FMVMODULE_H

// The file name is made up (the original's isn't known).
// The module that steps the movie screen (FMVModule.cpp), and the screen itself
// (HVQM4MoviePlayer.cpp). The names are made up; unknown ones keep their addresses.

#include "engine/objects/parts/Module.h"
#include "engine/sound/SoundSystem.h"

struct RwCamera;
class HVQM4PlayerEx;

// What the screen's GetState gives: ended is a movie that has played to its end and isn't closed yet
enum MovieState {
    MOVIE_ENDED = -1,
    MOVIE_CLOSED = 0,
    MOVIE_STOPPED = 1,
    MOVIE_PLAYING = 2,
    MOVIE_LOOPING = 3
};

// The movie screen as the game's top level sees it
class MoviePlayer {
public:
    // 0x800215A8
    virtual void Release() { delete this; }
    // Opens a movie by its name (false if it can't)
    virtual bool Open(const char* a_name) = 0;
    // Closes it, plays it (once, or looping), stops it, updates it, draws it, and gives its
    // MovieState
    virtual bool Close() = 0;
    virtual bool Play(int a_unused) = 0;
    virtual bool PlayLooping(int a_unused) = 0;
    virtual bool Stop(bool a_unused) = 0;
    virtual bool Update() = 0;
    virtual bool Draw() = 0;
    virtual int GetState() = 0;
    // 0x800215E0
    virtual ~MoviePlayer() {}
};

// The movie screen: a movie read through g_hvqm4Player, drawn from its frame's Y, U and V planes,
// with a sound of the same name
class HVQM4MoviePlayer : public MoviePlayer {
public:
    HVQM4MoviePlayer() : m_state(MOVIE_CLOSED) {
        m_yPlane = 0;
        m_uPlane = 0;
        m_vPlane = 0;
        m_sound = 0;
        m_restart = false;
        m_hasDrawn = false;
        m_isSoundHeld = false;
    }
    virtual ~HVQM4MoviePlayer();
    virtual bool Open(const char* a_name);
    virtual bool Close();
    virtual bool Play(int a_unused);
    virtual bool PlayLooping(int a_unused);
    virtual bool Stop(bool a_unused);
    virtual bool Update();
    virtual bool Draw();
    // 0x800B3144
    virtual int GetState() { return m_state; }

    // The sound's callback
    static void OnSoundEvent(PlayingSound* a_sound, void* a_data, int a_event);
    // Rearranges the frame's planes, in place, into the GX's 8x4 pixel tiles
    void TileFrame(unsigned int a_width, unsigned int a_height);
    // Sets the GX up to draw the planes, draws them as a quad, and puts it back
    void SetUpDraw(unsigned int a_screenWidth, unsigned int a_screenHeight);
    void DrawPlanes(unsigned char* a_yPlane, unsigned char* a_uPlane, unsigned char* a_vPlane, short a_left,
                    short a_top, short a_width, short a_height, short a_screenWidth, short a_screenHeight);
    void RestoreDrawState();
    void StopSound();
    // From the beginning
    void RestartSound();
    // Has the next update start the movie again from the beginning (if it's playing)
    void RequestRestart();

    // A MovieState
    /* 0x04 */ int m_state;
    /* 0x08 */ unsigned char* m_yPlane;
    /* 0x0C */ unsigned char* m_uPlane;
    /* 0x10 */ unsigned char* m_vPlane;
    /* 0x14 */ PlayingSound* m_sound;
    // The movie's
    /* 0x18 */ String m_name;
    /* 0x1C */ bool m_hasDrawn;
    // The sound started before the first frame was drawn and waits for it, paused
    /* 0x1D */ bool m_isSoundHeld;
    /* 0x1E */ bool m_restart;
};

// Updates and draws the movie screen every frame
class FMVModule : public Module {
public:
    FMVModule();
    virtual ~FMVModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();

    // Opens a movie and plays it
    bool PlayMovie(const char* a_name, bool a_loop, int a_unused);
    bool StopMovie(bool a_unused);
};

// Makes the movie screen
MoviePlayer* CreateMoviePlayer();

// The movie screen, and the player of the movie it has open
extern MoviePlayer* g_moviePlayer;
extern HVQM4PlayerEx* g_hvqm4Player;

#endif
