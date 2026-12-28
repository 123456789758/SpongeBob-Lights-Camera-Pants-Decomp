// The file name is made up (the original's isn't known).
// The screen that plays the movies the game starts with: lists them, plays each in turn (some can be
// skipped), and loads the fonts. The names are made up; unknown ones keep their addresses.
#include "game/movies/OpeningMoviesScreen.h"
#include "engine/sound/SoundSystem.h"
#include "game/system/SBZone.h"
#include "game/system/GameMain.h"
#include "game/system/SBGame.h"
#include "game/UnlockIds.h"
#include "engine/text/FontCache.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"
#include <new>

// The license screen can't be skipped, the splash screens can
#pragma explicit_zero_data on
bool g_canSkipLicense = false;
#pragma explicit_zero_data reset
bool g_canSkipNickSplash = true;
bool g_canSkipThqSplash = true;
bool g_canSkipThqAusSplash = true;

// Inlined into Start, so the linker dropped it
void OpeningMoviesScreen::AddMovies()
{
    m_movies.Resize(0);
    m_canSkip.Resize(0);
    m_movies.Add("license.fmv");
    m_canSkip.Add(g_canSkipLicense);
    m_movies.Add("nicksplash.fmv");
    m_canSkip.Add(g_canSkipNickSplash);
    m_movies.Add("thqsplash.fmv");
    m_canSkip.Add(g_canSkipThqSplash);
    m_movies.Add("thqaussplash.fmv");
    m_canSkip.Add(g_canSkipThqAusSplash);
}

// 0x8028AE88
OpeningMoviesScreen::OpeningMoviesScreen() : m_fmv(0)
{
    m_state = 0;
}

// 0x8028AF04
OpeningMoviesScreen::~OpeningMoviesScreen()
{
}

// 0x8028AFA4
void OpeningMoviesScreen::CreateModules()
{
    m_fmv = new FMVModule();
    AddModule(m_fmv, "FMV");
}

// 0x8028B018
bool OpeningMoviesScreen::Start()
{
    if (!ModuleList::Start()) {
        return false;
    }
    if (g_soundSystem != 0) {
        g_soundSystem->LoadBank("common.sounds");
    }
    AddMovies();
    m_next = 0;
    m_fmv->SetUpdateEnabled(true);
    SetState(OPENING_NEXT);
    StartLoadingFont("boot.fon");
    StartLoadingFont("sbcountdown.fon");
    StartLoadingFont("sbheadings.fon");
    StartLoadingFont("sbhud.fon");
    StartLoadingFont("sblevelselect.fon");
    StartLoadingFont("sbloading.fon");
    StartLoadingFont("sbloadingheader.fon");
    StartLoadingFont("sbmenu.fon");
    StartLoadingFont("sbmenutitle.fon");
    StartLoadingFont("sboptions.fon");
    StartLoadingFont("sbparagraph.fon");
    StartLoadingFont("sbpausemenu.fon");
    StartLoadingFont("sbspongeboy.fon");
    StartLoadingFont("sbspongeboywhite.fon");
    StartLoadingFont("sbtallyname.fon");
    StartLoadingFont("sbtallyscore.fon");
    StartLoadingFont("sbtallytitle.fon");
    StartLoadingFont("sbtextmessage.fon");
    StartLoadingFont("sbcharselprompts.fon");
    StartLoadingFont("sbprogressmap.fon");
    return true;
}

// 0x8028B450
// Frees the fonts and the movie module
bool OpeningMoviesScreen::Stop()
{
    WaitForFonts();
    bool result = ModuleList::Stop();
    if (m_fmv != 0) {
        delete m_fmv;
        m_fmv = 0;
    }
    return result;
}

// 0x8028B4C4
// Button 13 skips a movie that can be skipped, button 15 skips all that are left
bool OpeningMoviesScreen::Update(float a_dt)
{
    if (m_state == OPENING_NEXT) {
        if (m_next >= m_movies.m_size) {
            WaitForFonts();
            ResetAndSetBootMode(5);
            return true;
        }
        PlayMovie(m_next);
        m_next++;
        SetState(OPENING_PLAYING);
    } else if (m_state == OPENING_PLAYING) {
        if (g_moviePlayer->GetState() == MOVIE_CLOSED) {
            SetState(OPENING_NEXT);
        } else {
            for (int i = 0; i < 4; i++) {
                Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
                if (pad != 0 && m_canSkip.m_data[m_playing]) {
                    if (pad->JustPressed(MENU_SELECT)) {
                        m_fmv->StopMovie(true);
                        g_moviePlayer->Close();
                        SetState(OPENING_NEXT);
                    }
                    if (pad->JustPressed(MENU_SKIP_MOVIES)) {
                        m_fmv->StopMovie(true);
                        g_moviePlayer->Close();
                        WaitForFonts();
                        ResetAndSetBootMode(5);
                        return true;
                    }
                }
            }
        }
    }
    return ModuleList::Update(a_dt);
}

// 0x8028B734
bool OpeningMoviesScreen::SetState(int a_state)
{
    if (a_state == m_state) {
        return true;
    }
    switch (a_state) {
    case OPENING_REQUEST_NEXT:
        return SetState(OPENING_NEXT);
    case OPENING_REQUEST_PLAYING:
        return SetState(OPENING_PLAYING);
    case OPENING_NEXT:
        m_fmv->SetDrawEnabled(false);
        break;
    case OPENING_PLAYING:
        m_fmv->SetDrawEnabled(true);
        break;
    default:
        return false;
    }
    m_state = a_state;
    return true;
}
