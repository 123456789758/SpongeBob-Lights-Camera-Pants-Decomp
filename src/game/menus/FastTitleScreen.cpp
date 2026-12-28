// The file name is made up (the original's isn't known).
// The title movie screen: plays the title movie with its music, then a random level's demo. A button
// press goes to the front end. The names are made up.

#include "game/menus/FastTitleScreen.h"
#include "game/movies/FMVModule.h"
#include "game/system/SBGame.h"
#include "game/system/SBZone.h"
#include "game/system/GameMain.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/sound/SoundSystem.h"
#include "game/system/SBScriptLib.h"
#include "engine/macros.h"

#pragma explicit_zero_data on
int g_fastTitleMinEntryPoint = 0;
int g_fastTitleMaxEntryPoint = 10;
#pragma explicit_zero_data off

// The levels whose demos follow the title movie
const char* g_demoLevels[] = {
    "mg_0002", "mg_0005", "mg_0010", "mg_0013", "mg_0027", "mg_0028", "mg_0044", "mg_0045",
};

// Inlined everywhere, so the linker stripped the function itself
void FastTitleScreen::AddMovies()
{
    m_movies.Resize(0);
    m_movies.Add("title.fmv");
}

// 0x802BA06C
FastTitleScreen::FastTitleScreen() : m_movie(0)
{
    m_state = 0;
}

// 0x802BA0D8
FastTitleScreen::~FastTitleScreen()
{
}

// 0x802BA160
void FastTitleScreen::CreateModules()
{
    m_movie = new FMVModule;
    AddModule((Module*)m_movie, "FastTitle");
}

// 0x802BA1D4
bool FastTitleScreen::Start()
{
    if (!ModuleList::Start()) {
        return false;
    }
    if (g_soundSystem != 0) {
        g_soundSystem->LoadBank("common.sounds");
    }
    AddMovies();
    m_nextMovie = 0;
    m_movie->SetUpdateEnabled(true);
    SetState(2);
    m_sounds = new SoundManager;
    m_music = 0;
    return true;
}

// 0x802BA2FC
bool FastTitleScreen::Stop()
{
    StopPlayback();
    bool ok = ModuleList::Stop();
    if (m_sounds != 0) {
        delete m_sounds;
        m_sounds = 0;
    }
    if (m_movie != 0) {
        delete m_movie;
        m_movie = 0;
    }
    return ok;
}

inline void FastTitleScreen::StopMusic()
{
    if (m_music != 0) {
        m_music->SetCallback(0, 0);
        m_music->Stop(0.0f, false);
        m_music = 0;
    }
}

// 0x802BA39C
void FastTitleScreen::StopPlayback()
{
    StopMusic();
    g_moviePlayer->Close();
}

inline bool FastTitleScreen::PlayMovie(unsigned int a_index)
{
    bool ok = false;
    if (a_index < m_movies.m_size) {
        m_movieIndex = a_index;
        String name = m_movies.m_data[a_index];
        ok = m_movie->PlayMovie(name.m_chars, false, 0);
        if (ok && a_index == 0) {
            m_music = m_sounds->PlaySound("mus_title.wav", false, 0.0f);
            if (m_music != 0) {
                m_music->SetCallback(ClearSoundCallback, &m_music);
            }
        }
    }
    return ok;
}

// Front end entry point 7, kept within the minimum and maximum
static inline int GetNextEntryPoint()
{
    if (g_fastTitleMinEntryPoint > 7) {
        return g_fastTitleMinEntryPoint;
    }
    if (g_fastTitleMaxEntryPoint < 7) {
        return g_fastTitleMaxEntryPoint;
    }
    return 7;
}

// 0x802BA408
bool FastTitleScreen::Update(float a_dt)
{
    if (m_state == 2) {
        if (m_nextMovie >= m_movies.m_size) {
            g_isDemo = true;
            g_isDemoCutShort = false;
            g_demoTime = 0.0f;
            SetNextLevel(GetMiniGameIndex(g_demoLevels[rand() % ARRAY_SIZE(g_demoLevels)]));
            SetState(0);
        } else if (PlayMovie(m_nextMovie++)) {
            SetState(4);
        } else if (m_nextMovie == m_movies.m_size) {
            g_frontEndEntryPoint = GetNextEntryPoint();
            SetNextLevel(0);
            SetState(0);
        }
    } else if (m_state == 4) {
        if (g_moviePlayer->GetState() == 0) {
            StopMusic();
            SetState(2);
        } else {
            for (int i = 0; i < 4; i++) {
                Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
                if (pad != 0 && pad->JustPressed(MENU_SKIP_MOVIES)) {
                    StopMusic();
                    g_moviePlayer->Close();
                    g_frontEndEntryPoint = GetNextEntryPoint();
                    SetNextLevel(0);
                    return true;
                }
            }
        }
    }
    if (m_sounds != 0) {
        m_sounds->Update(a_dt);
    }
    return ModuleList::Update(a_dt);
}
