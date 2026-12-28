// The file name is real (from a comment in the game's scripts).
// The trailer module: plays the trailer movie the scripts ask for, ends it when it's over or a button
// is pressed, and signals the scripts waiting for it. The names are made up except the script
// functions' after the gmf prefix (real); unknown ones keep their addresses.
#include "game/movies/SBTrailerModule.h"
#include "game/menus/BootScreen.h"
#include "game/menus/FrontEndScreen.h"
#include "game/system/SBGame.h"
#include "game/UnlockIds.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"
#include "engine/macros.h"

// Lists the trailers' files (it's inlined into Start, so the linker dropped it
void SBTrailerModule::AddTrailers()
{
    m_trailers.Resize(0);
    m_trailers.Add("trailer_cs.fmv");
    m_trailers.Add("trailer_ttgjc.fmv");
    m_trailers.Add("trailer_nu.fmv");
    m_trailers.Add("trailer_ba.fmv");
    m_trailers.Add("trailer_sbmgh.fmv");
    m_trailers.Add("gallery_movie.fmv");
    m_trailers.Add("SBcellphone_ad.fmv");
}

// 0x802B5620
SBTrailerModule::SBTrailerModule()
{
    m_isPlaying = 0;
}

// 0x802B56BC
SBTrailerModule::~SBTrailerModule()
{
}

// 0x802B5744
bool SBTrailerModule::Start()
{
    AddTrailers();
    return true;
}

// 0x802B59AC
bool SBTrailerModule::Stop()
{
    EndTrailer();
    return true;
}

// 0x802B59D0
bool SBTrailerModule::Update(float a_dt)
{
    if (m_isPlaying == 1) {
        bool done = false;
        if (!FMVModule::Update(a_dt)) {
            done = true;
        } else if (g_moviePlayer->GetState() == MOVIE_CLOSED) {
            done = true;
        } else {
            for (int i = 0; i < 4; i++) {
                Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
                if (pad != 0 && (pad->JustPressed(MENU_SELECT) || pad->JustPressed(MENU_SKIP_MOVIES))) {
                    done = true;
                    break;
                }
            }
        }
        if (done) {
            EndTrailer();
        }
    }
    if (m_isPlaying == 0) {
        LeaveTrailers();
    }
    return true;
}

// 0x802B5B44
void SBTrailerModule::EndTrailer()
{
    if (m_isPlaying == 1) {
        SetTitleMusic(true);
        g_moviePlayer->Close();
        Send("trailercompleted");
        m_isPlaying = 0;
    }
}

// 0x802B5BB0
void SBTrailerModule::LeaveTrailers()
{
    if (m_list != 0) {
        static_cast<FrontEndScreen*>(m_list)->SetState(3);
    }
}

// 0x802B5BEC
void SBTrailerModule::SetTitleMusic(bool a_isOn)
{
    if (m_list != 0) {
        if (a_isOn) {
            static_cast<FrontEndScreen*>(m_list)->StartMusic(0.0f);
        } else {
            static_cast<FrontEndScreen*>(m_list)->StopMusic(0.0f);
        }
    }
}

inline bool SBTrailerModule::PlayTrailer(unsigned int a_index)
{
    if (a_index < m_trailers.m_size) {
        String name = m_trailers.m_data[a_index];
        if (PlayMovie(name.m_chars, false, 0)) {
            SetTitleMusic(false);
            m_isPlaying = 1;
            return true;
        }
    }
    return false;
}

// 0x802B5C30
int gmfSBPlayFMV(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    FrontEndScreen* screen = (FrontEndScreen*)GetScreen(g_activeScreen);
    if (screen != 0) {
        SBTrailerModule* module = (SBTrailerModule*)screen->GetModule("TrailerModule");
        if (module != 0 && screen->SetState(10)) {
            module->EndTrailer();
            if (module->PlayTrailer(index)) {
                a_thread->PushUser(module->GetUserObject());
            } else {
                screen->SetState(3);
            }
        }
    }
    return GM_OK;
}

static inline bool IsMoviePlaying()
{
    return g_moviePlayer->GetState() != MOVIE_CLOSED;
}

// 0x802B5E30
int gmfSBIsFMVPlaying(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(IsMoviePlaying() != 0);
    return GM_OK;
}

// 0x802B5ECC
void BindFMVLib(gmMachine* a_machine)
{
    a_machine->RegisterLibrary(s_FMVLib, ARRAY_SIZE(s_FMVLib));
}

gmFunctionEntry s_FMVLib[] = {
    {"SBPlayFMV", gmfSBPlayFMV},
    {"SBIsFMVPlaying", gmfSBIsFMVPlaying},
};
